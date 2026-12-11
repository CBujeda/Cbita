// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_WIDGETS_BUTTON_HPP
#define CBITUI_WIDGETS_BUTTON_HPP

#include "cbitui/graphics/style.hpp"
#include "cbitui/widgets/widget.hpp"

#include <functional>
#include <string>

namespace cbitui {

/**
 * @brief Botón interactivo activable mediante Enter o Barra Espaciadora cuando tiene el foco.
 */
class Button : public Widget {
public:
    explicit Button(std::string label = "Button");

    void setLabel(std::string label) { label_ = std::move(label); }
    const std::string& label() const { return label_; }

    void onClick(std::function<void()> callback) { onClick_ = std::move(callback); }
    void click();

    void setNormalStyle(const Style& style) { normalStyle_ = style; }
    void setFocusedStyle(const Style& style) { focusedStyle_ = style; }

    Size preferredSize() const override;
    void draw(Screen& screen) override;
    bool handleEvent(const Event& event) override;

private:
    std::string label_;
    std::function<void()> onClick_;
    Style normalStyle_{};
    Style focusedStyle_{};
};

} // namespace cbitui

#endif
