// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_CORE_EVENT_HPP
#define CBITUI_CORE_EVENT_HPP

#include "cbitui/core/key.hpp"

namespace cbitui {

/**
 * @brief Tipos de eventos despachados por el bucle de aplicación.
 */
enum class EventType {
    None,
    Key,
    Resize
};

/**
 * @brief Información de un evento de redimensionamiento de terminal.
 */
struct ResizeEvent {
    int width = 0;
    int height = 0;
};

/**
 * @brief Evento genérico de CbitUI (teclado, redimensionamiento, etc.).
 */
struct Event {
    EventType type = EventType::None;
    KeyEvent key{};
    ResizeEvent resize{};

    static Event fromKey(const KeyEvent& keyEvent) {
        Event ev;
        ev.type = EventType::Key;
        ev.key = keyEvent;
        return ev;
    }

    static Event fromResize(int width, int height) {
        Event ev;
        ev.type = EventType::Resize;
        ev.resize = {width, height};
        return ev;
    }
};

} // namespace cbitui

#endif
