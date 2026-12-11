// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/widgets/button.hpp"

#include "cbitui/graphics/drawing.hpp"
#include "cbitui/utils/string_utils.hpp"

namespace cbitui {

Button::Button(std::string label)
    : label_(std::move(label)) {
    focusable_ = true;
    normalStyle_ = Style{}.withForeground(Color::White());
    focusedStyle_ = Style{}.withForeground(Color::Black()).withBackground(Color::Cyan()).withBold();
}

void Button::click() {
    if (enabled_ && onClick_) {
        onClick_();
    }
}

Size Button::preferredSize() const {
    return {string_utils::displayWidth(label_) + 4, 1};
}

void Button::draw(Screen& screen) {
    if (!visible_ || width_ <= 0 || height_ <= 0) {
        return;
    }

    Style style = focused_ ? focusedStyle_ : normalStyle_;
    if (!enabled_) {
        style = normalStyle_.withDim();
    }

    const std::string text = "[ " + label_ + " ]";
    const int drawW = std::min(width_, string_utils::displayWidth(text));
    Drawing::drawText(screen, {x_, y_, drawW, 1}, text, style, Alignment::Left);
}

bool Button::handleEvent(const Event& event) {
    if (!visible_ || !enabled_ || !focused_ || event.type != EventType::Key) {
        return false;
    }

    const KeyEvent& ke = event.key;
    if (ke.key == Key::Enter || (ke.key == Key::Character && !ke.ctrl && !ke.alt && ke.character == ' ')) {
        click();
        return true;
    }
    return false;
}

} // namespace cbitui
