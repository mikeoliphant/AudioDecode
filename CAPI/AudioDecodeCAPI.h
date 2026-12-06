#pragma once

// AudioDecode's C API, for C# (CSharp/AudioDecode) and other languages that can call C.
//
// A decoder is an opaque handle: audiodecode_open() makes one for a file, audiodecode_close() frees it. A handle is
// used by one thread at a time.
//
// Functions that can fail return an AudioDecodeResult; audiodecode_get_last_error() then says why, for the calling
// thread. C++ exceptions never cross this boundary.

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32)
#if defined(AUDIODECODE_CAPI_EXPORTS)
#define AUDIODECODE_CAPI __declspec(dllexport)
#else
#define AUDIODECODE_CAPI __declspec(dllimport)
#endif
#else
#define AUDIODECODE_CAPI __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum AudioDecodeResult
{
	AUDIODECODE_OK = 0,
	AUDIODECODE_INVALID_ARGUMENT = 1,
	AUDIODECODE_OUT_OF_MEMORY = 2,
	// The file can't be decoded: missing, unreadable, not a supported format, or damaged
	AUDIODECODE_DECODE_ERROR = 3,
	AUDIODECODE_ERROR = 4
} AudioDecodeResult;

typedef enum AudioDecodeFormat
{
	AUDIODECODE_FORMAT_VORBIS = 0,
	AUDIODECODE_FORMAT_WAV = 1
} AudioDecodeFormat;

typedef struct AudioDecodeDecoder AudioDecodeDecoder;

// The library's version, "major.minor.patch" (and a pre-release suffix, if any)
AUDIODECODE_CAPI const char* audiodecode_get_version(void);

// Why this thread's last failed call failed ("" if none has)
AUDIODECODE_CAPI const char* audiodecode_get_last_error(void);

// Opens a file (path in UTF-8) and reads its header. On success *decoder is the new handle; otherwise it's NULL.
AUDIODECODE_CAPI AudioDecodeResult audiodecode_open(const char* path, AudioDecodeDecoder** decoder);

// Frees a decoder and closes its file (NULL is ignored)
AUDIODECODE_CAPI void audiodecode_close(AudioDecodeDecoder* decoder);

AUDIODECODE_CAPI AudioDecodeFormat audiodecode_get_format(const AudioDecodeDecoder* decoder);
AUDIODECODE_CAPI uint32_t audiodecode_get_sample_rate(const AudioDecodeDecoder* decoder);
AUDIODECODE_CAPI size_t audiodecode_get_num_channels(const AudioDecodeDecoder* decoder);

// The length in frames, exact
AUDIODECODE_CAPI uint64_t audiodecode_get_num_frames(const AudioDecodeDecoder* decoder);

// The frame the next read starts at
AUDIODECODE_CAPI uint64_t audiodecode_get_position(const AudioDecodeDecoder* decoder);

// Reads up to numFrames frames of interleaved float samples into output (room for numFrames * channels) and sets
// *framesRead: fewer than numFrames only at the end of the file, then 0
AUDIODECODE_CAPI AudioDecodeResult audiodecode_read(AudioDecodeDecoder* decoder, float* output, size_t numFrames,
	size_t* framesRead);

// Moves to a frame, 0 to the length (beyond: AUDIODECODE_INVALID_ARGUMENT)
AUDIODECODE_CAPI AudioDecodeResult audiodecode_seek(AudioDecodeDecoder* decoder, uint64_t frame);

#ifdef __cplusplus
}
#endif
