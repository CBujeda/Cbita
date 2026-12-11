// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GEN_CORE_COLOR_HPP
#define CBITA_GEN_CORE_COLOR_HPP

#include <string_view>

namespace gen::color {

constexpr std::string_view RESET  = "\033[0m";
constexpr std::string_view GREEN  = "\033[1;32m";
constexpr std::string_view BLUE   = "\033[1;34m";
constexpr std::string_view CYAN   = "\033[1;36m";
constexpr std::string_view YELLOW = "\033[1;33m";
constexpr std::string_view RED    = "\033[1;31m";
constexpr std::string_view GRAY   = "\033[90m";

} // namespace gen::color

#endif // CBITA_GEN_CORE_COLOR_HPP
