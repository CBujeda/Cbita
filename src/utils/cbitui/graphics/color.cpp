// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/graphics/color.hpp"

namespace cbitui {

std::string Color::toAnsiForeground() const {
    switch (kind_) {
        case Kind::Default:
            return "39";
        case Kind::Basic:
            if (r_ < 8) {
                return std::to_string(30 + r_);
            }
            return std::to_string(90 + (r_ - 8));
        case Kind::Indexed:
            return "38;5;" + std::to_string(r_);
        case Kind::Rgb:
            return "38;2;" + std::to_string(r_) + ";" +
                   std::to_string(g_) + ";" + std::to_string(b_);
    }
    return "39";
}

std::string Color::toAnsiBackground() const {
    switch (kind_) {
        case Kind::Default:
            return "49";
        case Kind::Basic:
            if (r_ < 8) {
                return std::to_string(40 + r_);
            }
            return std::to_string(100 + (r_ - 8));
        case Kind::Indexed:
            return "48;5;" + std::to_string(r_);
        case Kind::Rgb:
            return "48;2;" + std::to_string(r_) + ";" +
                   std::to_string(g_) + ";" + std::to_string(b_);
    }
    return "49";
}

} // namespace cbitui
