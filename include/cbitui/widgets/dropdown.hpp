// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_WIDGETS_DROPDOWN_HPP
#define CBITUI_WIDGETS_DROPDOWN_HPP

#include "cbitui/graphics/style.hpp"
#include "cbitui/widgets/widget.hpp"

#include <functional>
#include <string>
#include <vector>

namespace cbitui {

/**
 * @brief Selector desplegable de opciones.
 */
class Dropdown : public Widget {
public:
    explicit Dropdown(std::vector<std::string> options = {});

    void setOptions(std::vector<std::string> options);
    const std::vector<std::string>& options() const { return options_; }

    int selectedIndex() const { return selectedIndex_; }
    void setSelectedIndex(int index);
    std::string selectedOption() const;

    bool isExpanded() const { return expanded_; }
    void setExpanded(bool expanded);

    void onSelect(std::function<void(int, const std::string&)> callback) { onSelect_ = std::move(callback); }

    void setFocused(bool value) override;
    Size preferredSize() const override;
    void draw(Screen& screen) override;
    bool handleEvent(const Event& event) override;

private:
    std::vector<std::string> options_;
    int selectedIndex_ = -1;
    int highlightedIndex_ = -1;
    bool expanded_ = false;

    Style normalStyle_{};
    Style focusedStyle_{};
    Style optionStyle_{};
    Style highlightedStyle_{};

    std::function<void(int, const std::string&)> onSelect_;
};

} // namespace cbitui

#endif
