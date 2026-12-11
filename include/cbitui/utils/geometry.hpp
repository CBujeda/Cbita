// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_UTILS_GEOMETRY_HPP
#define CBITUI_UTILS_GEOMETRY_HPP

namespace cbitui {

/**
 * @brief Representa una posición bidimensional (columna, fila) basada en cero.
 */
struct Point {
    int x = 0;
    int y = 0;

    bool operator==(const Point& other) const {
        return x == other.x && y == other.y;
    }

    bool operator!=(const Point& other) const {
        return !(*this == other);
    }
};

/**
 * @brief Representa unas dimensiones (ancho, alto) en celdas de terminal.
 */
struct Size {
    int width = 0;
    int height = 0;

    bool isEmpty() const {
        return width <= 0 || height <= 0;
    }

    bool operator==(const Size& other) const {
        return width == other.width && height == other.height;
    }

    bool operator!=(const Size& other) const {
        return !(*this == other);
    }
};

/**
 * @brief Representa un rectángulo en coordenadas de pantalla.
 */
struct Rect {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

    int left() const { return x; }
    int top() const { return y; }
    int right() const { return x + width; }
    int bottom() const { return y + height; }

    Point origin() const { return {x, y}; }
    Size size() const { return {width, height}; }

    bool isEmpty() const {
        return width <= 0 || height <= 0;
    }

    bool contains(int px, int py) const;
    bool contains(const Point& p) const;
    Rect intersect(const Rect& other) const;
    Rect inset(int topInset, int rightInset, int bottomInset, int leftInset) const;
    Rect inset(int all) const;

    bool operator==(const Rect& other) const {
        return x == other.x && y == other.y &&
               width == other.width && height == other.height;
    }

    bool operator!=(const Rect& other) const {
        return !(*this == other);
    }
};

} // namespace cbitui

#endif
