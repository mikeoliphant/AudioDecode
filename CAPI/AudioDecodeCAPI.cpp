#include <exception>
#include <memory>
#include <new>
#include <stdexcept>
#include <string>
#include <string_view>

#include "AudioDecodeCAPI.h"
#include "AudioDecode/Decoder.h"
#include "AudioDecode/WavWriter.h"

// The handle: the decoder it stands for
struct AudioDecodeDecoder
{
	std::unique_ptr<AudioDecode::Decoder> Decoder;
};

namespace
{

thread_local std::string lastError;

AudioDecodeResult Fail(AudioDecodeResult result, const char* message)
{
	lastError = message;

	return result;
}

// Runs action (which returns an AudioDecodeResult), turning any exception into a result and a message
template <typename Action>
AudioDecodeResult Guard(Action&& action)
{
	try
	{
		return action();
	}
	catch (const std::bad_alloc&)
	{
		return Fail(AUDIODECODE_OUT_OF_MEMORY, "Out of memory");
	}
	catch (const AudioDecode::DecodeError& exception)
	{
		return Fail(AUDIODECODE_DECODE_ERROR, exception.what());
	}
	catch (const AudioDecode::WriteError& exception)
	{
		return Fail(AUDIODECODE_WRITE_ERROR, exception.what());
	}
	catch (const std::invalid_argument& exception)
	{
		return Fail(AUDIODECODE_INVALID_ARGUMENT, exception.what());
	}
	catch (const std::out_of_range& exception)
	{
		return Fail(AUDIODECODE_INVALID_ARGUMENT, exception.what());
	}
	catch (const std::exception& exception)
	{
		return Fail(AUDIODECODE_ERROR, exception.what());
	}
	catch (...)
	{
		return Fail(AUDIODECODE_ERROR, "Unknown error");
	}
}

}

extern "C"
{

AUDIODECODE_CAPI const char* audiodecode_get_version(void)
{
	return AUDIODECODE_VERSION;
}

AUDIODECODE_CAPI const char* audiodecode_get_last_error(void)
{
	return lastError.c_str();
}

AUDIODECODE_CAPI AudioDecodeResult audiodecode_open(const char* path, AudioDecodeDecoder** decoder)
{
	if (decoder == nullptr)
		return Fail(AUDIODECODE_INVALID_ARGUMENT, "No decoder pointer");

	*decoder = nullptr;

	if (path == nullptr)
		return Fail(AUDIODECODE_INVALID_ARGUMENT, "No path");

	return Guard([&]
	{
		// UTF-8, widened on Windows by std::filesystem
		std::filesystem::path filePath(std::u8string_view(reinterpret_cast<const char8_t*>(path)));

		auto handle = std::make_unique<AudioDecodeDecoder>();

		handle->Decoder = AudioDecode::Decoder::Open(filePath);

		*decoder = handle.release();

		return AUDIODECODE_OK;
	});
}

AUDIODECODE_CAPI void audiodecode_close(AudioDecodeDecoder* decoder)
{
	delete decoder;
}

AUDIODECODE_CAPI AudioDecodeFormat audiodecode_get_format(const AudioDecodeDecoder* decoder)
{
	switch (decoder->Decoder->GetFormat())
	{
		case AudioDecode::Format::Vorbis:
			return AUDIODECODE_FORMAT_VORBIS;

		case AudioDecode::Format::Wav:
			return AUDIODECODE_FORMAT_WAV;

		case AudioDecode::Format::Mp3:
			return AUDIODECODE_FORMAT_MP3;
	}

	return AUDIODECODE_FORMAT_VORBIS;
}

AUDIODECODE_CAPI uint32_t audiodecode_get_sample_rate(const AudioDecodeDecoder* decoder)
{
	return decoder->Decoder->GetSampleRate();
}

AUDIODECODE_CAPI size_t audiodecode_get_num_channels(const AudioDecodeDecoder* decoder)
{
	return decoder->Decoder->GetNumChannels();
}

AUDIODECODE_CAPI uint64_t audiodecode_get_num_frames(const AudioDecodeDecoder* decoder)
{
	return decoder->Decoder->GetNumFrames();
}

AUDIODECODE_CAPI uint64_t audiodecode_get_position(const AudioDecodeDecoder* decoder)
{
	return decoder->Decoder->GetPosition();
}

AUDIODECODE_CAPI AudioDecodeResult audiodecode_read(AudioDecodeDecoder* decoder, float* output, size_t numFrames,
	size_t* framesRead)
{
	if (framesRead == nullptr)
		return Fail(AUDIODECODE_INVALID_ARGUMENT, "No framesRead pointer");

	*framesRead = 0;

	if ((output == nullptr) && (numFrames > 0))
		return Fail(AUDIODECODE_INVALID_ARGUMENT, "No output buffer");

	return Guard([&]
	{
		size_t numSamples = numFrames * decoder->Decoder->GetNumChannels();

		*framesRead = decoder->Decoder->Read(std::span<float>(output, numSamples));

		return AUDIODECODE_OK;
	});
}

AUDIODECODE_CAPI AudioDecodeResult audiodecode_seek(AudioDecodeDecoder* decoder, uint64_t frame)
{
	return Guard([&]
	{
		decoder->Decoder->Seek(frame);

		return AUDIODECODE_OK;
	});
}

AUDIODECODE_CAPI AudioDecodeResult audiodecode_write_wav(const char* path, const float* samples, uint64_t numFrames,
	size_t numChannels, uint32_t sampleRate, AudioDecodeWavSampleFormat format)
{
	if (path == nullptr)
		return Fail(AUDIODECODE_INVALID_ARGUMENT, "No path");

	if ((samples == nullptr) && (numFrames > 0))
		return Fail(AUDIODECODE_INVALID_ARGUMENT, "No samples");

	if ((numChannels > 0) && (numFrames > (SIZE_MAX / numChannels)))
		return Fail(AUDIODECODE_INVALID_ARGUMENT, "Too many frames");

	AudioDecode::WavSampleFormat sampleFormat;

	switch (format)
	{
		case AUDIODECODE_WAV_INT16:
			sampleFormat = AudioDecode::WavSampleFormat::Int16;
			break;

		case AUDIODECODE_WAV_INT24:
			sampleFormat = AudioDecode::WavSampleFormat::Int24;
			break;

		case AUDIODECODE_WAV_FLOAT32:
			sampleFormat = AudioDecode::WavSampleFormat::Float32;
			break;

		default:
			return Fail(AUDIODECODE_INVALID_ARGUMENT, "Unknown WAV sample format");
	}

	return Guard([&]
	{
		std::filesystem::path filePath(std::u8string_view(reinterpret_cast<const char8_t*>(path)));

		size_t numSamples = (size_t)numFrames * numChannels;

		AudioDecode::WriteWav(filePath, std::span<const float>(samples, numSamples), sampleRate, numChannels,
			sampleFormat);

		return AUDIODECODE_OK;
	});
}

}
