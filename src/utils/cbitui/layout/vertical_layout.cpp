// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/layout/vertical_layout.hpp"

#include <algorithm>

namespace cbitui {

VerticalLayout::VerticalLayout(int spacing, Insets padding) {
    setSpacing(spacing);
    setPadding(padding);
}

void VerticalLayout::arrange(const Rect& bounds, const std::vector<Widget*>& children) const {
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

    const int count = static_cast<int>(visible.size());
    const int totalSpacing = spacing_ * std::max(0, count - 1);
    const int availableHeight = std::max(0, area.height - totalSpacing);

    int fixedTotal = 0;
    int flexCount = 0;
    std::vector<int> heights(visible.size(), 0);

    for (std::size_t i = 0; i < visible.size(); ++i) {
        const int prefH = visible[i]->preferredSize().height;
        if (prefH > 0) {
            heights[i] = prefH;
            fixedTotal += prefH;
        } else {
            ++flexCount;
        }
    }

    if (flexCount > 0) {
        const int remaining = std::max(0, availableHeight - fixedTotal);
        const int baseFlex = remaining / flexCount;
        int extra = remaining % flexCount;
        for (std::size_t i = 0; i < visible.size(); ++i) {
            if (heights[i] == 0) {
                heights[i] = baseFlex + (extra > 0 ? 1 : 0);
                if (extra > 0) --extra;
            }
        }
    }

    int cursorY = area.y;
    for (std::size_t i = 0; i < visible.size(); ++i) {
        const int remainingHeight = std::max(0, area.bottom() - cursorY);
        const int assignedHeight = std::min(heights[i], remainingHeight);
        visible[i]->setBounds({area.x, cursorY, area.width, assignedHeight});
        cursorY += assignedHeight + spacing_;
    }
}

} // namespace cbitui
