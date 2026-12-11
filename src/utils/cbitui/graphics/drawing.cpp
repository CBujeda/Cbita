// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/graphics/drawing.hpp"

#include "cbitui/utils/string_utils.hpp"

#include <algorithm>

namespace cbitui {

void Drawing::drawHorizontalLine(Screen& screen,
                                 int x,
                                 int y,
                                 int length,
                                 std::string_view glyph,
                                 const Style& style) {
    if (length <= 0 || y < 0 || y >= screen.height()) {
        return;
    }
    for (int i = 0; i < length; ++i) {
        screen.putText(x + i, y, glyph, style, 1);
    }
}

void Drawing::drawVerticalLine(Screen& screen,
                               int x,
                               int y,
                               int length,
                               std::string_view glyph,
                               const Style& style) {
    if (length <= 0 || x < 0 || x >= screen.width()) {
        return;
    }
    for (int i = 0; i < length; ++i) {
        screen.putText(x, y + i, glyph, style, 1);
    }
}

void Drawing::fillRect(Screen& screen,
                       const Rect& rect,
                       std::string_view glyph,
                       const Style& style) {
    const Rect clipped = rect.intersect(screen.bounds());
    if (clipped.isEmpty()) {
        return;
    }
    for (int row = clipped.top(); row < clipped.bottom(); ++row) {
        for (int col = clipped.left(); col < clipped.right(); ++col) {
            screen.putText(col, row, glyph, style, 1);
        }
    }
}

void Drawing::drawBox(Screen& screen,
                      const Rect& rect,
                      BorderStyle borderStyle,
                      const Style& style,
                      std::string_view title,
                      const Style& titleStyle) {
    if (borderStyle == BorderStyle::None || rect.width < 2 || rect.height < 2) {
        return;
    }

    const BorderChars chars = getBorderChars(borderStyle);
    const int left = rect.left();
    const int right = rect.right() - 1;
    const int top = rect.top();
    const int bottom = rect.bottom() - 1;

    // Esquinas
    screen.putText(left, top, chars.topLeft, style, 1);
    screen.putText(right, top, chars.topRight, style, 1);
    screen.putText(left, bottom, chars.bottomLeft, style, 1);
    screen.putText(right, bottom, chars.bottomRight, style, 1);

    // Líneas horizontales y verticales
    if (rect.width > 2) {
        drawHorizontalLine(screen, left + 1, top, rect.width - 2, chars.horizontal, style);
        drawHorizontalLine(screen, left + 1, bottom, rect.width - 2, chars.horizontal, style);
    }
    if (rect.height > 2) {
        drawVerticalLine(screen, left, top + 1, rect.height - 2, chars.vertical, style);
        drawVerticalLine(screen, right, top + 1, rect.height - 2, chars.vertical, style);
    }

    // Título incrustado en el borde superior si cabe
    if (!title.empty() && rect.width > 4) {
        const int maxTitleWidth = rect.width - 4;
        const std::string formatted = " " + string_utils::truncateToWidth(title, maxTitleWidth - 2, "…") + " ";
        const Style effectiveTitleStyle = (titleStyle == Style{}) ? style.withBold() : titleStyle;
        screen.putText(left + 2, top, formatted, effectiveTitleStyle, maxTitleWidth);
    }
}

void Drawing::drawText(Screen& screen,
                       const Rect& rect,
                       std::string_view text,
                       const Style& style,
                       Alignment alignment) {
    if (rect.isEmpty()) {
        return;
    }

    const std::string clipped = string_utils::truncateToWidth(text, rect.width);
    const int textWidth = string_utils::displayWidth(clipped);

    int startX = rect.left();
    if (alignment == Alignment::Center) {
        startX = rect.left() + std::max(0, (rect.width - textWidth) / 2);
    } else if (alignment == Alignment::Right) {
        startX = rect.left() + std::max(0, rect.width - textWidth);
    }

    screen.putText(startX, rect.top(), clipped, style, rect.right() - startX);
}

} // namespace cbitui
