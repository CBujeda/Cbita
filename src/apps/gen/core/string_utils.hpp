// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GEN_CORE_STRING_UTILS_HPP
#define CBITA_GEN_CORE_STRING_UTILS_HPP

#include <filesystem>
#include <string>
#include <string_view>

namespace gen::str {

std::string trim(std::string_view text);
std::string toLower(std::string_view text);
std::string toUpper(std::string_view text);
std::string sanitizeIdentifier(std::string_view text);
bool looksLikeClassName(std::string_view stem);
std::string makeIncludeGuard(const std::filesystem::path& filePath);

} // namespace gen::str

#endif // CBITA_GEN_CORE_STRING_UTILS_HPP
