// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_LAYOUT_HORIZONTAL_LAYOUT_HPP
#define CBITUI_LAYOUT_HORIZONTAL_LAYOUT_HPP

#include "cbitui/layout/layout.hpp"

namespace cbitui {

/**
 * @brief Organiza los widgets hijos uno al lado del otro en fila.
 */
class HorizontalLayout : public Layout {
public:
    explicit HorizontalLayout(int spacing = 1, Insets padding = {});

    void arrange(const Rect& bounds, const std::vector<Widget*>& children) const override;
};

} // namespace cbitui

#endif
