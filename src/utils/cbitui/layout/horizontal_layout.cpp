// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/layout/horizontal_layout.hpp"

#include <algorithm>

namespace cbitui {

HorizontalLayout::HorizontalLayout(int spacing, Insets padding) {
    setSpacing(spacing);
    setPadding(padding);
}

void HorizontalLayout::arrange(const Rect& bounds, const std::vector<Widget*>& children) const {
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
    const int availableWidth = std::max(0, area.width - totalSpacing);

    int fixedTotal = 0;
    int flexCount = 0;
    std::vector<int> widths(visible.size(), 0);

    for (std::size_t i = 0; i < visible.size(); ++i) {
        const int prefW = visible[i]->preferredSize().width;
        if (prefW > 0) {
            widths[i] = prefW;
            fixedTotal += prefW;
        } else {
            ++flexCount;
        }
    }

    if (flexCount > 0) {
        const int remaining = std::max(0, availableWidth - fixedTotal);
        const int baseFlex = remaining / flexCount;
        int extra = remaining % flexCount;
        for (std::size_t i = 0; i < visible.size(); ++i) {
            if (widths[i] == 0) {
                widths[i] = baseFlex + (extra > 0 ? 1 : 0);
                if (extra > 0) --extra;
            }
        }
    } else if (fixedTotal > availableWidth && fixedTotal > 0) {
        // Distribuir equitativamente si la suma de anchos preferidos excede el contenedor
        const int baseW = availableWidth / count;
        int extra = availableWidth % count;
        for (std::size_t i = 0; i < visible.size(); ++i) {
            widths[i] = baseW + (extra > 0 ? 1 : 0);
            if (extra > 0) --extra;
        }
    }

    int cursorX = area.x;
    for (std::size_t i = 0; i < visible.size(); ++i) {
        const int remainingWidth = std::max(0, area.right() - cursorX);
        const int assignedWidth = std::min(widths[i], remainingWidth);
        visible[i]->setBounds({cursorX, area.y, assignedWidth, area.height});
        cursorX += assignedWidth + spacing_;
    }
}

} // namespace cbitui
