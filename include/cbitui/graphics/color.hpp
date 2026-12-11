// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_GRAPHICS_COLOR_HPP
#define CBITUI_GRAPHICS_COLOR_HPP

#include <cstdint>
#include <string>

namespace cbitui {

/**
 * @brief Representa un color de terminal (por defecto, 16 básicos, paleta 256 o RGB 24-bit).
 */
class Color {
public:
    enum class Kind {
        Default,
        Basic,
        Indexed,
        Rgb
    };

    constexpr Color() = default;

    static constexpr Color Default() { return Color(); }

    // Colores ANSI estándar (0..7)
    static constexpr Color Black()   { return fromBasic(0); }
    static constexpr Color Red()     { return fromBasic(1); }
    static constexpr Color Green()   { return fromBasic(2); }
    static constexpr Color Yellow()  { return fromBasic(3); }
    static constexpr Color Blue()    { return fromBasic(4); }
    static constexpr Color Magenta() { return fromBasic(5); }
    static constexpr Color Cyan()    { return fromBasic(6); }
    static constexpr Color White()   { return fromBasic(7); }

    // Colores ANSI brillantes (8..15)
    static constexpr Color BrightBlack()   { return fromBasic(8); }
    static constexpr Color BrightRed()     { return fromBasic(9); }
    static constexpr Color BrightGreen()   { return fromBasic(10); }
    static constexpr Color BrightYellow()  { return fromBasic(11); }
    static constexpr Color BrightBlue()    { return fromBasic(12); }
    static constexpr Color BrightMagenta() { return fromBasic(13); }
    static constexpr Color BrightCyan()    { return fromBasic(14); }
    static constexpr Color BrightWhite()   { return fromBasic(15); }

    // Paleta de 256 colores (0..255)
    static constexpr Color indexed(uint8_t index) {
        Color c;
        c.kind_ = Kind::Indexed;
        c.r_ = index;
        return c;
    }

    // Color verdadero RGB (24-bit)
    static constexpr Color rgb(uint8_t r, uint8_t g, uint8_t b) {
        Color c;
        c.kind_ = Kind::Rgb;
        c.r_ = r;
        c.g_ = g;
        c.b_ = b;
        return c;
    }

    constexpr Kind kind() const { return kind_; }
    constexpr bool isDefault() const { return kind_ == Kind::Default; }
    constexpr uint8_t index() const { return r_; }
    constexpr uint8_t red() const { return r_; }
    constexpr uint8_t green() const { return g_; }
    constexpr uint8_t blue() const { return b_; }

    /**
     * @brief Devuelve el parámetro SGR ANSI para color de texto (primer plano).
     */
    std::string toAnsiForeground() const;

    /**
     * @brief Devuelve el parámetro SGR ANSI para color de fondo.
     */
    std::string toAnsiBackground() const;

    constexpr bool operator==(const Color& other) const {
        return kind_ == other.kind_ && r_ == other.r_ && g_ == other.g_ && b_ == other.b_;
    }

    constexpr bool operator!=(const Color& other) const {
        return !(*this == other);
    }

private:
    static constexpr Color fromBasic(uint8_t code) {
        Color c;
        c.kind_ = Kind::Basic;
        c.r_ = code;
        return c;
    }

    Kind kind_ = Kind::Default;
    uint8_t r_ = 0;
    uint8_t g_ = 0;
    uint8_t b_ = 0;
};

} // namespace cbitui

#endif
