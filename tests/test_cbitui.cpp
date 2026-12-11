// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include <cbitui/cbitui.hpp>

#include <cassert>
#include <iostream>
#include <string>

using namespace cbitui;

namespace {

void testGeometry() {
    Rect a{2, 3, 10, 5};
    assert(a.left() == 2 && a.top() == 3 && a.right() == 12 && a.bottom() == 8);
    assert(a.contains(2, 3));
    assert(a.contains(11, 7));
    assert(!a.contains(12, 7));
    assert(!a.contains(1, 3));

    Rect b{8, 5, 10, 10};
    Rect inter = a.intersect(b);
    assert(inter == (Rect{8, 5, 4, 3}));

    Rect inset = a.inset(1);
    assert(inset == (Rect{3, 4, 8, 3}));
}

void testStringUtilsUtf8() {
    assert(string_utils::displayWidth("Hola") == 4);
    assert(string_utils::displayWidth("¡Hola, Clara!") == 13);
    // Caracteres japoneses (doble anchura: 3 caracteres = 6 columnas)
    assert(string_utils::displayWidth("日本語") == 6);
    assert(string_utils::displayWidth("A日B") == 4);

    assert(string_utils::truncateToWidth("日本語テスト", 6) == "日本語");
    assert(string_utils::truncateToWidth("Hola mundo", 7, "...") == "Hola...");
    assert(string_utils::padRight("Hi", 5, '.') == "Hi...");

    auto wrapped = string_utils::wrapText("abcdef\ngh", 4);
    assert(wrapped.size() == 3);
    assert(wrapped[0] == "abcd");
    assert(wrapped[1] == "ef");
    assert(wrapped[2] == "gh");
}

void testColorAndStyle() {
    assert(Color::Red().toAnsiForeground() == "31");
    assert(Color::BrightCyan().toAnsiForeground() == "96");
    assert(Color::Blue().toAnsiBackground() == "44");
    assert(Color::indexed(208).toAnsiForeground() == "38;5;208");
    assert(Color::rgb(10, 20, 30).toAnsiBackground() == "48;2;10;20;30");

    Style s = Style{}.withForeground(Color::Green()).withBold().withUnderline();
    assert(s.toAnsiSequence() == "\033[0;1;4;32m");
}

void testScreenAndWideChars() {
    Screen screen(20, 5);
    assert(screen.width() == 20 && screen.height() == 5);

    screen.putChar(2, 1, 'H');
    screen.putChar(3, 1, 'o');
    screen.putChar(4, 1, 'l');
    screen.putChar(5, 1, 'a');
    assert(screen.getCell(2, 1).glyph == "H");
    assert(screen.getCell(5, 1).glyph == "a");

    // Caracteres japoneses de doble anchura
    int written = screen.putText(0, 2, "日本");
    assert(written == 4);
    assert(screen.getCell(0, 2).glyph == "日");
    assert(screen.getCell(0, 2).width == 2);
    assert(screen.getCell(1, 2).isContinuation());
    assert(screen.getCell(2, 2).glyph == "本");
    assert(screen.getCell(3, 2).isContinuation());

    // Sobrescribir la mitad derecha de '日' limpia la celda izquierda huérfana
    screen.putChar(1, 2, 'X');
    assert(screen.getCell(0, 2).glyph == " ");
    assert(screen.getCell(0, 2).width == 1);
    assert(screen.getCell(1, 2).glyph == "X");
}

void testRendererDiffing() {
    Screen screen(10, 3);
    Renderer renderer;

    screen.putText(0, 0, "Hola");
    std::string firstDiff = renderer.buildDiff(screen);
    assert(!firstDiff.empty());
    assert(firstDiff.find("Hola") != std::string::npos);

    // Sin cambios -> diff completamente vacío (cero parpadeo)
    std::string secondDiff = renderer.buildDiff(screen);
    assert(secondDiff.empty());

    // Un solo cambio en (4, 0) -> solo emite ese carácter
    screen.putChar(4, 0, '!');
    std::string thirdDiff = renderer.buildDiff(screen);
    assert(!thirdDiff.empty());
    assert(thirdDiff.find("\033[1;5H") != std::string::npos);
    assert(thirdDiff.find('!') != std::string::npos);
    assert(thirdDiff.find("Hola") == std::string::npos);

    // invalidate() fuerza redibujado completo
    renderer.invalidate();
    std::string fullAgain = renderer.buildDiff(screen);
    assert(fullAgain.find("Hola!") != std::string::npos);
}

void testInputParsing() {
    assert(Input::parseCSISequence("A").key == Key::ArrowUp);
    assert(Input::parseCSISequence("B").key == Key::ArrowDown);
    assert(Input::parseCSISequence("C").key == Key::ArrowRight);
    assert(Input::parseCSISequence("D").key == Key::ArrowLeft);
    assert(Input::parseCSISequence("H").key == Key::Home);
    assert(Input::parseCSISequence("F").key == Key::End);
    assert(Input::parseCSISequence("5~").key == Key::PageUp);
    assert(Input::parseCSISequence("6~").key == Key::PageDown);
    assert(Input::parseCSISequence("3~").key == Key::Delete);
    assert(Input::parseCSISequence("Z").key == Key::BackTab);

    KeyEvent ctrlUp = Input::parseCSISequence("1;5A");
    assert(ctrlUp.key == Key::ArrowUp && ctrlUp.ctrl && !ctrlUp.alt);

    assert(Input::parseSS3Sequence('A').key == Key::ArrowUp);
    assert(Input::parseSS3Sequence('F').key == Key::End);
}

void testLayouts() {
    Label a("Uno");
    Label b("Dos");
    Label c("Tres");
    Label d("Cuatro");

    VerticalLayout vlayout(1, Insets::all(1));
    vlayout.arrange({0, 0, 20, 10}, {&a, &b});
    assert(a.bounds() == (Rect{1, 1, 18, 1}));
    assert(b.bounds() == (Rect{1, 3, 18, 1}));

    HorizontalLayout hlayout(2);
    hlayout.arrange({0, 0, 20, 4}, {&a, &b});
    assert(a.x() == 0 && b.x() > a.x());

    GridLayout glayout(2, 1, 1);
    glayout.arrange({0, 0, 21, 5}, {&a, &b, &c, &d});
    assert(a.bounds() == (Rect{0, 0, 10, 2}));
    assert(b.bounds() == (Rect{11, 0, 10, 2}));
    assert(c.bounds() == (Rect{0, 3, 10, 2}));
    assert(d.bounds() == (Rect{11, 3, 10, 2}));
}

void testWidgetsAndApplication() {
    Application app;
    Window window("Demo");
    Label label("¡Hola!");

    bool clicked = false;
    Button btn("Aceptar");
    btn.onClick([&]() {
        clicked = true;
        app.quit();
    });

    TextInput input("Escribe aquí");
    Checkbox check("Activar", false);

    RadioGroup group;
    RadioButton r1("Opción 1", &group, true);
    RadioButton r2("Opción 2", &group, false);

    List list({"Alpha", "Beta", "Gamma"});
    Dropdown dropdown({"Rojo", "Verde", "Azul"});
    ProgressBar bar(0.5f);

    bool menuTriggered = false;
    Menu menu(MenuOrientation::Horizontal);
    menu.addItem("Archivo", [&]() { menuTriggered = true; });
    menu.addItem("Ayuda", []() {});

    window.add(label);
    window.add(btn);
    window.add(input);
    window.add(check);
    window.add(r1);
    window.add(r2);
    window.add(list);
    window.add(dropdown);
    window.add(bar);
    window.add(menu);

    app.setRoot(window);

    // Renderizado completo en un Screen virtual
    Screen screen(60, 25);
    app.renderTo(screen);
    assert(screen.getCell(0, 0).glyph == "╭");

    // El primer widget enfocable es btn
    assert(app.focusedWidget() == &btn);
    app.handleEvent(Event::fromKey(Input::makeKey(Key::Enter)));
    assert(clicked);

    // Tab mueve el foco a TextInput y probamos escritura UTF-8 y Backspace
    app.handleEvent(Event::fromKey(Input::makeKey(Key::Tab)));
    assert(app.focusedWidget() == &input);
    app.handleEvent(Event::fromKey(Input::makeChar('H')));
    app.handleEvent(Event::fromKey(Input::makeUtf8Char("日")));
    app.handleEvent(Event::fromKey(Input::makeChar('!')));
    assert(input.text() == "H日!");
    app.handleEvent(Event::fromKey(Input::makeKey(Key::Backspace)));
    assert(input.text() == "H日");

    // Tab -> Checkbox
    app.handleEvent(Event::fromKey(Input::makeKey(Key::Tab)));
    assert(app.focusedWidget() == &check);
    assert(!check.isChecked());
    app.handleEvent(Event::fromKey(Input::makeChar(' ')));
    assert(check.isChecked());

    // RadioGroup exclusividad
    assert(r1.isSelected() && !r2.isSelected());
    app.setFocus(&r2);
    app.handleEvent(Event::fromKey(Input::makeKey(Key::Enter)));
    assert(!r1.isSelected() && r2.isSelected());

    // List navegación
    app.setFocus(&list);
    assert(list.selectedIndex() == 0);
    app.handleEvent(Event::fromKey(Input::makeKey(Key::ArrowDown)));
    assert(list.selectedIndex() == 1);
    assert(list.selectedItem() == "Beta");

    // Dropdown abrir, mover y seleccionar
    app.setFocus(&dropdown);
    assert(!dropdown.isExpanded());
    app.handleEvent(Event::fromKey(Input::makeKey(Key::Enter)));
    assert(dropdown.isExpanded());
    app.handleEvent(Event::fromKey(Input::makeKey(Key::ArrowDown)));
    app.handleEvent(Event::fromKey(Input::makeKey(Key::Enter)));
    assert(!dropdown.isExpanded());
    assert(dropdown.selectedOption() == "Verde");

    // Menu activar acción
    app.setFocus(&menu);
    app.handleEvent(Event::fromKey(Input::makeKey(Key::Enter)));
    assert(menuTriggered);
}

} // namespace

int main() {
    testGeometry();
    testStringUtilsUtf8();
    testColorAndStyle();
    testScreenAndWideChars();
    testRendererDiffing();
    testInputParsing();
    testLayouts();
    testWidgetsAndApplication();

    std::cout << "Todos los tests de CbitUI han pasado correctamente.\n";
    return 0;
}
