// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_WIDGETS_TEXT_INPUT_HPP
#define CBITUI_WIDGETS_TEXT_INPUT_HPP

#include "cbitui/graphics/style.hpp"
#include "cbitui/utils/string_utils.hpp"
#include "cbitui/widgets/widget.hpp"

#include <functional>
#include <string>
#include <vector>

namespace cbitui {

/**
 * @brief Campo de entrada de texto editable con soporte UTF-8 y cursor desplazable.
 */
class TextInput : public Widget {
public:
    explicit TextInput(std::string placeholder = "");

    void setText(std::string_view text);
    std::string text() const;

    void setPlaceholder(std::string placeholder) { placeholder_ = std::move(placeholder); }
    const std::string& placeholder() const { return placeholder_; }

    void setMaxLength(std::size_t maxLen) { maxLength_ = maxLen; }
    std::size_t cursorPosition() const { return cursor_; }

    void onChange(std::function<void(const std::string&)> callback) { onChange_ = std::move(callback); }
    void onSubmit(std::function<void(const std::string&)> callback) { onSubmit_ = std::move(callback); }

    Size preferredSize() const override;
    void draw(Screen& screen) override;
    bool handleEvent(const Event& event) override;

private:
    std::vector<Utf8Glyph> glyphs_;
    std::size_t cursor_ = 0;
    std::size_t maxLength_ = 0; // 0 = sin límite
    std::string placeholder_;

    Style normalStyle_{};
    Style focusedStyle_{};
    Style placeholderStyle_{};

    std::function<void(const std::string&)> onChange_;
    std::function<void(const std::string&)> onSubmit_;
};

} // namespace cbitui

#endif
