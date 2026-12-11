// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/layout/grid_layout.hpp"

#include <algorithm>

namespace cbitui {

GridLayout::GridLayout(int columns, int horizontalSpacing, int verticalSpacing, Insets padding) {
    setColumns(columns);
    setHorizontalSpacing(horizontalSpacing);
    setVerticalSpacing(verticalSpacing);
    setPadding(padding);
}

void GridLayout::setColumns(int columns) {
    columns_ = std::max(1, columns);
}

void GridLayout::setHorizontalSpacing(int spacing) {
    horizontalSpacing_ = std::max(0, spacing);
}

void GridLayout::setVerticalSpacing(int spacing) {
    verticalSpacing_ = std::max(0, spacing);
}

void GridLayout::arrange(const Rect& bounds, const std::vector<Widget*>& children) const {
    const Rect area = innerRect(bounds);
    if (area.isEmpty() || children.empty()) {
        return;
    }

    std::vector<Widget*> visible;
    visible.reserve(children.size());
    for (Widget* child : children) {
        if (child != nullptr && child->isVisible()) {
            visible.push_back(child);
        }
    }
    if (visible.empty()) {
        return;
    }

    const int cols = columns_;
    const int count = static_cast<int>(visible.size());
    const int rows = (count + cols - 1) / cols;

    const int availW = std::max(0, area.width - horizontalSpacing_ * (cols - 1));
    const int availH = std::max(0, area.height - verticalSpacing_ * (rows - 1));

    const int cellW = availW / cols;
    const int extraW = availW % cols;
    const int cellH = availH / rows;
    const int extraH = availH % rows;

    int curY = area.y;
    for (int r = 0; r < rows; ++r) {
        const int h = cellH + (r < extraH ? 1 : 0);
        int curX = area.x;
        for (int c = 0; c < cols; ++c) {
            const int idx = r * cols + c;
            if (idx >= count) {
                break;
            }
            const int w = cellW + (c < extraW ? 1 : 0);
            visible[static_cast<std::size_t>(idx)]->setBounds({curX, curY, w, h});
            curX += w + horizontalSpacing_;
        }
        curY += h + verticalSpacing_;
    }
}

} // namespace cbitui
