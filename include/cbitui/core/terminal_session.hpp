// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_CORE_TERMINAL_SESSION_HPP
#define CBITUI_CORE_TERMINAL_SESSION_HPP

#include <memory>
#include <string>

namespace cbitui {

/**
 * @brief Gestiona mediante RAII el modo interactivo de la terminal.
 *
 * Al construirse configura el modo sin eco ni modo canónico, oculta el cursor y
 * (opcionalmente) entra en la pantalla alternativa. Al destruirse restaura
 * automáticamente la configuración original de la terminal.
 */
class TerminalSession {
public:
    explicit TerminalSession(bool useAlternateScreen = true);
    ~TerminalSession();

    // Impedimos copiar una sesión para evitar restauraciones duplicadas.
    TerminalSession(const TerminalSession&) = delete;
    TerminalSession& operator=(const TerminalSession&) = delete;

    TerminalSession(TerminalSession&&) noexcept;
    TerminalSession& operator=(TerminalSession&&) noexcept;

    /**
     * @brief Indica si la sesión se ha iniciado de forma correcta.
     */
    bool isActive() const;

    /**
     * @brief Devuelve el mensaje de error de inicialización (vacío si no hubo error).
     */
    const std::string& getError() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace cbitui

#endif
