// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include <cbitui/cbitui.hpp>

int main() {
    cbitui::Application app;

    cbitui::Window window("Mi primera aplicación");

    cbitui::Label title("¡Hola, Clara!");

    cbitui::Button button("Salir");
    button.onClick([&]() {
        app.quit();
    });

    window.add(title);
    window.add(button);

    app.setRoot(window);

    return app.run();
}
