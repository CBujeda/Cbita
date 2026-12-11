// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_UTILS_STRING_UTILS_HPP
#define CBITUI_UTILS_STRING_UTILS_HPP

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace cbitui {

/**
 * @brief Representa un carácter UTF-8 decodificado y su anchura en columnas.
 */
struct Utf8Glyph {
    std::string bytes;
    uint32_t codepoint = 0;
    int width = 1;
};

namespace string_utils {

/**
 * @brief Calcula la anchura en columnas de terminal (0, 1 o 2) de un punto de código Unicode.
 *
 * Incluye soporte para caracteres de control, marcas combinantes y caracteres
 * de doble anchura (CJK / japonés / coreano / formas fullwidth / emojis).
 */
int codepointWidth(uint32_t codepoint);

/**
 * @brief Decodifica una cadena UTF-8 en una lista de glifos con su anchura.
 */
std::vector<Utf8Glyph> decodeUtf8(std::string_view text);

/**
 * @brief Calcula la anchura total en columnas de terminal de una cadena UTF-8.
 */
int displayWidth(std::string_view text);

/**
 * @brief Trunca una cadena UTF-8 para que no supere maxWidth columnas.
 */
std::string truncateToWidth(std::string_view text, int maxWidth, std::string_view ellipsis = "");

/**
 * @brief Rellena a la derecha una cadena UTF-8 hasta alcanzar targetWidth columnas.
 */
std::string padRight(std::string_view text, int targetWidth, char fill = ' ');

/**
 * @brief Divide un texto en líneas respetando saltos de línea y maxWidth columnas.
 */
std::vector<std::string> wrapText(std::string_view text, int maxWidth);

} // namespace string_utils

} // namespace cbitui

#endif
