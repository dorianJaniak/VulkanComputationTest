#include "Utils.h"
#include <fstream>

#include <filesystem>

bool readBinaryFile(const char* filePath, std::vector<std::byte>& data)
{
	std::filesystem::path path(filePath);
	auto fileSize = std::filesystem::file_size(path);

	if (!fileSize)
	{
		return false;
	}

	data.resize(fileSize);
	std::ifstream file(filePath, std::ios_base::binary);

	file.read(reinterpret_cast<char*>(data.data()), fileSize);

	return true;
}