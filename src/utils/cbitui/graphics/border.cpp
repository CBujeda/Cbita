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
