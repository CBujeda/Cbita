#ifndef FILE_UTILS_HPP
#define FILE_UTILS_HPP
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;

namespace Utils {
    bool savefile(const fs::path& dirPath, std::string_view fileName, std::string_view content);
}

#endif