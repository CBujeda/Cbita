// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/utils/geometry.hpp"

#include <algorithm>

namespace cbitui {

bool Rect::contains(int px, int py) const {
    return !isEmpty() && px >= x && px < right() && py >= y && py < bottom();
}

bool Rect::contains(const Point& p) const {
    return contains(p.x, p.y);
}

Rect Rect::intersect(const Rect& other) const {
    if (isEmpty() || other.isEmpty()) {
        return {};
    }
    const int x1 = std::max(x, other.x);
    const int y1 = std::max(y, other.y);
    const int x2 = std::min(right(), other.right());
    const int y2 = std::min(bottom(), other.bottom());
    if (x2 <= x1 || y2 <= y1) {
        return {};
    }
    return {x1, y1, x2 - x1, y2 - y1};
}

Rect Rect::inset(int topInset, int rightInset, int bottomInset, int leftInset) const {
    const int nx = x + leftInset;
    const int ny = y + topInset;
    const int nw = std::max(0, width - leftInset - rightInset);
    const int nh = std::max(0, height - topInset - bottomInset);
    return {nx, ny, nw, nh};
}

Rect Rect::inset(int all) const {
    return inset(all, all, all, all);
}

} // namespace cbitui
