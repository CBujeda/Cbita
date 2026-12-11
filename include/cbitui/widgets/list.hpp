// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_WIDGETS_LIST_HPP
#define CBITUI_WIDGETS_LIST_HPP

#include "cbitui/graphics/style.hpp"
#include "cbitui/widgets/widget.hpp"

#include <functional>
#include <string>
#include <vector>

namespace cbitui {

/**
 * @brief Lista desplazable de elementos seleccionables por teclado.
 */
class List : public Widget {
public:
    explicit List(std::vector<std::string> items = {});

    void setItems(std::vector<std::string> items);
    void addItem(std::string item);
    void clearItems();

    const std::vector<std::string>& items() const { return items_; }

    int selectedIndex() const { return selectedIndex_; }
    void setSelectedIndex(int index);
    std::string selectedItem() const;

    void onSelect(std::function<void(int, const std::string&)> callback) { onSelect_ = std::move(callback); }
    void onActivate(std::function<void(int, const std::string&)> callback) { onActivate_ = std::move(callback); }

    Size preferredSize() const override;
    void draw(Screen& screen) override;
    bool handleEvent(const Event& event) override;

private:
    void ensureSelectionVisible();

    std::vector<std::string> items_;
    int selectedIndex_ = -1;
    int scrollOffset_ = 0;

    Style normalStyle_{};
    Style selectedStyle_{};
    Style focusedSelectedStyle_{};

    std::function<void(int, const std::string&)> onSelect_;
    std::function<void(int, const std::string&)> onActivate_;
};

} // namespace cbitui

#endif
