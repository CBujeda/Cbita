// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_GRAPHICS_BORDER_HPP
#define CBITUI_GRAPHICS_BORDER_HPP

#include <string>

namespace cbitui {

/**
 * @brief Estilos de borde disponibles para marcos, paneles y ventanas.
 */
enum class BorderStyle {
    None,
    Single,
    Double,
    Rounded,
    Ascii
};

/**
 * @brief Conjunto de caracteres UTF-8 que conforman un borde rectangular.
 */
struct BorderChars {
    std::string topLeft;
    std::string topRight;
    std::string bottomLeft;
    std::string bottomRight;
    std::string horizontal;
    std::string vertical;
};

/**
 * @brief Obtiene los caracteres correspondientes a un estilo de borde.
 */
BorderChars getBorderChars(BorderStyle style);

} // namespace cbitui

#endif
