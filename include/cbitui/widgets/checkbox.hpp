// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_WIDGETS_CHECKBOX_HPP
#define CBITUI_WIDGETS_CHECKBOX_HPP

#include "cbitui/graphics/style.hpp"
#include "cbitui/widgets/widget.hpp"

#include <functional>
#include <string>

namespace cbitui {

/**
 * @brief Casilla de verificación marcable con Enter o Barra Espaciadora.
 */
class Checkbox : public Widget {
public:
    explicit Checkbox(std::string label = "", bool checked = false);

    void setLabel(std::string label) { label_ = std::move(label); }
    const std::string& label() const { return label_; }

    bool isChecked() const { return checked_; }
    void setChecked(bool checked);
    void toggle();

    void onChange(std::function<void(bool)> callback) { onChange_ = std::move(callback); }

    Size preferredSize() const override;
    void draw(Screen& screen) override;
    bool handleEvent(const Event& event) override;

private:
    std::string label_;
    bool checked_ = false;
    Style normalStyle_{};
    Style focusedStyle_{};
    std::function<void(bool)> onChange_;
};

} // namespace cbitui

#endif
