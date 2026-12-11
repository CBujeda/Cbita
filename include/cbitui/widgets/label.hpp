// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_WIDGETS_LABEL_HPP
#define CBITUI_WIDGETS_LABEL_HPP

#include "cbitui/graphics/drawing.hpp"
#include "cbitui/graphics/style.hpp"
#include "cbitui/widgets/widget.hpp"

#include <string>

namespace cbitui {

/**
 * @brief Widget para mostrar texto estático o dinámico con estilo y alineación.
 */
class Label : public Widget {
public:
    explicit Label(std::string text = "", Style style = {}, Alignment alignment = Alignment::Left);

    void setText(std::string text) { text_ = std::move(text); }
    const std::string& text() const { return text_; }

    void setStyle(const Style& style) { style_ = style; }
    const Style& style() const { return style_; }

    void setAlignment(Alignment alignment) { alignment_ = alignment; }
    Alignment alignment() const { return alignment_; }

    void setWrap(bool wrap) { wrap_ = wrap; }
    bool wrap() const { return wrap_; }

    Size preferredSize() const override;
    void draw(Screen& screen) override;

private:
    std::string text_;
    Style style_{};
    Alignment alignment_ = Alignment::Left;
    bool wrap_ = false;
};

} // namespace cbitui

#endif
