// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_CORE_TERMINAL_HPP
#define CBITUI_CORE_TERMINAL_HPP

#include "cbitui/utils/geometry.hpp"

#include <string_view>

namespace cbitui {

/**
 * @brief Operaciones básicas de bajo nivel sobre la terminal del sistema operativo.
 */
class Terminal {
public:
    /**
     * @brief Limpia la pantalla de la terminal y sitúa el cursor en (1, 1).
     */
    static void clear();

    /**
     * @brief Coloca el cursor en una posición determinada (coordenadas 1-based).
     *
     * @param row    Fila de destino (empieza en 1).
     * @param column Columna de destino (empieza en 1).
     */
    static void setCursorPosition(int row, int column);

    /**
     * @brief Oculta el cursor de la terminal.
     */
    static void hideCursor();

    /**
     * @brief Muestra el cursor de la terminal.
     */
    static void showCursor();

    /**
     * @brief Activa el buffer de pantalla alternativa de la terminal.
     */
    static void enterAlternateScreen();

    /**
     * @brief Restaura el buffer principal de la terminal.
     */
    static void exitAlternateScreen();

    /**
     * @brief Restablece colores y atributos ANSI a los valores por defecto.
     */
    static void resetStyle();

    /**
     * @brief Escribe texto/secuencias ANSI en la terminal y vacía el buffer de salida.
     */
    static void write(std::string_view text);

    /**
     * @brief Fuerza el volcado del buffer de salida estándar.
     */
    static void flush();

    /**
     * @brief Obtiene las dimensiones actuales (columnas x filas) de la terminal.
     */
    static Size getSize();

    /**
     * @brief Comprueba si entrada y salida estándar están conectadas a una terminal interactiva.
     */
    static bool isInteractive();
};

} // namespace cbitui

#endif
