// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/widgets/menu.hpp"

#include "cbitui/graphics/drawing.hpp"
#include "cbitui/utils/string_utils.hpp"

#include <algorithm>

namespace cbitui {

Menu::Menu(MenuOrientation orientation)
    : orientation_(orientation) {
    focusable_ = true;
    normalStyle_ = Style{}.withForeground(Color::White());
    selectedStyle_ = Style{}.withForeground(Color::Black()).withBackground(Color::Cyan()).withBold();
    disabledStyle_ = Style{}.withForeground(Color::BrightBlack()).withDim();
}

void Menu::addItem(std::string label, std::function<void()> action, bool enabled) {
    items_.push_back(MenuItem{std::move(label), std::move(action), enabled});
    if (selectedIndex_ < 0 && enabled) {
        selectedIndex_ = static_cast<int>(items_.size()) - 1;
    }
}

void Menu::clearItems() {
    items_.clear();
    selectedIndex_ = -1;
}

void Menu::setSelectedIndex(int index) {
    if (items_.empty()) {
        selectedIndex_ = -1;
        return;
    }
    const int clamped = std::clamp(index, 0, static_cast<int>(items_.size()) - 1);
    if (items_[static_cast<std::size_t>(clamped)].enabled) {
        selectedIndex_ = clamped;
    }
}

void Menu::moveSelection(int delta) {
    if (items_.empty()) {
        return;
    }
    const int count = static_cast<int>(items_.size());
    int current = (selectedIndex_ < 0) ? 0 : selectedIndex_;
    for (int step = 0; step < count; ++step) {
        current = (current + delta + count) % count;
        if (items_[static_cast<std::size_t>(current)].enabled) {
            selectedIndex_ = current;
            return;
        }
    }
}

Size Menu::preferredSize() const {
    if (orientation_ == MenuOrientation::Horizontal) {
        int totalW = 0;
        for (const auto& item : items_) {
            totalW += string_utils::displayWidth(item.label) + 3;
        }
        return {std::max(1, totalW), 1};
    }

    int maxW = 8;
    for (const auto& item : items_) {
        maxW = std::max(maxW, string_utils::displayWidth(item.label) + 2);
    }
    return {maxW, std::max(1, static_cast<int>(items_.size()))};
}

void Menu::draw(Screen& screen) {
    if (!visible_ || width_ <= 0 || height_ <= 0) {
        return;
    }

    if (orientation_ == MenuOrientation::Horizontal) {
        int curX = x_;
        for (std::size_t i = 0; i < items_.size() && curX < x_ + width_; ++i) {
            const auto& item = items_[i];
            const bool isSelected = focused_ && (static_cast<int>(i) == selectedIndex_);
            Style style = !item.enabled ? disabledStyle_
                        : (isSelected ? selectedStyle_ : normalStyle_);
            const std::string text = " " + item.label + " ";
            const int written = screen.putText(curX, y_, text, style, x_ + width_ - curX);
            curX += written + 1;
        }
        return;
    }

    for (std::size_t i = 0; i < items_.size() && static_cast<int>(i) < height_; ++i) {
        const auto& item = items_[i];
        const bool isSelected = focused_ && (static_cast<int>(i) == selectedIndex_);
        Style style = !item.enabled ? disabledStyle_
                    : (isSelected ? selectedStyle_ : normalStyle_);
        const std::string line = string_utils::padRight(
            string_utils::truncateToWidth(" " + item.label, width_), width_);
        Drawing::drawText(screen, {x_, y_ + static_cast<int>(i), width_, 1}, line, style, Alignment::Left);
    }
}

bool Menu::handleEvent(const Event& event) {
    if (!visible_ || !enabled_ || !focused_ || items_.empty() || event.type != EventType::Key) {
        return false;
    }

    const KeyEvent& ke = event.key;
    const Key prevKey = (orientation_ == MenuOrientation::Horizontal) ? Key::ArrowLeft : Key::ArrowUp;
    const Key nextKey = (orientation_ == MenuOrientation::Horizontal) ? Key::ArrowRight : Key::ArrowDown;

    if (ke.key == prevKey) {
        moveSelection(-1);
        return true;
    }
    if (ke.key == nextKey) {
        moveSelection(1);
        return true;
    }
    if (ke.key == Key::Enter || (ke.key == Key::Character && !ke.ctrl && !ke.alt && ke.character == ' ')) {
        if (selectedIndex_ >= 0 && selectedIndex_ < static_cast<int>(items_.size())) {
            const auto& item = items_[static_cast<std::size_t>(selectedIndex_)];
            if (item.enabled && item.action) {
                item.action();
            }
        }
        return true;
    }

    return false;
}

} // namespace cbitui
