// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_LAYOUT_LAYOUT_HPP
#define CBITUI_LAYOUT_LAYOUT_HPP

#include "cbitui/utils/geometry.hpp"
#include "cbitui/widgets/widget.hpp"

#include <algorithm>
#include <vector>

namespace cbitui {

/**
 * @brief Márgenes internos (padding) para un layout.
 */
struct Insets {
    int top = 0;
    int right = 0;
    int bottom = 0;
    int left = 0;

    static constexpr Insets all(int value) {
        return {value, value, value, value};
    }

    static constexpr Insets symmetric(int vertical, int horizontal) {
        return {vertical, horizontal, vertical, horizontal};
    }
};

/**
 * @brief Interfaz base para gestores de distribución automática de widgets.
 */
class Layout {
public:
    virtual ~Layout() = default;

    /**
     * @brief Calcula y asigna posición y tamaño a cada widget hijo dentro de bounds.
     */
    virtual void arrange(const Rect& bounds, const std::vector<Widget*>& children) const = 0;

    void setSpacing(int spacing) { spacing_ = std::max(0, spacing); }
    int spacing() const { return spacing_; }

    void setPadding(const Insets& padding) { padding_ = padding; }
    const Insets& padding() const { return padding_; }

protected:
    Rect innerRect(const Rect& bounds) const {
        return bounds.inset(padding_.top, padding_.right, padding_.bottom, padding_.left);
    }

    int spacing_ = 0;
    Insets padding_{};
};

} // namespace cbitui

#endif
