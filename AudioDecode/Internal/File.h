#pragma once

// A file opened for reading, for the codecs' read callbacks. Opens by the full Unicode path on Windows too (the C
// library's fopen takes the ANSI code page there).

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>

namespace AudioDecode::Internal
{

class File
{
public:
	// Throws DecodeError if the file can't be opened
	explicit File(const std::filesystem::path& path);
	~File();

	File(const File&) = delete;
	File& operator=(const File&) = delete;

	const std::filesystem::path& GetPath() const
	{
		return path;
	}

	// Reads up to size bytes and returns how many it read (fewer at the end of the file)
	size_t Read(void* buffer, size_t size);

	// origin is SEEK_SET, SEEK_CUR or SEEK_END; returns false if it fails
	bool Seek(int64_t offset, int origin);

	// The position, or -1 if it fails
	int64_t Tell();

private:
	std::filesystem::path path;
	FILE* file = nullptr;
};

// The path in UTF-8, for messages
std::string PathToUtf8(const std::filesystem::path& path);

}
