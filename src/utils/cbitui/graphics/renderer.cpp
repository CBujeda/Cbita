// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/graphics/renderer.hpp"

#include "cbitui/core/terminal.hpp"

#include <algorithm>

namespace cbitui {

std::string Renderer::buildDiff(const Screen& current) {
    const int width = current.width();
    const int height = current.height();
    if (width <= 0 || height <= 0) {
        previousBuffer_.resize(0, 0);
        forceFull_ = true;
        return {};
    }

    const bool fullRedraw = forceFull_ ||
                            previousBuffer_.width() != width ||
                            previousBuffer_.height() != height;

    std::string output;
    if (fullRedraw) {
        output.reserve(static_cast<std::size_t>(width * height * 2));
        output += "\033[H";
    }

    int cursorX = -1;
    int cursorY = -1;
    bool hasStyle = false;
    Style activeStyle{};

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const Cell& cell = current.getCell(x, y);
            if (cell.isContinuation()) {
                continue;
            }

            if (!fullRedraw && cell == previousBuffer_.getCell(x, y)) {
                continue;
            }

            if (cursorX != x || cursorY != y) {
                output += "\033[";
                output += std::to_string(y + 1);
                output += ';';
                output += std::to_string(x + 1);
                output += 'H';
            }

            if (!hasStyle || cell.style != activeStyle) {
                output += cell.style.toAnsiSequence();
                activeStyle = cell.style;
                hasStyle = true;
            }

            output += cell.glyph.empty() ? " " : cell.glyph;
            cursorX = x + std::max(1, cell.width);
            cursorY = y;
        }
    }

    if (!output.empty()) {
        output += "\033[0m";
    }

    previousBuffer_ = current;
    forceFull_ = false;
    return output;
}

void Renderer::render(const Screen& current) {
    const std::string diff = buildDiff(current);
    if (!diff.empty()) {
        Terminal::write(diff);
    }
}

void Renderer::invalidate() {
    forceFull_ = true;
}

} // namespace cbitui
