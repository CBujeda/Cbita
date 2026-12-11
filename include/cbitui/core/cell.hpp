// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_CORE_CELL_HPP
#define CBITUI_CORE_CELL_HPP

#include "cbitui/graphics/style.hpp"

#include <string>

namespace cbitui {

/**
 * @brief Representa una celda individual de la pantalla de terminal.
 *
 * Para caracteres de doble anchura (p. ej. japonés/CJK), la celda inicial tiene
 * width == 2 y la celda adyacente a su derecha es una celda de continuación con
 * width == 0 y glyph vacío.
 */
struct Cell {
    std::string glyph = " ";
    Style style{};
    int width = 1;

    static Cell continuation(const Style& style = {}) {
        return Cell{"", style, 0};
    }

    bool isContinuation() const {
        return width == 0;
    }

    bool operator==(const Cell& other) const {
        return glyph == other.glyph && style == other.style && width == other.width;
    }

    bool operator!=(const Cell& other) const {
        return !(*this == other);
    }
};

} // namespace cbitui

#endif
