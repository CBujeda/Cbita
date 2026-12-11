// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITUI_CORE_APPLICATION_HPP
#define CBITUI_CORE_APPLICATION_HPP

#include "cbitui/core/event.hpp"
#include "cbitui/core/input.hpp"
#include "cbitui/core/screen.hpp"
#include "cbitui/core/terminal_session.hpp"
#include "cbitui/graphics/renderer.hpp"
#include "cbitui/widgets/widget.hpp"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace cbitui {

/**
 * @brief Controla el ciclo de vida, el foco, los eventos y el renderizado de una app CbitUI.
 */
class Application {
public:
    Application();
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    /**
     * @brief Inicializa la sesión de terminal, dimensiones y buffer de pantalla.
     *
     * @param useAlternateScreen Si es true, utiliza el buffer de pantalla alternativa.
     * @return true si la inicialización fue exitosa.
     */
    bool init(bool useAlternateScreen = true);

    /**
     * @brief Establece el widget raíz de la interfaz (por ejemplo una Window o Panel).
     */
    void setRoot(Widget* root);
    void setRoot(Widget& root);
    Widget* root() const { return root_; }

    /**
     * @brief Registra un manejador global de eventos (se ejecuta antes que los widgets).
     *
     * Si devuelve true, el evento se considera consumido.
     */
    void onEvent(std::function<bool(const Event&)> handler) { globalEventHandler_ = std::move(handler); }

    /**
     * @brief Ejecuta el bucle principal de eventos y renderizado.
     *
     * Si init() no fue invocado previamente, lo invoca automáticamente.
     * @return 0 si terminó normalmente, 1 si falló la inicialización de terminal.
     */
    int run();

    /**
     * @brief Solicita la finalización limpia del bucle principal.
     */
    void quit();

    /**
     * @brief Marca la interfaz como pendiente de redibujado.
     */
    void requestRedraw();

    bool isRunning() const { return running_; }
    const std::string& lastError() const { return lastError_; }

    // Gestión de foco
    void refreshFocusables();
    void focusNext();
    void focusPrevious();
    void setFocus(Widget* widget);
    Widget* focusedWidget() const { return focused_; }

    /**
     * @brief Despacha un evento a través del sistema global, foco y árbol de widgets.
     */
    bool handleEvent(const Event& event);

    /**
     * @brief Dibuja el árbol de widgets raíz sobre el buffer de pantalla indicado.
     */
    void renderTo(Screen& targetScreen);

private:
    void applyResize(int width, int height);

    std::unique_ptr<TerminalSession> session_;
    Input input_;
    Screen screen_;
    Renderer renderer_;

    Widget* root_ = nullptr;
    Widget* focused_ = nullptr;
    std::vector<Widget*> focusables_;

    bool initialized_ = false;
    bool running_ = false;
    bool needsRedraw_ = true;
    std::string lastError_;

    std::function<bool(const Event&)> globalEventHandler_;
};

} // namespace cbitui

#endif
