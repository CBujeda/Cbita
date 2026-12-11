// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/widgets/list.hpp"

#include "cbitui/graphics/drawing.hpp"
#include "cbitui/utils/string_utils.hpp"

#include <algorithm>

namespace cbitui {

List::List(std::vector<std::string> items)
    : items_(std::move(items)) {
    focusable_ = true;
    selectedIndex_ = items_.empty() ? -1 : 0;
    normalStyle_ = Style{}.withForeground(Color::White());
    selectedStyle_ = Style{}.withForeground(Color::Black()).withBackground(Color::White());
    focusedSelectedStyle_ = Style{}.withForeground(Color::Black()).withBackground(Color::Cyan()).withBold();
}

void List::setItems(std::vector<std::string> items) {
    items_ = std::move(items);
    scrollOffset_ = 0;
    selectedIndex_ = items_.empty() ? -1 : 0;
}

void List::addItem(std::string item) {
    items_.push_back(std::move(item));
    if (selectedIndex_ < 0) {
        selectedIndex_ = 0;
    }
}

void List::clearItems() {
    items_.clear();
    selectedIndex_ = -1;
    scrollOffset_ = 0;
}

void List::setSelectedIndex(int index) {
    if (items_.empty()) {
        selectedIndex_ = -1;
        return;
    }
    const int clamped = std::clamp(index, 0, static_cast<int>(items_.size()) - 1);
    if (clamped != selectedIndex_) {
        selectedIndex_ = clamped;
        ensureSelectionVisible();
        if (onSelect_) {
            onSelect_(selectedIndex_, items_[static_cast<std::size_t>(selectedIndex_)]);
        }
    }
}

std::string List::selectedItem() const {
    if (selectedIndex_ < 0 || selectedIndex_ >= static_cast<int>(items_.size())) {
        return {};
    }
    return items_[static_cast<std::size_t>(selectedIndex_)];
}

void List::ensureSelectionVisible() {
    if (height_ <= 0 || selectedIndex_ < 0) {
        return;
    }
    if (selectedIndex_ < scrollOffset_) {
        scrollOffset_ = selectedIndex_;
    } else if (selectedIndex_ >= scrollOffset_ + height_) {
        scrollOffset_ = selectedIndex_ - height_ + 1;
    }
}

Size List::preferredSize() const {
    int maxW = 10;
    for (const auto& item : items_) {
        maxW = std::max(maxW, string_utils::displayWidth(item) + 2);
    }
    return {maxW, std::max(1, static_cast<int>(items_.size()))};
}

void List::draw(Screen& screen) {
    if (!visible_ || width_ <= 0 || height_ <= 0) {
        return;
    }

    ensureSelectionVisible();
    Drawing::fillRect(screen, bounds(), " ", normalStyle_);

    const int count = static_cast<int>(items_.size());
    for (int row = 0; row < height_; ++row) {
        const int idx = scrollOffset_ + row;
        if (idx >= count) {
            break;
        }

        const bool isSelected = (idx == selectedIndex_);
        Style style = normalStyle_;
        if (isSelected) {
            style = focused_ ? focusedSelectedStyle_ : selectedStyle_;
        }
        if (!enabled_) {
            style = style.withDim();
        }

        const std::string prefix = isSelected ? "> " : "  ";
        const std::string line = string_utils::padRight(
            string_utils::truncateToWidth(prefix + items_[static_cast<std::size_t>(idx)], width_),
            width_);
        Drawing::drawText(screen, {x_, y_ + row, width_, 1}, line, style, Alignment::Left);
    }
}

bool List::handleEvent(const Event& event) {
    if (!visible_ || !enabled_ || !focused_ || items_.empty() || event.type != EventType::Key) {
        return false;
    }

    const KeyEvent& ke = event.key;
    const int last = static_cast<int>(items_.size()) - 1;

    switch (ke.key) {
        case Key::ArrowUp:
            setSelectedIndex(std::max(0, selectedIndex_ - 1));
            return true;
        case Key::ArrowDown:
            setSelectedIndex(std::min(last, selectedIndex_ + 1));
            return true;
        case Key::Home:
            setSelectedIndex(0);
            return true;
        case Key::End:
            setSelectedIndex(last);
            return true;
        case Key::PageUp:
            setSelectedIndex(std::max(0, selectedIndex_ - std::max(1, height_)));
            return true;
        case Key::PageDown:
            setSelectedIndex(std::min(last, selectedIndex_ + std::max(1, height_)));
            return true;
        case Key::Enter:
            if (selectedIndex_ >= 0 && onActivate_) {
                onActivate_(selectedIndex_, items_[static_cast<std::size_t>(selectedIndex_)]);
            }
            return true;
        default:
            return false;
    }
}

} // namespace cbitui
