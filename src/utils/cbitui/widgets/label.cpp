// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/widgets/label.hpp"

#include "cbitui/utils/string_utils.hpp"

#include <algorithm>

namespace cbitui {

Label::Label(std::string text, Style style, Alignment alignment)
    : text_(std::move(text)), style_(style), alignment_(alignment) {}

Size Label::preferredSize() const {
    if (width_ > 0 && height_ > 0) {
        return {width_, height_};
    }
    int maxLineWidth = 0;
    int lineCount = 1;
    std::size_t start = 0;
    while (start <= text_.size()) {
        const auto pos = text_.find('\n', start);
        const std::string_view line = (pos == std::string::npos)
            ? std::string_view(text_).substr(start)
            : std::string_view(text_).substr(start, pos - start);
        maxLineWidth = std::max(maxLineWidth, string_utils::displayWidth(line));
        if (pos == std::string::npos) {
            break;
        }
        ++lineCount;
        start = pos + 1;
    }
    return {maxLineWidth, lineCount};
}

void Label::draw(Screen& screen) {
    if (!visible_ || width_ <= 0 || height_ <= 0) {
        return;
    }

    const Style effectiveStyle = enabled_ ? style_ : style_.withDim();

    if (wrap_) {
        const auto lines = string_utils::wrapText(text_, width_);
        const int maxLines = std::min(height_, static_cast<int>(lines.size()));
        for (int i = 0; i < maxLines; ++i) {
            Drawing::drawText(screen, {x_, y_ + i, width_, 1}, lines[static_cast<std::size_t>(i)], effectiveStyle, alignment_);
        }
        return;
    }

    std::size_t start = 0;
    int row = 0;
    while (start <= text_.size() && row < height_) {
        const auto pos = text_.find('\n', start);
        const std::string_view line = (pos == std::string::npos)
            ? std::string_view(text_).substr(start)
            : std::string_view(text_).substr(start, pos - start);
        Drawing::drawText(screen, {x_, y_ + row, width_, 1}, line, effectiveStyle, alignment_);
        if (pos == std::string::npos) {
            break;
        }
        start = pos + 1;
        ++row;
    }
}

} // namespace cbitui
