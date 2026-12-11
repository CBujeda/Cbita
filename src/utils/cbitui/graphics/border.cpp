// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/graphics/border.hpp"

namespace cbitui {

BorderChars getBorderChars(BorderStyle style) {
    switch (style) {
        case BorderStyle::Single:
            return {"┌", "┐", "└", "┘", "─", "│"};
        case BorderStyle::Double:
            return {"╔", "╗", "╚", "╝", "═", "║"};
        case BorderStyle::Rounded:
            return {"╭", "╮", "╰", "╯", "─", "│"};
        case BorderStyle::Ascii:
            return {"+", "+", "+", "+", "-", "|"};
        case BorderStyle::None:
            break;
    }
    return {" ", " ", " ", " ", " ", " "};
}

} // namespace cbitui
