// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_GRAPHICS_DRAWING_HPP
#define CBITUI_GRAPHICS_DRAWING_HPP

#include "cbitui/core/screen.hpp"
#include "cbitui/graphics/border.hpp"
#include "cbitui/graphics/style.hpp"
#include "cbitui/utils/geometry.hpp"

#include <string_view>

namespace cbitui {

/**
 * @brief Alineación horizontal de texto dentro de un rectángulo.
 */
enum class Alignment {
    Left,
    Center,
    Right
};

/**
 * @brief Operaciones de dibujo de alto nivel sobre un buffer Screen.
 */
class Drawing {
public:
    static void drawHorizontalLine(Screen& screen,
                                   int x,
                                   int y,
                                   int length,
                                   std::string_view glyph = "─",
                                   const Style& style = {});

    static void drawVerticalLine(Screen& screen,
                                 int x,
                                 int y,
                                 int length,
                                 std::string_view glyph = "│",
                                 const Style& style = {});

    static void fillRect(Screen& screen,
                         const Rect& rect,
                         std::string_view glyph = " ",
                         const Style& style = {});

    static void drawBox(Screen& screen,
                        const Rect& rect,
                        BorderStyle borderStyle = BorderStyle::Single,
                        const Style& style = {},
                        std::string_view title = "",
                        const Style& titleStyle = {});

    static void drawText(Screen& screen,
                         const Rect& rect,
                         std::string_view text,
                         const Style& style = {},
                         Alignment alignment = Alignment::Left);
};

} // namespace cbitui

#endif
