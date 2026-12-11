// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_CORE_INPUT_HPP
#define CBITUI_CORE_INPUT_HPP

#include "cbitui/core/key.hpp"

#include <string>

namespace cbitui {

/**
 * @brief Lee e interpreta pulsaciones de teclado desde la entrada estándar.
 */
class Input {
public:
    /**
     * @brief Espera de forma bloqueante hasta recibir una tecla y devuelve su evento.
     */
    KeyEvent readKey();

    /**
     * @brief Espera hasta timeoutMs milisegundos por una pulsación de tecla.
     *
     * @param outEvent  Evento resultante si se leyó una tecla.
     * @param timeoutMs Tiempo máximo de espera en milisegundos (-1 = indefinido).
     * @return true si se recibió una tecla; false si expiró el tiempo o falló la lectura.
     */
    bool pollKey(KeyEvent& outEvent, int timeoutMs);

    /**
     * @brief Construye un evento de tecla especial (sin carácter asociado).
     */
    static KeyEvent makeKey(Key key, bool ctrl = false, bool alt = false);

    /**
     * @brief Construye un evento para un carácter ASCII.
     */
    static KeyEvent makeChar(char ch, bool ctrl = false, bool alt = false);

    /**
     * @brief Construye un evento para una secuencia UTF-8.
     */
    static KeyEvent makeUtf8Char(std::string utf8, bool alt = false);

    /**
     * @brief Interpreta una secuencia de escape CSI (sin el prefijo ESC '[').
     */
    static KeyEvent parseCSISequence(const std::string& sequence);

    /**
     * @brief Interpreta una secuencia de escape SS3 (sin el prefijo ESC 'O').
     */
    static KeyEvent parseSS3Sequence(char code);

private:
    static bool readByte(char& byte);
    static bool readByteWithTimeout(char& byte, int timeoutMs);
    static KeyEvent decodeInitialByte(char firstByte);
};

} // namespace cbitui

#endif
