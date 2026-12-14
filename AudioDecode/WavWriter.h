#pragma once

// WriteWav(): saves 32-bit float samples, interleaved by frame as Decoder reads them, as a WAV file: 16 or 24-bit
// integer PCM, or 32-bit float.
//
// Integer formats scale by 2^15 or 2^23, round to the nearest step and clip to the format's range, so samples a Decoder
// read from a 16 or 24-bit WAV are written back exactly. NaN is written as 0. 32-bit float keeps the samples as they
// are, past +-1.0 too.
//
// The file is a plain RIFF WAV (a 16-byte "fmt " chunk and the "data" chunk, nothing else), so its audio is at most
// 4 GB. Channels are written in the order given; there's no channel mask.

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <stdexcept>

#include "Decoder.h"

namespace AudioDecode
{

// A file that can't be written. what() names the file and says why.
class WriteError : public std::runtime_error
{
public:
	using std::runtime_error::runtime_error;
};

enum class WavSampleFormat
{
	Int16,
	Int24,
	Float32
};

// Writes samples (interleaved; a whole number of frames) to a new WAV file, replacing any file already there. Throws
// std::invalid_argument for a sample rate outside 1 to 384,000 Hz or a channel count outside 1 to 256 (what Decoder
// reads), or a sample count that isn't a multiple of numChannels; WriteError if the file can't be written or would be over 4 GB. A file that fails partway is
// deleted.
void WriteWav(const std::filesystem::path& path, std::span<const float> samples, uint32_t sampleRate,
	size_t numChannels, WavSampleFormat format);

// Writes a decoded file's audio
inline void WriteWav(const std::filesystem::path& path, const DecodedAudio& audio, WavSampleFormat format)
{
	WriteWav(path, audio.Samples, audio.SampleRate, audio.NumChannels, format);
}

}
