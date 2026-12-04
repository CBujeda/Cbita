#ifndef CBITA_UTILS_FILE_UTILS_HPP
#define CBITA_UTILS_FILE_UTILS_HPP

#include <filesystem>
#include <string_view>

namespace Utils {
    bool savefile(const std::filesystem::path& dirPath, std::string_view fileName, std::string_view content);
}

#endif