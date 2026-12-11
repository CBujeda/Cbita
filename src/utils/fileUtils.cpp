// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "utils/fileUtils.hpp"

#include <fstream>
#include <iostream>

namespace fs = std::filesystem;

namespace Utils {

    bool savefile(const fs::path& dirPath, std::string_view fileName, std::string_view content) {
        fs::path fullyPath = dirPath / fileName;
        std::ofstream archivo(fullyPath);
        if (archivo.is_open()) {
            archivo << content;
            return true;
        }
        std::cerr << "Error: We can't create or open the file in the path: " << fullyPath << '\n';
        return false;
    }

}