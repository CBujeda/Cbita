// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/widgets/progress_bar.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace cbitui {

ProgressBar::ProgressBar(float progress) {
    setProgress(progress);
    filledStyle_ = Style{}.withForeground(Color::Green());
    emptyStyle_ = Style{}.withForeground(Color::BrightBlack());
    labelStyle_ = Style{}.withForeground(Color::White()).withBold();
}

void ProgressBar::setProgress(float progress) {
    progress_ = std::clamp(progress, 0.0f, 1.0f);
}

Size ProgressBar::preferredSize() const {
    return {24, 1};
}

void ProgressBar::draw(Screen& screen) {
    if (!visible_ || width_ <= 0 || height_ <= 0) {
        return;
    }

    std::string suffix;
    int suffixWidth = 0;
    if (showPercentage_ && width_ >= 8) {
        const int percent = static_cast<int>(std::round(progress_ * 100.0f));
        suffix = " " + std::to_string(percent) + "%";
        suffixWidth = static_cast<int>(suffix.size());
    }

    const int barWidth = std::max(0, width_ - suffixWidth);
    const int filled = static_cast<int>(std::round(progress_ * static_cast<float>(barWidth)));

    for (int i = 0; i < barWidth; ++i) {
        if (i < filled) {
            screen.putText(x_ + i, y_, "█", filledStyle_, 1);
        } else {
            screen.putText(x_ + i, y_, "░", emptyStyle_, 1);
        }
    }

    if (!suffix.empty()) {
        screen.putText(x_ + barWidth, y_, suffix, labelStyle_, suffixWidth);
    }
}

} // namespace cbitui
