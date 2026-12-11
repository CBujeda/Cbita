// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_WIDGETS_WIDGET_HPP
#define CBITUI_WIDGETS_WIDGET_HPP

#include "cbitui/core/event.hpp"
#include "cbitui/core/screen.hpp"
#include "cbitui/utils/geometry.hpp"

#include <vector>

namespace cbitui {

/**
 * @brief Clase base abstracta para todos los componentes de interfaz de CbitUI.
 */
class Widget {
public:
    virtual ~Widget() = default;

    /**
     * @brief Dibuja el componente sobre el buffer Screen.
     */
    virtual void draw(Screen& screen) = 0;

    /**
     * @brief Procesa un evento recibido.
     *
     * @return true si el componente consumió el evento o cambió su estado visual.
     */
    virtual bool handleEvent(const Event& event);

    /**
     * @brief Devuelve el tamaño preferido por el componente para los layouts automáticos.
     */
    virtual Size preferredSize() const;

    /**
     * @brief Recopila en outList todos los widgets enfocables en este subárbol.
     */
    virtual void collectFocusable(std::vector<Widget*>& outList);

    void setPosition(int newX, int newY);
    void setSize(int newWidth, int newHeight);
    void setBounds(const Rect& rect);

    int x() const { return x_; }
    int y() const { return y_; }
    int width() const { return width_; }
    int height() const { return height_; }
    Rect bounds() const { return {x_, y_, width_, height_}; }

    bool isVisible() const { return visible_; }
    void setVisible(bool value) { visible_ = value; }

    bool isEnabled() const { return enabled_; }
    void setEnabled(bool value) { enabled_ = value; }

    bool isFocusable() const { return focusable_; }
    void setFocusable(bool value) { focusable_ = value; }

    bool isFocused() const { return focused_; }
    virtual void setFocused(bool value) { focused_ = value; }

protected:
    int x_ = 0;
    int y_ = 0;
    int width_ = 0;
    int height_ = 0;

    bool visible_ = true;
    bool enabled_ = true;
    bool focusable_ = false;
    bool focused_ = false;
};

} // namespace cbitui

#endif
