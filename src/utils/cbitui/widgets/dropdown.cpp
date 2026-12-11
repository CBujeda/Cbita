// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/widgets/dropdown.hpp"

#include "cbitui/graphics/drawing.hpp"
#include "cbitui/utils/string_utils.hpp"

#include <algorithm>

namespace cbitui {

Dropdown::Dropdown(std::vector<std::string> options)
    : options_(std::move(options)) {
    focusable_ = true;
    selectedIndex_ = options_.empty() ? -1 : 0;
    highlightedIndex_ = selectedIndex_;
    normalStyle_ = Style{}.withForeground(Color::White()).withBackground(Color::BrightBlack());
    focusedStyle_ = Style{}.withForeground(Color::Black()).withBackground(Color::Cyan()).withBold();
    optionStyle_ = Style{}.withForeground(Color::White()).withBackground(Color::Black());
    highlightedStyle_ = Style{}.withForeground(Color::Black()).withBackground(Color::Yellow()).withBold();
}

void Dropdown::setOptions(std::vector<std::string> options) {
    options_ = std::move(options);
    selectedIndex_ = options_.empty() ? -1 : 0;
    highlightedIndex_ = selectedIndex_;
    expanded_ = false;
}

void Dropdown::setSelectedIndex(int index) {
    if (options_.empty()) {
        selectedIndex_ = -1;
        highlightedIndex_ = -1;
        return;
    }
    const int clamped = std::clamp(index, 0, static_cast<int>(options_.size()) - 1);
    const bool changed = (clamped != selectedIndex_);
    selectedIndex_ = clamped;
    highlightedIndex_ = clamped;
    if (changed && onSelect_) {
        onSelect_(selectedIndex_, options_[static_cast<std::size_t>(selectedIndex_)]);
    }
}

std::string Dropdown::selectedOption() const {
    if (selectedIndex_ < 0 || selectedIndex_ >= static_cast<int>(options_.size())) {
        return {};
    }
    return options_[static_cast<std::size_t>(selectedIndex_)];
}

void Dropdown::setExpanded(bool expanded) {
    expanded_ = expanded && !options_.empty();
    if (expanded_) {
        highlightedIndex_ = std::max(0, selectedIndex_);
    }
}

void Dropdown::setFocused(bool value) {
    Widget::setFocused(value);
    if (!value) {
        expanded_ = false;
    }
}

Size Dropdown::preferredSize() const {
    int maxW = 12;
    for (const auto& opt : options_) {
        maxW = std::max(maxW, string_utils::displayWidth(opt) + 4);
    }
    return {maxW, 1};
}

void Dropdown::draw(Screen& screen) {
    if (!visible_ || width_ <= 0 || height_ <= 0) {
        return;
    }

    Style headerStyle = focused_ ? focusedStyle_ : normalStyle_;
    if (!enabled_) {
        headerStyle = normalStyle_.withDim();
    }

    const std::string arrow = expanded_ ? " ▲" : " ▼";
    const std::string currentText = selectedOption();
    const int textBudget = std::max(0, width_ - 2);
    const std::string header = string_utils::padRight(
        string_utils::truncateToWidth(currentText, textBudget), textBudget) + arrow;
    Drawing::drawText(screen, {x_, y_, width_, 1}, header, headerStyle, Alignment::Left);

    if (expanded_) {
        for (std::size_t i = 0; i < options_.size(); ++i) {
            const int rowY = y_ + 1 + static_cast<int>(i);
            if (rowY >= screen.height()) {
                break;
            }
            const bool isHighlighted = (static_cast<int>(i) == highlightedIndex_);
            const Style style = isHighlighted ? highlightedStyle_ : optionStyle_;
            const std::string line = string_utils::padRight(
                string_utils::truncateToWidth(" " + options_[i], width_), width_);
            Drawing::drawText(screen, {x_, rowY, width_, 1}, line, style, Alignment::Left);
        }
    }
}

bool Dropdown::handleEvent(const Event& event) {
    if (!visible_ || !enabled_ || !focused_ || options_.empty() || event.type != EventType::Key) {
        return false;
    }

    const KeyEvent& ke = event.key;
    const int last = static_cast<int>(options_.size()) - 1;

    if (!expanded_) {
        if (ke.key == Key::Enter || (ke.key == Key::Character && !ke.ctrl && !ke.alt && ke.character == ' ')) {
            setExpanded(true);
            return true;
        }
        return false;
    }

    switch (ke.key) {
        case Key::ArrowUp:
            highlightedIndex_ = std::max(0, highlightedIndex_ - 1);
            return true;
        case Key::ArrowDown:
            highlightedIndex_ = std::min(last, highlightedIndex_ + 1);
            return true;
        case Key::Escape:
            expanded_ = false;
            return true;
        case Key::Enter:
            setSelectedIndex(highlightedIndex_);
            expanded_ = false;
            return true;
        default:
            return false;
    }
}

} // namespace cbitui
