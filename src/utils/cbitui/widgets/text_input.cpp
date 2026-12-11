// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/widgets/text_input.hpp"

#include "cbitui/graphics/drawing.hpp"

#include <algorithm>

namespace cbitui {

TextInput::TextInput(std::string placeholder)
    : placeholder_(std::move(placeholder)) {
    focusable_ = true;
    normalStyle_ = Style{}.withForeground(Color::White()).withBackground(Color::BrightBlack());
    focusedStyle_ = Style{}.withForeground(Color::BrightWhite()).withBackground(Color::Blue());
    placeholderStyle_ = Style{}.withForeground(Color::White()).withBackground(Color::BrightBlack()).withDim();
}

void TextInput::setText(std::string_view text) {
    glyphs_ = string_utils::decodeUtf8(text);
    if (maxLength_ > 0 && glyphs_.size() > maxLength_) {
        glyphs_.resize(maxLength_);
    }
    cursor_ = glyphs_.size();
}

std::string TextInput::text() const {
    std::string result;
    for (const auto& g : glyphs_) {
        result += g.bytes;
    }
    return result;
}

Size TextInput::preferredSize() const {
    return {std::max(16, width_), 1};
}

void TextInput::draw(Screen& screen) {
    if (!visible_ || width_ <= 0 || height_ <= 0) {
        return;
    }

    const Style bgStyle = !enabled_ ? normalStyle_.withDim()
                        : (focused_ ? focusedStyle_ : normalStyle_);
    Drawing::fillRect(screen, {x_, y_, width_, 1}, " ", bgStyle);

    if (glyphs_.empty() && !focused_) {
        Drawing::drawText(screen, {x_, y_, width_, 1}, placeholder_, placeholderStyle_, Alignment::Left);
        return;
    }

    // Calcular desplazamiento horizontal para que el cursor siempre sea visible
    std::size_t startIdx = 0;
    int colToCursor = 0;
    for (std::size_t i = 0; i < cursor_; ++i) {
        colToCursor += std::max(1, glyphs_[i].width);
    }
    while (colToCursor >= width_ && startIdx < cursor_) {
        colToCursor -= std::max(1, glyphs_[startIdx].width);
        ++startIdx;
    }

    int curX = x_;
    for (std::size_t i = startIdx; i < glyphs_.size() && curX < x_ + width_; ++i) {
        const auto& g = glyphs_[i];
        const int w = std::max(1, g.width);
        if (curX + w > x_ + width_) {
            break;
        }
        Style cellStyle = (focused_ && i == cursor_) ? bgStyle.withReverse() : bgStyle;
        screen.putText(curX, y_, g.bytes, cellStyle, w);
        curX += w;
    }

    // Cursor al final del texto
    if (focused_ && cursor_ == glyphs_.size() && curX < x_ + width_) {
        screen.putChar(curX, y_, ' ', bgStyle.withReverse());
    }
}

bool TextInput::handleEvent(const Event& event) {
    if (!visible_ || !enabled_ || !focused_ || event.type != EventType::Key) {
        return false;
    }

    const KeyEvent& ke = event.key;

    if (ke.key == Key::ArrowLeft) {
        if (cursor_ > 0) {
            --cursor_;
            return true;
        }
        return false;
    }

    if (ke.key == Key::ArrowRight) {
        if (cursor_ < glyphs_.size()) {
            ++cursor_;
            return true;
        }
        return false;
    }

    if (ke.key == Key::Home) {
        cursor_ = 0;
        return true;
    }

    if (ke.key == Key::End) {
        cursor_ = glyphs_.size();
        return true;
    }

    if (ke.key == Key::Backspace) {
        if (cursor_ > 0) {
            glyphs_.erase(glyphs_.begin() + static_cast<std::ptrdiff_t>(cursor_ - 1));
            --cursor_;
            if (onChange_) {
                onChange_(text());
            }
            return true;
        }
        return false;
    }

    if (ke.key == Key::Delete) {
        if (cursor_ < glyphs_.size()) {
            glyphs_.erase(glyphs_.begin() + static_cast<std::ptrdiff_t>(cursor_));
            if (onChange_) {
                onChange_(text());
            }
            return true;
        }
        return false;
    }

    if (ke.key == Key::Enter) {
        if (onSubmit_) {
            onSubmit_(text());
        }
        return true;
    }

    if (ke.key == Key::Character && !ke.ctrl && !ke.alt && !ke.text.empty()) {
        if (maxLength_ == 0 || glyphs_.size() < maxLength_) {
            auto decoded = string_utils::decodeUtf8(ke.text);
            for (auto& g : decoded) {
                if (maxLength_ > 0 && glyphs_.size() >= maxLength_) {
                    break;
                }
                glyphs_.insert(glyphs_.begin() + static_cast<std::ptrdiff_t>(cursor_), std::move(g));
                ++cursor_;
            }
            if (onChange_) {
                onChange_(text());
            }
            return true;
        }
    }

    return false;
}

} // namespace cbitui
