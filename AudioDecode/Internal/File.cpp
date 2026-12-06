#include "File.h"

#include "../Decoder.h"

namespace AudioDecode::Internal
{

File::File(const std::filesystem::path& path)
	: path(path)
{
#ifdef _WIN32
	file = _wfopen(path.c_str(), L"rb");
#else
	file = fopen(path.c_str(), "rb");
#endif

	if (file == nullptr)
		throw DecodeError("Can't open " + PathToUtf8(path));
}

File::~File()
{
	fclose(file);
}

size_t File::Read(void* buffer, size_t size)
{
	return fread(buffer, 1, size, file);
}

bool File::Seek(int64_t offset, int origin)
{
#ifdef _WIN32
	return _fseeki64(file, offset, origin) == 0;
#else
	return fseeko(file, (off_t)offset, origin) == 0;
#endif
}

int64_t File::Tell()
{
#ifdef _WIN32
	return _ftelli64(file);
#else
	return ftello(file);
#endif
}

std::string PathToUtf8(const std::filesystem::path& path)
{
	std::u8string utf8 = path.u8string();

	return std::string(utf8.begin(), utf8.end());
}

}
