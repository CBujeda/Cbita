// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_CORE_KEY_HPP
#define CBITUI_CORE_KEY_HPP

#include <string>

namespace cbitui {

/**
 * @brief Enumeración de teclas soportadas por CbitUI.
 */
enum class Key {
    Character,
    Enter,
    Tab,
    BackTab,
    Escape,
    Backspace,
    Delete,

    ArrowUp,
    ArrowDown,
    ArrowLeft,
    ArrowRight,

    Home,
    End,
    PageUp,
    PageDown,

    Unknown
};

/**
 * @brief Representa un evento de pulsación de tecla.
 *
 * Si key == Key::Character:
 *  - text contiene el carácter UTF-8 completo (ASCII o multibyte).
 *  - character contiene el byte ASCII si es un único byte, o '\0' si es multibyte.
 */
struct KeyEvent {
    Key key = Key::Unknown;
    char character = '\0';
    std::string text;
    bool ctrl = false;
    bool alt = false;

    bool operator==(const KeyEvent& other) const {
        return key == other.key &&
               character == other.character &&
               text == other.text &&
               ctrl == other.ctrl &&
               alt == other.alt;
    }

    bool operator!=(const KeyEvent& other) const {
        return !(*this == other);
    }
};

} // namespace cbitui

#endif
