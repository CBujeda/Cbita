// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/widgets/radio_button.hpp"

#include "cbitui/graphics/drawing.hpp"
#include "cbitui/utils/string_utils.hpp"

#include <algorithm>

namespace cbitui {

void RadioGroup::add(RadioButton* button) {
    if (button == nullptr) {
        return;
    }
    if (std::find(buttons_.begin(), buttons_.end(), button) == buttons_.end()) {
        buttons_.push_back(button);
    }
}

void RadioGroup::select(RadioButton* button) {
    if (button == nullptr || selected_ == button) {
        return;
    }
    selected_ = button;
    for (RadioButton* btn : buttons_) {
        if (btn != nullptr) {
            btn->setSelectedInternal(btn == button);
        }
    }
    if (button->onSelect_) {
        button->onSelect_();
    }
    if (onChange_) {
        onChange_(button);
    }
}

RadioButton::RadioButton(std::string label, RadioGroup* group, bool selected)
    : label_(std::move(label)), group_(group), selected_(selected) {
    focusable_ = true;
    normalStyle_ = Style{}.withForeground(Color::White());
    focusedStyle_ = Style{}.withForeground(Color::Cyan()).withBold();
    if (group_ != nullptr) {
        group_->add(this);
        if (selected) {
            group_->select(this);
        }
    }
}

void RadioButton::setGroup(RadioGroup* group) {
    group_ = group;
    if (group_ != nullptr) {
        group_->add(this);
        if (selected_) {
            group_->select(this);
        }
    }
}

void RadioButton::setSelected(bool selected) {
    if (selected) {
        select();
    } else {
        selected_ = false;
    }
}

void RadioButton::select() {
    if (group_ != nullptr) {
        group_->select(this);
    } else if (!selected_) {
        selected_ = true;
        if (onSelect_) {
            onSelect_();
        }
    }
}

Size RadioButton::preferredSize() const {
    return {string_utils::displayWidth(label_) + 4, 1};
}

void RadioButton::draw(Screen& screen) {
    if (!visible_ || width_ <= 0 || height_ <= 0) {
        return;
    }

    Style style = focused_ ? focusedStyle_ : normalStyle_;
    if (!enabled_) {
        style = normalStyle_.withDim();
    }

    const std::string text = std::string(selected_ ? "(*) " : "( ) ") + label_;
    Drawing::drawText(screen, {x_, y_, width_, 1}, text, style, Alignment::Left);
}

bool RadioButton::handleEvent(const Event& event) {
    if (!visible_ || !enabled_ || !focused_ || event.type != EventType::Key) {
        return false;
    }

    const KeyEvent& ke = event.key;
    if (ke.key == Key::Enter || (ke.key == Key::Character && !ke.ctrl && !ke.alt && ke.character == ' ')) {
        select();
        return true;
    }
    return false;
}

} // namespace cbitui
