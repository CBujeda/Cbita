// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/core/screen.hpp"

#include "cbitui/utils/string_utils.hpp"

#include <algorithm>

namespace cbitui {

Screen::Screen(int width, int height) {
    resize(width, height);
}

void Screen::resize(int width, int height) {
    width_ = std::max(0, width);
    height_ = std::max(0, height);
    cells_.assign(static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_), Cell{});
}

void Screen::clear(const Style& style) {
    Cell blank;
    blank.glyph = " ";
    blank.style = style;
    blank.width = 1;
    std::fill(cells_.begin(), cells_.end(), blank);
}

bool Screen::inBounds(int x, int y) const {
    return x >= 0 && x < width_ && y >= 0 && y < height_;
}

void Screen::clearWideConflict(int x, int y) {
    if (!inBounds(x, y)) {
        return;
    }

    const Cell& existing = cells_[index(x, y)];
    if (existing.isContinuation() && x > 0) {
        Cell& prev = cells_[index(x - 1, y)];
        if (prev.width == 2) {
            prev.glyph = " ";
            prev.width = 1;
        }
    } else if (existing.width == 2 && x + 1 < width_) {
        Cell& next = cells_[index(x + 1, y)];
        if (next.isContinuation()) {
            next.glyph = " ";
            next.width = 1;
        }
    }
}

void Screen::setCell(int x, int y, const Cell& cell) {
    if (!inBounds(x, y)) {
        return;
    }

    if (cell.width == 2) {
        // Un carácter de doble anchura necesita espacio para la celda actual y la siguiente
        if (x + 1 >= width_) {
            clearWideConflict(x, y);
            cells_[index(x, y)] = Cell{" ", cell.style, 1};
            return;
        }
        clearWideConflict(x, y);
        clearWideConflict(x + 1, y);
        cells_[index(x, y)] = cell;
        cells_[index(x + 1, y)] = Cell::continuation(cell.style);
        return;
    }

    clearWideConflict(x, y);
    cells_[index(x, y)] = cell;
}

const Cell& Screen::getCell(int x, int y) const {
    static const Cell emptyCell{};
    if (!inBounds(x, y)) {
        return emptyCell;
    }
    return cells_[index(x, y)];
}

void Screen::putChar(int x, int y, char ch, const Style& style) {
    if (!inBounds(x, y)) {
        return;
    }
    const unsigned char uch = static_cast<unsigned char>(ch);
    if (uch < 0x20 || uch == 0x7F) {
        return;
    }
    Cell cell;
    cell.glyph = std::string(1, ch);
    cell.style = style;
    cell.width = 1;
    setCell(x, y, cell);
}

int Screen::putText(int x, int y, std::string_view utf8Text, const Style& style, int maxWidth) {
    if (y < 0 || y >= height_) {
        return 0;
    }

    const int limitX = (maxWidth < 0) ? width_ : std::min(width_, x + maxWidth);
    int cursorX = x;
    int columnsWritten = 0;

    for (const auto& glyph : string_utils::decodeUtf8(utf8Text)) {
        if (glyph.width == 0) {
            // Adjuntar marcas combinantes a la celda anterior si existe
            if (cursorX > x && cursorX - 1 >= 0 && cursorX - 1 < width_) {
                int targetX = cursorX - 1;
                if (cells_[index(targetX, y)].isContinuation() && targetX > 0) {
                    --targetX;
                }
                if (glyph.codepoint >= 0x0300) {
                    cells_[index(targetX, y)].glyph += glyph.bytes;
                }
            }
            continue;
        }

        if (cursorX >= limitX) {
            break;
        }

        if (cursorX + glyph.width > limitX) {
            break;
        }

        if (cursorX >= 0) {
            Cell cell;
            cell.glyph = glyph.bytes;
            cell.style = style;
            cell.width = glyph.width;
            setCell(cursorX, y, cell);
            columnsWritten += glyph.width;
        }

        cursorX += glyph.width;
    }

    return columnsWritten;
}

} // namespace cbitui
