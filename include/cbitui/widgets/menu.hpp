// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_WIDGETS_MENU_HPP
#define CBITUI_WIDGETS_MENU_HPP

#include "cbitui/graphics/style.hpp"
#include "cbitui/widgets/widget.hpp"

#include <functional>
#include <string>
#include <vector>

namespace cbitui {

/**
 * @brief Entrada individual de un menú.
 */
struct MenuItem {
    std::string label;
    std::function<void()> action;
    bool enabled = true;
};

/**
 * @brief Orientación de un menú (horizontal como barra o vertical como lista de comandos).
 */
enum class MenuOrientation {
    Vertical,
    Horizontal
};

/**
 * @brief Menú interactivo con acciones asociadas a cada opción.
 */
class Menu : public Widget {
public:
    explicit Menu(MenuOrientation orientation = MenuOrientation::Vertical);

    void addItem(std::string label, std::function<void()> action, bool enabled = true);
    void clearItems();

    const std::vector<MenuItem>& items() const { return items_; }
    int selectedIndex() const { return selectedIndex_; }
    void setSelectedIndex(int index);

    void setOrientation(MenuOrientation orientation) { orientation_ = orientation; }
    MenuOrientation orientation() const { return orientation_; }

    Size preferredSize() const override;
    void draw(Screen& screen) override;
    bool handleEvent(const Event& event) override;

private:
    void moveSelection(int delta);

    MenuOrientation orientation_ = MenuOrientation::Vertical;
    std::vector<MenuItem> items_;
    int selectedIndex_ = -1;

    Style normalStyle_{};
    Style selectedStyle_{};
    Style disabledStyle_{};
};

} // namespace cbitui

#endif
