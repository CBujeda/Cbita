// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_LAYOUT_GRID_LAYOUT_HPP
#define CBITUI_LAYOUT_GRID_LAYOUT_HPP

#include "cbitui/layout/layout.hpp"

namespace cbitui {

/**
 * @brief Organiza los widgets hijos en una cuadrícula de filas y columnas.
 */
class GridLayout : public Layout {
public:
    explicit GridLayout(int columns = 2, int horizontalSpacing = 1, int verticalSpacing = 1, Insets padding = {});

    void setColumns(int columns);
    int columns() const { return columns_; }

    void setHorizontalSpacing(int spacing);
    void setVerticalSpacing(int spacing);

    void arrange(const Rect& bounds, const std::vector<Widget*>& children) const override;

private:
    int columns_ = 2;
    int horizontalSpacing_ = 1;
    int verticalSpacing_ = 1;
};

} // namespace cbitui

#endif
