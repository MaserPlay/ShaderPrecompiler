#pragma once

#include <filesystem>
#include <numeric>

class TempDirectory {
public:
	TempDirectory() {
		for (std::size_t i = 0; i < std::numeric_limits<std::size_t>::max(); i++)
		{
			dir = std::filesystem::temp_directory_path() / std::to_string(i);
			if (std::filesystem::create_directory(dir)) {
				break;
			}
		}
	}

	TempDirectory(TempDirectory&&) noexcept = default;
	TempDirectory(const TempDirectory&) = delete;

	TempDirectory& operator=(TempDirectory&&) noexcept = default;
	TempDirectory& operator=(const TempDirectory&) = delete;

	~TempDirectory() {
		std::filesystem::remove(dir);
	}

	std::filesystem::path dir;
};