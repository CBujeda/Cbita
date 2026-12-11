// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_WIDGETS_PROGRESS_BAR_HPP
#define CBITUI_WIDGETS_PROGRESS_BAR_HPP

#include "cbitui/graphics/style.hpp"
#include "cbitui/widgets/widget.hpp"

#include <string>

namespace cbitui {

/**
 * @brief Barra de progreso visual con valor normalizado en [0.0, 1.0].
 */
class ProgressBar : public Widget {
public:
    explicit ProgressBar(float progress = 0.0f);

    void setProgress(float progress);
    float progress() const { return progress_; }

    void setShowPercentage(bool show) { showPercentage_ = show; }
    bool showPercentage() const { return showPercentage_; }

    void setFilledStyle(const Style& style) { filledStyle_ = style; }
    void setEmptyStyle(const Style& style) { emptyStyle_ = style; }

    Size preferredSize() const override;
    void draw(Screen& screen) override;

private:
    float progress_ = 0.0f;
    bool showPercentage_ = true;
    Style filledStyle_{};
    Style emptyStyle_{};
    Style labelStyle_{};
};

} // namespace cbitui

#endif
