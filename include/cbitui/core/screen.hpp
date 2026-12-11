// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_CORE_SCREEN_HPP
#define CBITUI_CORE_SCREEN_HPP

#include "cbitui/core/cell.hpp"
#include "cbitui/graphics/style.hpp"
#include "cbitui/utils/geometry.hpp"

#include <string_view>
#include <vector>

namespace cbitui {

/**
 * @brief Buffer bidimensional de celdas que representa el contenido de la pantalla.
 *
 * Screen desacopla los widgets y el dibujo de la terminal física.
 */
class Screen {
public:
    Screen() = default;
    Screen(int width, int height);

    /**
     * @brief Redimensiona la pantalla y reinicia todas sus celdas al estilo por defecto.
     */
    void resize(int width, int height);

    /**
     * @brief Limpia toda la pantalla rellenando con espacios y el estilo indicado.
     */
    void clear(const Style& style = {});

    int width() const { return width_; }
    int height() const { return height_; }
    Size size() const { return {width_, height_}; }
    Rect bounds() const { return {0, 0, width_, height_}; }

    bool inBounds(int x, int y) const;

    /**
     * @brief Asigna una celda en la posición (x, y) manteniendo consistencia de glifos anchos.
     */
    void setCell(int x, int y, const Cell& cell);

    /**
     * @brief Obtiene la celda en (x, y). Si está fuera de límites devuelve una celda vacía.
     */
    const Cell& getCell(int x, int y) const;

    /**
     * @brief Escribe un carácter ASCII en (x, y) con el estilo indicado.
     */
    void putChar(int x, int y, char ch, const Style& style = {});

    /**
     * @brief Escribe una cadena UTF-8 a partir de (x, y), respetando caracteres de doble anchura.
     *
     * @param maxWidth Límite máximo de columnas a escribir (-1 = hasta el borde derecho).
     * @return Número de columnas efectivamente escritas.
     */
    int putText(int x, int y, std::string_view utf8Text, const Style& style = {}, int maxWidth = -1);

private:
    std::size_t index(int x, int y) const {
        return static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) + static_cast<std::size_t>(x);
    }

    void clearWideConflict(int x, int y);

    int width_ = 0;
    int height_ = 0;
    std::vector<Cell> cells_;
};

} // namespace cbitui

#endif
