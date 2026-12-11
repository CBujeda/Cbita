// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_UTILS_FILE_UTILS_HPP
#define CBITA_UTILS_FILE_UTILS_HPP

#include <filesystem>
#include <string_view>

namespace Utils {
    bool savefile(const std::filesystem::path& dirPath, std::string_view fileName, std::string_view content);
}

#endif