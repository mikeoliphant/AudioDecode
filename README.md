# AudioDecode

A C++20 library for reading compressed and uncompressed audio files as float samples. Supported so far: Ogg Vorbis and WAV.

## Use

```cpp
#include "AudioDecode/Decoder.h"

// A whole file
AudioDecode::DecodedAudio audio = AudioDecode::DecodeFile("song.ogg");

// audio.SampleRate, audio.NumChannels, audio.Samples (interleaved)

// Or a block at a time
std::unique_ptr<AudioDecode::Decoder> decoder = AudioDecode::Decoder::Open("song.ogg");

std::vector<float> block(4096 * decoder->GetNumChannels());

while (size_t frames = decoder->Read(block))
{
	// frames frames of interleaved samples in block
}
```

- `Decoder::Open()` chooses the format from the file's first bytes, not its name. It reads the header, so the sample
  rate, channel count and exact length (`GetNumFrames()`) are known before decoding.
- `Read()` fills a buffer with interleaved 32-bit float frames; `Seek()` moves to any frame, exactly.
- Errors (a missing, unsupported or damaged file) throw `AudioDecode::DecodeError`, whose message names the file.
- Samples aren't clipped: a loud lossy file has peaks past +-1.0.
- Paths are `std::filesystem::path`, so Unicode file names work on Windows too.
- A damaged stretch in the middle of a file decodes as silence, so the audio after it stays in time and the file keeps
  its length.

## Formats

| Format | Codec |
|---|---|
| Ogg Vorbis (`.ogg`) | libvorbis 1.3.7 (vorbisfile), libogg 1.3.6 |
| WAV (`.wav`; RIFF, RIFX, RF64, Wave64): PCM 1 to 64 bit, float, A-law, mu-law, MS and IMA ADPCM | dr_wav 0.14.6 |

## Building

The C++ library is a CMake project:

```
cmake -S . -B build
cmake --build build --config Release
```

To use it from another CMake project, add this repository (for example as a submodule) and link the `AudioDecode`
target:

```
add_subdirectory(Dependencies/AudioDecode AudioDecode)
target_link_libraries(MyTarget PRIVATE AudioDecode)
```

The codecs are copied into `deps/` (each folder's README says from where) and built into the library. AudioDecode's
static library is built with hidden symbols, so a plugin or library built with it doesn't export the codecs, which
could clash with another copy loaded in the same process, as plugins in a DAW are.

## C#

The C# wrapper (`CSharp/AudioDecode`, .NET 10) wraps the C API:

```csharp
using AudioDecode;

using var decoder = new AudioDecoder("song.ogg");

// decoder.Format, decoder.SampleRate, decoder.Channels, decoder.NumFrames

float[] block = new float[4096 * decoder.Channels];

int frames;

while ((frames = decoder.Read(block)) > 0)
{
    // frames frames of interleaved samples in block
}
```

Errors throw `DecodeException` (an `IOException`), whose message names the file.

From NuGet, reference the `AudioDecode` package: it carries the native library for Windows x64, Linux x64 and Linux
arm64 (glibc 2.35 or newer) and macOS arm64 (11.0 or newer), and .NET picks the platform's. To build from source
instead (a project reference to `CSharp/AudioDecode/AudioDecode.csproj`), build the C++ project first: the C# project
copies the native library from `build/bin/` (or from `AudioDecodeNativeDir`).

AudioDecode has one version, `<Version>` in `CSharp/AudioDecode/AudioDecode.csproj`: the package's, and the one the C
API reports (`audiodecode_get_version`; CMake reads it from there).

## License

MIT (see LICENSE). Third-party notices are in THIRD-PARTY-NOTICES.txt.
