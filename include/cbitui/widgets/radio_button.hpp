// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_WIDGETS_RADIO_BUTTON_HPP
#define CBITUI_WIDGETS_RADIO_BUTTON_HPP

#include "cbitui/graphics/style.hpp"
#include "cbitui/widgets/widget.hpp"

#include <functional>
#include <string>
#include <vector>

namespace cbitui {

class RadioButton;

/**
 * @brief Grupo de selección exclusiva para varios RadioButton.
 */
class RadioGroup {
public:
    void add(RadioButton* button);
    void select(RadioButton* button);
    RadioButton* selected() const { return selected_; }

    void onChange(std::function<void(RadioButton*)> callback) { onChange_ = std::move(callback); }

private:
    std::vector<RadioButton*> buttons_;
    RadioButton* selected_ = nullptr;
    std::function<void(RadioButton*)> onChange_;
};

/**
 * @brief Botón de opción de selección exclusiva.
 */
class RadioButton : public Widget {
public:
    explicit RadioButton(std::string label = "", RadioGroup* group = nullptr, bool selected = false);

    void setLabel(std::string label) { label_ = std::move(label); }
    const std::string& label() const { return label_; }

    void setGroup(RadioGroup* group);
    RadioGroup* group() const { return group_; }

    bool isSelected() const { return selected_; }
    void setSelected(bool selected);
    void select();

    void onSelect(std::function<void()> callback) { onSelect_ = std::move(callback); }

    Size preferredSize() const override;
    void draw(Screen& screen) override;
    bool handleEvent(const Event& event) override;

private:
    friend class RadioGroup;
    void setSelectedInternal(bool selected) { selected_ = selected; }

    std::string label_;
    RadioGroup* group_ = nullptr;
    bool selected_ = false;

    Style normalStyle_{};
    Style focusedStyle_{};
    std::function<void()> onSelect_;
};

} // namespace cbitui

#endif
