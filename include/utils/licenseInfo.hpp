// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#pragma once

#include <iostream>
#include <string_view>

namespace Utils::License {

inline constexpr std::string_view kProjectName = "Cbita";
inline constexpr std::string_view kAuthor      = "Clara Bujeda Muñoz";
inline constexpr std::string_view kRepoUrl     = "https://github.com/CBujeda/Cbita";
inline constexpr std::string_view kLicenseName = "GNU GPLv3+";

inline void printVersionNotice(std::string_view toolName, std::string_view toolVersion = "") {
    std::cout << kProjectName << " — " << toolName;
    if (!toolVersion.empty()) {
        std::cout << " v" << toolVersion;
    }
    std::cout << '\n'
              << "Copyright (C) 2026 " << kAuthor
              << " y contribuidores (CONTRIBUTORS.md)\n"
              << "Proyecto original: " << kRepoUrl << '\n'
              << "Licencia " << kLicenseName
              << ": software libre sin garantía; consulte LICENSE y NOTICE.\n";
}

} // namespace Utils::License
