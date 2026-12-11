// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/widgets/checkbox.hpp"

#include "cbitui/graphics/drawing.hpp"
#include "cbitui/utils/string_utils.hpp"

namespace cbitui {

Checkbox::Checkbox(std::string label, bool checked)
    : label_(std::move(label)), checked_(checked) {
    focusable_ = true;
    normalStyle_ = Style{}.withForeground(Color::White());
    focusedStyle_ = Style{}.withForeground(Color::Cyan()).withBold();
}

void Checkbox::setChecked(bool checked) {
    if (checked_ != checked) {
        checked_ = checked;
        if (onChange_) {
            onChange_(checked_);
        }
    }
}

void Checkbox::toggle() {
    setChecked(!checked_);
}

Size Checkbox::preferredSize() const {
    return {string_utils::displayWidth(label_) + 4, 1};
}

void Checkbox::draw(Screen& screen) {
    if (!visible_ || width_ <= 0 || height_ <= 0) {
        return;
    }

    Style style = focused_ ? focusedStyle_ : normalStyle_;
    if (!enabled_) {
        style = normalStyle_.withDim();
    }

    const std::string text = std::string(checked_ ? "[x] " : "[ ] ") + label_;
    Drawing::drawText(screen, {x_, y_, width_, 1}, text, style, Alignment::Left);
}

bool Checkbox::handleEvent(const Event& event) {
    if (!visible_ || !enabled_ || !focused_ || event.type != EventType::Key) {
        return false;
    }

    const KeyEvent& ke = event.key;
    if (ke.key == Key::Enter || (ke.key == Key::Character && !ke.ctrl && !ke.alt && ke.character == ' ')) {
        toggle();
        return true;
    }
    return false;
}

} // namespace cbitui
