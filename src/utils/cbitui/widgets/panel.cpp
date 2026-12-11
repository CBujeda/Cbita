// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/widgets/panel.hpp"

#include "cbitui/graphics/drawing.hpp"

namespace cbitui {

Panel::Panel(BorderStyle border, std::string title)
    : border_(border), title_(std::move(title)) {}

void Panel::add(Widget* child) {
    if (child != nullptr) {
        children_.push_back(child);
    }
}

void Panel::add(Widget& child) {
    add(&child);
}

void Panel::clearChildren() {
    children_.clear();
}

void Panel::setLayout(std::unique_ptr<Layout> layout) {
    layout_ = std::move(layout);
}

Rect Panel::contentBounds() const {
    const Rect b = bounds();
    if (border_ != BorderStyle::None && b.width >= 2 && b.height >= 2) {
        return b.inset(1);
    }
    return b;
}

void Panel::performLayout() {
    if (layout_) {
        layout_->arrange(contentBounds(), children_);
    }
    for (Widget* child : children_) {
        if (auto* childPanel = dynamic_cast<Panel*>(child)) {
            childPanel->performLayout();
        }
    }
}

void Panel::draw(Screen& screen) {
    if (!visible_ || width_ <= 0 || height_ <= 0) {
        return;
    }

    if (layout_) {
        layout_->arrange(contentBounds(), children_);
    }

    Drawing::fillRect(screen, bounds(), " ", backgroundStyle_);
    if (border_ != BorderStyle::None) {
        Drawing::drawBox(screen, bounds(), border_, borderStyle_, title_, titleStyle_);
    }

    for (Widget* child : children_) {
        if (child != nullptr && child->isVisible()) {
            child->draw(screen);
        }
    }
}

bool Panel::handleEvent(const Event& event) {
    if (!visible_ || !enabled_) {
        return false;
    }
    for (Widget* child : children_) {
        if (child != nullptr && child->isVisible() && child->isEnabled() && child->isFocused()) {
            if (child->handleEvent(event)) {
                return true;
            }
        }
    }
    for (Widget* child : children_) {
        if (child != nullptr && child->isVisible() && child->isEnabled()) {
            if (auto* childPanel = dynamic_cast<Panel*>(child)) {
                if (childPanel->handleEvent(event)) {
                    return true;
                }
            }
        }
    }
    return false;
}

void Panel::collectFocusable(std::vector<Widget*>& outList) {
    if (!visible_ || !enabled_) {
        return;
    }
    if (focusable_) {
        outList.push_back(this);
    }
    for (Widget* child : children_) {
        if (child != nullptr) {
            child->collectFocusable(outList);
        }
    }
}

} // namespace cbitui
