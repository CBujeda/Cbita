// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_WIDGETS_PANEL_HPP
#define CBITUI_WIDGETS_PANEL_HPP

#include "cbitui/graphics/border.hpp"
#include "cbitui/graphics/style.hpp"
#include "cbitui/layout/layout.hpp"
#include "cbitui/widgets/widget.hpp"

#include <memory>
#include <string>
#include <vector>

namespace cbitui {

/**
 * @brief Contenedor que agrupa widgets hijos, con borde, título y layout opcionales.
 */
class Panel : public Widget {
public:
    explicit Panel(BorderStyle border = BorderStyle::None, std::string title = "");

    void add(Widget* child);
    void add(Widget& child);
    void clearChildren();

    const std::vector<Widget*>& children() const { return children_; }

    void setLayout(std::unique_ptr<Layout> layout);
    Layout* layout() const { return layout_.get(); }

    void setBorder(BorderStyle border) { border_ = border; }
    BorderStyle border() const { return border_; }

    void setTitle(std::string title) { title_ = std::move(title); }
    const std::string& title() const { return title_; }

    void setBackgroundStyle(const Style& style) { backgroundStyle_ = style; }
    void setBorderStyle(const Style& style) { borderStyle_ = style; }
    void setTitleStyle(const Style& style) { titleStyle_ = style; }

    /**
     * @brief Devuelve el área interior disponible para los widgets hijos.
     */
    Rect contentBounds() const;

    /**
     * @brief Aplica el layout asignado (si existe) a los hijos.
     */
    void performLayout();

    void draw(Screen& screen) override;
    bool handleEvent(const Event& event) override;
    void collectFocusable(std::vector<Widget*>& outList) override;

protected:
    std::vector<Widget*> children_;
    std::unique_ptr<Layout> layout_;

    BorderStyle border_ = BorderStyle::None;
    std::string title_;
    Style backgroundStyle_{};
    Style borderStyle_{};
    Style titleStyle_{};
};

} // namespace cbitui

#endif
