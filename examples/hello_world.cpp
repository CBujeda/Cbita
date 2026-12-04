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
