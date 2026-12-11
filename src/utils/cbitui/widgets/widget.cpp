// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/widgets/widget.hpp"

#include <algorithm>

namespace cbitui {

bool Widget::handleEvent(const Event&) {
    return false;
}

Size Widget::preferredSize() const {
    return {std::max(0, width_), std::max(0, height_)};
}

void Widget::collectFocusable(std::vector<Widget*>& outList) {
    if (visible_ && enabled_ && focusable_) {
        outList.push_back(this);
    }
}

void Widget::setPosition(int newX, int newY) {
    x_ = newX;
    y_ = newY;
}

void Widget::setSize(int newWidth, int newHeight) {
    width_ = std::max(0, newWidth);
    height_ = std::max(0, newHeight);
}

void Widget::setBounds(const Rect& rect) {
    setPosition(rect.x, rect.y);
    setSize(rect.width, rect.height);
}

} // namespace cbitui
