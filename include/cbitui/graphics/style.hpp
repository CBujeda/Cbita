// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_GRAPHICS_STYLE_HPP
#define CBITUI_GRAPHICS_STYLE_HPP

#include "cbitui/graphics/color.hpp"

#include <string>

namespace cbitui {

/**
 * @brief Combina color de texto, color de fondo y atributos tipográficos de celda.
 */
struct Style {
    Color foreground = Color::Default();
    Color background = Color::Default();
    bool bold = false;
    bool dim = false;
    bool italic = false;
    bool underline = false;
    bool reverse = false;

    Style withForeground(Color color) const {
        Style copy = *this;
        copy.foreground = color;
        return copy;
    }

    Style withBackground(Color color) const {
        Style copy = *this;
        copy.background = color;
        return copy;
    }

    Style withBold(bool value = true) const {
        Style copy = *this;
        copy.bold = value;
        return copy;
    }

    Style withDim(bool value = true) const {
        Style copy = *this;
        copy.dim = value;
        return copy;
    }

    Style withItalic(bool value = true) const {
        Style copy = *this;
        copy.italic = value;
        return copy;
    }

    Style withUnderline(bool value = true) const {
        Style copy = *this;
        copy.underline = value;
        return copy;
    }

    Style withReverse(bool value = true) const {
        Style copy = *this;
        copy.reverse = value;
        return copy;
    }

    /**
     * @brief Genera la secuencia ANSI SGR completa (partiendo de reset 0) para este estilo.
     */
    std::string toAnsiSequence() const {
        std::string seq = "\033[0";
        if (bold)      seq += ";1";
        if (dim)       seq += ";2";
        if (italic)    seq += ";3";
        if (underline) seq += ";4";
        if (reverse)   seq += ";7";
        if (!foreground.isDefault()) {
            seq += ';';
            seq += foreground.toAnsiForeground();
        }
        if (!background.isDefault()) {
            seq += ';';
            seq += background.toAnsiBackground();
        }
        seq += 'm';
        return seq;
    }

    bool operator==(const Style& other) const {
        return foreground == other.foreground &&
               background == other.background &&
               bold == other.bold &&
               dim == other.dim &&
               italic == other.italic &&
               underline == other.underline &&
               reverse == other.reverse;
    }

    bool operator!=(const Style& other) const {
        return !(*this == other);
    }
};

} // namespace cbitui

#endif
