// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_GRAPHICS_RENDERER_HPP
#define CBITUI_GRAPHICS_RENDERER_HPP

#include "cbitui/core/screen.hpp"

#include <string>

namespace cbitui {

/**
 * @brief Renderizador diferencial con doble buffer.
 *
 * Compara el buffer actual (Screen) con el último renderizado y emite únicamente
 * las secuencias ANSI correspondientes a las celdas que han cambiado, evitando
 * parpadeos y minimizando operaciones de E/S sobre la terminal.
 */
class Renderer {
public:
    Renderer() = default;

    /**
     * @brief Calcula la secuencia ANSI mínima para actualizar la terminal al estado de current.
     *
     * Actualiza internamente el buffer anterior al estado de current.
     */
    std::string buildDiff(const Screen& current);

    /**
     * @brief Renderiza las diferencias de current directamente sobre la terminal.
     */
    void render(const Screen& current);

    /**
     * @brief Fuerza un redibujado completo en el siguiente render() o buildDiff().
     */
    void invalidate();

private:
    Screen previousBuffer_{};
    bool forceFull_ = true;
};

} // namespace cbitui

#endif
