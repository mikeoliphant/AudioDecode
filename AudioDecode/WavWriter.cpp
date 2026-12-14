// WriteWav(). dr_wav (deps/dr_libs) writes the header; the samples are converted here (dr_wav has no float to 24-bit
// conversion) and written as little-endian bytes.

#include <algorithm>
#include <bit>
#include <cmath>
#include <memory>
#include <string>
#include <system_error>
#include <vector>

#include "dr_wav.h"

#include "WavWriter.h"
#include "Internal/File.h"

namespace AudioDecode
{

namespace
{

using Internal::File;

size_t WriteCallback(void* target, const void* data, size_t size)
{
	return static_cast<File*>(target)->Write(data, size);
}

size_t GetBytesPerSample(WavSampleFormat format)
{
	switch (format)
	{
		case WavSampleFormat::Int16:
			return 2;

		case WavSampleFormat::Int24:
			return 3;

		case WavSampleFormat::Float32:
			return 4;
	}

	throw std::invalid_argument("Unknown WAV sample format");
}

// A sample as a bits-bit integer: scaled by 2^(bits - 1) (the inverse of reading, so 16 and 24-bit samples come back
// exactly), rounded to the nearest, clipped
int32_t ToInt(float sample, int bits)
{
	if (std::isnan(sample))
		return 0;

	float scale = (float)(1 << (bits - 1));
	float scaled = sample * scale;

	if (scaled >= (scale - 1))
		return (int32_t)scale - 1;

	if (scaled <= -scale)
		return -(int32_t)scale;

	return (int32_t)std::lrint(scaled);
}

// Converts samples to the format's little-endian bytes in output
void Convert(std::span<const float> samples, WavSampleFormat format, uint8_t* output)
{
	switch (format)
	{
		case WavSampleFormat::Int16:
			for (float sample : samples)
			{
				int32_t value = ToInt(sample, 16);

				*output++ = (uint8_t)value;
				*output++ = (uint8_t)(value >> 8);
			}

			break;

		case WavSampleFormat::Int24:
			for (float sample : samples)
			{
				int32_t value = ToInt(sample, 24);

				*output++ = (uint8_t)value;
				*output++ = (uint8_t)(value >> 8);
				*output++ = (uint8_t)(value >> 16);
			}

			break;

		case WavSampleFormat::Float32:
			for (float sample : samples)
			{
				uint32_t value = std::bit_cast<uint32_t>(sample);

				*output++ = (uint8_t)value;
				*output++ = (uint8_t)(value >> 8);
				*output++ = (uint8_t)(value >> 16);
				*output++ = (uint8_t)(value >> 24);
			}

			break;
	}
}

// Writes the header and the samples; returns false if a write fails
bool WriteData(File& file, std::span<const float> samples, uint32_t sampleRate, size_t numChannels,
	WavSampleFormat format)
{
	size_t bytesPerSample = GetBytesPerSample(format);

	drwav_data_format wavFormat = {};

	wavFormat.container = drwav_container_riff;
	wavFormat.format = (format == WavSampleFormat::Float32) ? DR_WAVE_FORMAT_IEEE_FLOAT : DR_WAVE_FORMAT_PCM;
	wavFormat.channels = (drwav_uint32)numChannels;
	wavFormat.sampleRate = sampleRate;
	wavFormat.bitsPerSample = (drwav_uint32)(bytesPerSample * 8);

	// Sequential: the header is written with its final sizes, and dr_wav never seeks back
	auto wav = std::make_unique<drwav>();

	if (!drwav_init_write_sequential(wav.get(), &wavFormat, samples.size(), WriteCallback, &file, nullptr))
		return false;

	const size_t blockSamples = 16384;

	std::vector<uint8_t> buffer(std::min(samples.size(), blockSamples) * bytesPerSample);

	bool ok = true;

	for (size_t start = 0; ok && (start < samples.size()); start += blockSamples)
	{
		std::span<const float> block = samples.subspan(start, std::min(blockSamples, samples.size() - start));
		size_t blockBytes = block.size() * bytesPerSample;

		Convert(block, format, buffer.data());

		ok = (drwav_write_raw(wav.get(), blockBytes, buffer.data()) == blockBytes);
	}

	// Writes the pad byte after audio of an odd size, and fails if less was written than the header says
	ok &= (drwav_uninit(wav.get()) == DRWAV_SUCCESS);

	return ok;
}

void RemoveFile(const std::filesystem::path& path)
{
	std::error_code error;

	std::filesystem::remove(path, error);
}

}

void WriteWav(const std::filesystem::path& path, std::span<const float> samples, uint32_t sampleRate,
	size_t numChannels, WavSampleFormat format)
{
	size_t bytesPerSample = GetBytesPerSample(format);

	// Only what Decoder reads (dr_wav's DRWAV_MAX_SAMPLE_RATE and DRWAV_MAX_CHANNELS, defined only in its
	// implementation), so a file written can be read back. Within these the header's fields can't overflow.
	const uint32_t maxSampleRate = 384000;
	const size_t maxChannels = 256;

	if ((sampleRate == 0) || (sampleRate > maxSampleRate))
		throw std::invalid_argument("The sample rate must be 1 to " + std::to_string(maxSampleRate));

	if ((numChannels == 0) || (numChannels > maxChannels))
		throw std::invalid_argument("The channel count must be 1 to " + std::to_string(maxChannels));

	if ((samples.size() % numChannels) != 0)
		throw std::invalid_argument("The sample count isn't a whole number of frames");

	std::string name = Internal::PathToUtf8(path);

	// RIFF's chunk sizes are 32-bit, and the "RIFF" chunk holds 36 bytes of header besides the audio
	if (((uint64_t)samples.size() * bytesPerSample) > (0xFFFFFFFF - 36))
		throw WriteError("Can't write " + name + ": over 4 GB of audio, too much for a WAV file");

	auto file = std::make_unique<File>(path, Internal::FileMode::Write);

	bool written = false;

	try
	{
		written = WriteData(*file, samples, sampleRate, numChannels, format);

		written &= file->Close();
	}
	catch (...)
	{
		file.reset();

		RemoveFile(path);

		throw;
	}

	if (!written)
	{
		RemoveFile(path);

		throw WriteError("Can't write " + name);
	}
}

}
