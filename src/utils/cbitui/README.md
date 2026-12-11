# `cbitui` — Librería de interfaces gráficas en terminal (TUI)

`cbitui` es la librería de interfaces de usuario en terminal (TUI) de **Cbita**, escrita en **C++17** sin dependencias externas. Proporciona un sistema completo de ventanas, contenedores, layouts automáticos, widgets interactivos, gestión de foco, renderizado diferencial ANSI con doble buffer y soporte completo para UTF-8 (incluyendo caracteres de doble anchura como CJK y emojis).

---

## Índice

1. [Arquitectura e integración](#1-arquitectura-e-integración)
2. [Guía paso a paso desde cero](#2-guía-paso-a-paso-desde-cero)
3. [Módulo `core` (Núcleo y ciclo de vida)](#3-módulo-core-núcleo-y-ciclo-de-vida)
4. [Módulo `graphics` (Colores, estilos, bordes y dibujo)](#4-módulo-graphics-colores-estilos-bordes-y-dibujo)
5. [Módulo `utils` (Geometría y texto UTF-8)](#5-módulo-utils-geometría-y-texto-utf-8)
6. [Módulo `layout` (Distribución automática)](#6-módulo-layout-distribución-automática)
7. [Módulo `widgets` (Componentes de interfaz)](#7-módulo-widgets-componentes-de-interfaz)
8. [Creación de widgets personalizados](#8-creación-de-widgets-personalizados)
9. [Ejemplos completos de aplicaciones](#9-ejemplos-completos-de-aplicaciones)
10. [Buenas prácticas y consideraciones técnicas](#10-buenas-prácticas-y-consideraciones-técnicas)

---

## 1. Arquitectura e integración

### Estructura de archivos

La librería se divide en cabeceras públicas (`include/cbitui/`) e implementaciones (`src/utils/cbitui/`):

```text
include/cbitui/                     src/utils/cbitui/
├── cbitui.hpp                      (cabecera maestra que incluye todo)
├── core/                           ├── core/
│   ├── application.hpp             │   ├── application.cpp
│   ├── cell.hpp                    │   ├── input.cpp
│   ├── event.hpp                   │   ├── screen.cpp
│   ├── input.hpp                   │   ├── terminal.cpp
│   ├── key.hpp                     │   └── terminal_session.cpp
│   ├── screen.hpp                  ├── graphics/
│   ├── terminal.hpp                │   ├── border.cpp
│   └── terminal_session.hpp        │   ├── color.cpp
├── graphics/                       │   ├── drawing.cpp
│   ├── border.hpp                  │   └── renderer.cpp
│   ├── color.hpp                   ├── layout/
│   ├── drawing.hpp                 │   ├── grid_layout.cpp
│   ├── renderer.hpp                │   ├── horizontal_layout.cpp
│   └── style.hpp                   │   └── vertical_layout.cpp
├── layout/                         ├── utils/
│   ├── grid_layout.hpp             │   ├── geometry.cpp
│   ├── horizontal_layout.hpp       │   └── string_utils.cpp
│   ├── layout.hpp                  └── widgets/
│   └── vertical_layout.hpp             ├── button.cpp
├── utils/                              ├── checkbox.cpp
│   ├── geometry.hpp                    ├── dropdown.cpp
│   └── string_utils.hpp                ├── label.cpp
└── widgets/                            ├── list.cpp
    ├── button.hpp                      ├── menu.cpp
    ├── checkbox.hpp                    ├── panel.cpp
    ├── dropdown.hpp                    ├── progress_bar.cpp
    ├── label.hpp                       ├── radio_button.cpp
    ├── list.hpp                        ├── text_input.cpp
    ├── menu.hpp                        ├── widget.cpp
    ├── panel.hpp                       └── window.cpp
    ├── progress_bar.hpp
    ├── radio_button.hpp
    ├── text_input.hpp
    ├── widget.hpp
    └── window.hpp
```

### Capas de la arquitectura

```text
┌──────────────────────────────────────────────────────────┐
│                      Application                         │
│  Bucle principal, foco (Tab/Shift+Tab), SIGWINCH, Ctrl+C │
├──────────────────────────────────────────────────────────┤
│                   Widgets + Layouts                      │
│  Window, Panel, Button, List, TextInput, VerticalLayout… │
├──────────────────────────────────────────────────────────┤
│                  Graphics + Utils                        │
│  Drawing, Color, Style, Border, Geometry, string_utils   │
├──────────────────────────────────────────────────────────┤
│               Screen + Renderer (Diff)                   │
│  Buffer 2D de celdas UTF-8 + emisión ANSI mínima         │
├──────────────────────────────────────────────────────────┤
│          Terminal + TerminalSession + Input              │
│  Modo raw RAII, pantalla alternativa, lectura CSI/UTF-8  │
└──────────────────────────────────────────────────────────┘
```

### Inclusión y compilación

Todo el código reside en el espacio de nombres `cbitui`. Para utilizar la librería completa basta con incluir la cabecera maestra:

```cpp
#include <cbitui/cbitui.hpp>
```

También es posible incluir únicamente las cabeceras necesarias (por ejemplo, `#include <cbitui/widgets/button.hpp>`).

Dentro del sistema de compilación de Cbita (`Makefile`), todos los archivos de `src/utils/cbitui/` se compilan automáticamente en la librería estática `build/libcbita_utils.a`, que se enlaza con cualquier aplicación situada en `src/apps/<nombre>/` o ejemplo en `examples/`:

```bash
# Compilar solo las utilidades (incluida cbitui)
make utils

# Compilar las aplicaciones de src/apps/
make apps

# Compilar los ejemplos de examples/
make examples
```

Si se compila un archivo independiente de forma manual:

```bash
g++ -std=c++17 -I./include mi_app.cpp build/libcbita_utils.a -o mi_app
```

---

## 2. Guía paso a paso desde cero

Esta sección introduce progresivamente los conceptos esenciales para construir cualquier interfaz gráfica en terminal.

### Paso 1: Primera aplicación ("Hola Mundo")

Toda aplicación típica de `cbitui` sigue cinco pasos:
1. Crear una instancia de `cbitui::Application`.
2. Crear un contenedor raíz (normalmente `cbitui::Window` o `cbitui::Panel`).
3. Instanciar los widgets hijos y conectar sus callbacks.
4. Añadir los widgets al contenedor (`add`) y asignar la raíz a la aplicación (`setRoot`).
5. Iniciar el bucle principal con `app.run()`.

```cpp
#include <cbitui/cbitui.hpp>

int main() {
    cbitui::Application app;

    cbitui::Window window(" Mi primera aplicación ");
    cbitui::Label greeting("¡Bienvenido a CbitUI!");

    cbitui::Button exitBtn("Salir");
    exitBtn.onClick([&]() {
        app.quit();
    });

    window.add(greeting);
    window.add(exitBtn);

    app.setRoot(window);
    return app.run();
}
```

> Al ejecutarse, `Application` entra automáticamente en la pantalla alternativa, oculta el cursor, otorga el foco al primer widget enfocable (`exitBtn`) y restaura la terminal al salir (ya sea mediante `app.quit()` o pulsando `Ctrl+C`).

### Paso 2: Aplicar colores, estilos y bordes

Los estilos se construyen de forma inmutable y encadenada mediante `Style` y `Color`:

```cpp
#include <cbitui/cbitui.hpp>

int main() {
    cbitui::Application app;

    cbitui::Window window(" Panel de estado ", cbitui::BorderStyle::Double);
    window.setBorderStyle(cbitui::Style{}.withForeground(cbitui::Color::Cyan()));
    window.setTitleStyle(cbitui::Style{}.withForeground(cbitui::Color::BrightYellow()).withBold());

    auto headerStyle = cbitui::Style{}
        .withForeground(cbitui::Color::rgb(120, 220, 255))
        .withBold()
        .withUnderline();

    cbitui::Label title("Sistema operativo correctamente", headerStyle, cbitui::Alignment::Center);

    cbitui::Button closeBtn("Cerrar");
    closeBtn.setNormalStyle(cbitui::Style{}.withForeground(cbitui::Color::BrightWhite()));
    closeBtn.setFocusedStyle(
        cbitui::Style{}.withForeground(cbitui::Color::Black())
                       .withBackground(cbitui::Color::Green())
                       .withBold());
    closeBtn.onClick([&]() { app.quit(); });

    window.add(title);
    window.add(closeBtn);

    app.setRoot(window);
    return app.run();
}
```

### Paso 3: Componer interfaces con paneles y layouts anidados

Una interfaz compleja se construye anidando `Panel` con distintos gestores de distribución (`VerticalLayout`, `HorizontalLayout`, `GridLayout`).

```cpp
#include <cbitui/cbitui.hpp>
#include <memory>

int main() {
    cbitui::Application app;

    cbitui::Window root(" Diseño con paneles ", cbitui::BorderStyle::Rounded);
    root.setLayout(std::make_unique<cbitui::VerticalLayout>(1, cbitui::Insets::all(1)));

    // Fila superior con dos columnas (HorizontalLayout)
    cbitui::Panel columns;
    columns.setLayout(std::make_unique<cbitui::HorizontalLayout>(2));

    cbitui::Panel leftPanel(cbitui::BorderStyle::Single, " Izquierda ");
    leftPanel.setLayout(std::make_unique<cbitui::VerticalLayout>(0, cbitui::Insets::all(1)));
    cbitui::Label leftText("Contenido de la columna izquierda.");
    leftText.setWrap(true);
    leftPanel.add(leftText);

    cbitui::Panel rightPanel(cbitui::BorderStyle::Single, " Derecha ");
    rightPanel.setLayout(std::make_unique<cbitui::VerticalLayout>(0, cbitui::Insets::all(1)));
    cbitui::Label rightText("Contenido de la columna derecha.");
    rightText.setWrap(true);
    rightPanel.add(rightText);

    columns.add(leftPanel);
    columns.add(rightPanel);

    // Barra inferior de botones
    cbitui::Button btnExit("Salir");
    btnExit.onClick([&]() { app.quit(); });

    root.add(columns);
    root.add(btnExit);

    app.setRoot(root);
    return app.run();
}
```

### Paso 4: Eventos globales y atajos de teclado

Además de los callbacks individuales de cada widget (`onClick`, `onChange`, `onSelect`, etc.), se puede registrar un manejador global con `app.onEvent(...)`. Este se ejecuta **antes** que la navegación por `Tab` y que los widgets. Si devuelve `true`, el evento queda consumido y se programa un redibujado.

```cpp
#include <cbitui/cbitui.hpp>

int main() {
    cbitui::Application app;
    cbitui::Window window(" Atajos globales ");

    int counter = 0;
    cbitui::Label info("Pulsa '+' o '-' para cambiar el contador, o 'Esc' para salir.");
    cbitui::Label value("Contador: 0", cbitui::Style{}.withForeground(cbitui::Color::BrightGreen()).withBold());

    app.onEvent([&](const cbitui::Event& ev) {
        if (ev.type != cbitui::EventType::Key) {
            return false;
        }
        if (ev.key.key == cbitui::Key::Escape) {
            app.quit();
            return true;
        }
        if (ev.key.key == cbitui::Key::Character && !ev.key.ctrl && !ev.key.alt) {
            if (ev.key.character == '+') {
                ++counter;
                value.setText("Contador: " + std::to_string(counter));
                return true;
            }
            if (ev.key.character == '-') {
                --counter;
                value.setText("Contador: " + std::to_string(counter));
                return true;
            }
        }
        return false;
    });

    window.add(info);
    window.add(value);
    app.setRoot(window);
    return app.run();
}
```

### Paso 5: Regla fundamental de ciclo de vida de los widgets

`Application::setRoot` y `Panel::add` almacenan **punteros no propietarios** (`Widget*`). Por lo tanto:
- Todos los widgets añadidos a un árbol deben permanecer vivos mientras `app.run()` esté en ejecución.
- Para widgets estáticos, declararlos como variables locales en la misma función que llama a `app.run()` es suficiente.
- Para widgets creados dinámicamente en bucles, deben almacenarse en un contenedor propietario (como `std::vector<std::unique_ptr<cbitui::Checkbox>>`) antes de pasar su puntero `.get()` al `Panel`.

---

## 3. Módulo `core` (Núcleo y ciclo de vida)

### 3.1. `Application` (`cbitui/core/application.hpp`)

Controla el ciclo de vida completo de una aplicación TUI: inicialización de la terminal, gestión del árbol de foco, lectura de eventos, respuesta al redimensionamiento (`SIGWINCH`) y renderizado diferencial.

#### Métodos principales

| Método | Descripción |
| --- | --- |
| `bool init(bool useAlternateScreen = true)` | Inicializa `TerminalSession`, registra `SIGWINCH`, dimensiona el `Screen` e invalida el `Renderer`. Si falla (por ejemplo, si no es una terminal interactiva), devuelve `false` y guarda el motivo en `lastError()`. |
| `void setRoot(Widget* root)` / `void setRoot(Widget& root)` | Establece el widget raíz de la interfaz, limpia el foco anterior, recalcula los widgets enfocables y solicita redibujado. |
| `Widget* root() const` | Devuelve el puntero al widget raíz actual. |
| `void onEvent(std::function<bool(const Event&)> handler)` | Registra un manejador global de eventos. Se ejecuta antes que la navegación de foco y que los widgets. Devolver `true` consume el evento. |
| `int run()` | Ejecuta el bucle principal de eventos y renderizado. Si no se llamó a `init()`, lo invoca automáticamente. Devuelve `0` al finalizar normalmente o `1` si falló la inicialización. Restaura la terminal al salir. |
| `void quit()` | Solicita la finalización limpia del bucle principal. |
| `void requestRedraw()` | Marca la interfaz como pendiente de redibujado en la siguiente iteración. |
| `bool isRunning() const` | Indica si el bucle principal está activo. |
| `const std::string& lastError() const` | Devuelve el último mensaje de error de inicialización. |
| `void refreshFocusables()` | Recorre el árbol raíz (`collectFocusable`) para actualizar la lista de widgets enfocables. Si el foco actual deja de existir, enfoca el primero disponible. |
| `void focusNext()` | Mueve el foco al siguiente widget enfocable (de forma circular). |
| `void focusPrevious()` | Mueve el foco al widget enfocable anterior (de forma circular). |
| `void setFocus(Widget* widget)` | Asigna explícitamente el foco a un widget concreto (desenfocando el anterior) y solicita redibujado. |
| `Widget* focusedWidget() const` | Devuelve el widget que posee actualmente el foco (o `nullptr`). |
| `bool handleEvent(const Event& event)` | Despacha un evento manualmente a través del flujo de la aplicación. Útil para pruebas automatizadas o bucles personalizados. |
| `void renderTo(Screen& targetScreen)` | Limpia `targetScreen`, ajusta los límites del widget raíz al tamaño de pantalla y dibuja todo el árbol. |

#### Orden de despacho de eventos en `Application::handleEvent`

1. **`EventType::Resize`**: redimensiona `Screen`, invalida `Renderer`, solicita redibujado y notifica a `globalEventHandler_` (si existe).
2. **`EventType::Key`**:
   - **`Ctrl+C`**: llama automáticamente a `quit()` y consume el evento.
   - **`globalEventHandler_`**: si devuelve `true`, solicita redibujado y detiene la propagación.
   - **`Tab` / `BackTab` (`Shift+Tab`)**: llama a `focusNext()` o `focusPrevious()`.
   - **Widget enfocado (`focused_`)**: si está visible y habilitado, recibe `handleEvent(event)`.
   - **Respaldo (`root_`)**: si el widget enfocado no lo consumió, se entrega al widget raíz.

#### Ejemplo: Comprobación de errores e inicialización sin pantalla alternativa

```cpp
#include <cbitui/cbitui.hpp>
#include <iostream>

int main() {
    cbitui::Application app;

    // Inicialización explícita comprobando si hay terminal interactiva
    if (!app.init(/*useAlternateScreen=*/true)) {
        std::cerr << "Error al iniciar la interfaz: " << app.lastError() << '\n';
        return 1;
    }

    cbitui::Window window(" Aplicación verificada ");
    cbitui::Button btnOk("Aceptar");
    btnOk.onClick([&]() { app.quit(); });
    window.add(btnOk);

    app.setRoot(window);
    return app.run();
}
```

---

### 3.2. `Key` y `KeyEvent` (`cbitui/core/key.hpp`)

Representan las teclas reconocidas por el sistema de entrada.

#### Enumeración `Key`

| Valor | Tecla |
| --- | --- |
| `Key::Character` | Carácter imprimible ASCII o UTF-8 (o combinación con `Ctrl`/`Alt`) |
| `Key::Enter` | Intro / Retorno de carro |
| `Key::Tab` | Tabulador |
| `Key::BackTab` | `Shift+Tab` |
| `Key::Escape` | Escape |
| `Key::Backspace` | Retroceso |
| `Key::Delete` | Suprimir |
| `Key::ArrowUp`, `ArrowDown`, `ArrowLeft`, `ArrowRight` | Flechas de dirección |
| `Key::Home`, `Key::End` | Inicio / Fin |
| `Key::PageUp`, `Key::PageDown` | Re Pág / Av Pág |
| `Key::Unknown` | Secuencia no reconocida |

#### Estructura `KeyEvent`

| Campo | Tipo | Descripción |
| --- | --- | --- |
| `key` | `Key` | Tipo de tecla pulsada (por defecto `Key::Unknown`). |
| `character` | `char` | Byte ASCII si `key == Key::Character` y es de un solo byte; `'\0'` si es multibyte UTF-8 o tecla especial. |
| `text` | `std::string` | Representación UTF-8 completa del carácter (ASCII o multibyte). |
| `ctrl` | `bool` | `true` si se pulsó con modificador `Ctrl`. |
| `alt` | `bool` | `true` si se pulsó con modificador `Alt`. |

Soporta comparación mediante `operator==` y `operator!=`.

---

### 3.3. `Event`, `EventType` y `ResizeEvent` (`cbitui/core/event.hpp`)

Encapsulan cualquier evento procesado por `Application` y los widgets.

- **`EventType`**: `None`, `Key`, `Resize`.
- **`ResizeEvent`**: estructura con `int width` y `int height`.
- **`Event`**:
  - Campos: `EventType type`, `KeyEvent key`, `ResizeEvent resize`.
  - Constructores estáticos:
    - `Event::fromKey(const KeyEvent& keyEvent)`
    - `Event::fromResize(int width, int height)`

#### Ejemplo: Detectar combinaciones `Ctrl+S`, `Alt+X` y redimensionado

```cpp
app.onEvent([&](const cbitui::Event& ev) {
    if (ev.type == cbitui::EventType::Resize) {
        statusLabel.setText("Tamaño: " + std::to_string(ev.resize.width) +
                            "x" + std::to_string(ev.resize.height));
        return false;
    }

    if (ev.type == cbitui::EventType::Key) {
        const auto& k = ev.key;
        if (k.key == cbitui::Key::Character && k.ctrl && k.character == 's') {
            statusLabel.setText("Guardado con Ctrl+S");
            return true;
        }
        if (k.key == cbitui::Key::Character && k.alt && k.character == 'x') {
            app.quit();
            return true;
        }
    }
    return false;
});
```

---

### 3.4. `Input` (`cbitui/core/input.hpp`)

Lee y decodifica bytes desde la entrada estándar en eventos `KeyEvent` (incluyendo secuencias ANSI CSI, SS3 y caracteres UTF-8 multibyte).

| Método | Descripción |
| --- | --- |
| `KeyEvent readKey()` | Espera de forma bloqueante hasta recibir una pulsación y devuelve su `KeyEvent`. |
| `bool pollKey(KeyEvent& outEvent, int timeoutMs)` | Espera hasta `timeoutMs` milisegundos (`-1` = espera indefinida). Devuelve `true` si se leyó una tecla. |
| `static KeyEvent makeKey(Key key, bool ctrl = false, bool alt = false)` | Crea un `KeyEvent` de tecla especial (útil para inyectar eventos en tests). |
| `static KeyEvent makeChar(char ch, bool ctrl = false, bool alt = false)` | Crea un `KeyEvent` para un carácter ASCII. |
| `static KeyEvent makeUtf8Char(std::string utf8, bool alt = false)` | Crea un `KeyEvent` para una secuencia UTF-8 (ej. `"ñ"`, `"€"`, `"日"`). |
| `static KeyEvent parseCSISequence(const std::string& sequence)` | Decodifica una secuencia CSI (sin el prefijo `ESC [`). |
| `static KeyEvent parseSS3Sequence(char code)` | Decodifica una secuencia SS3 (sin el prefijo `ESC O`). |

---

### 3.5. `Cell` y `Screen` (`cbitui/core/cell.hpp`, `cbitui/core/screen.hpp`)

`Screen` es el buffer bidimensional de celdas en memoria sobre el que dibujan todos los widgets, desacoplando el dibujado de la terminal física.

#### `Cell`

| Miembro | Descripción |
| --- | --- |
| `std::string glyph` | Glifo UTF-8 contenido en la celda (por defecto `" "`). |
| `Style style` | Estilo visual de la celda. |
| `int width` | Anchura en columnas: `1` (normal), `2` (carácter ancho CJK/emoji) o `0` (celda de continuación a la derecha de un carácter de anchura 2). |
| `static Cell continuation(const Style& style = {})` | Crea una celda de continuación (`glyph = ""`, `width = 0`). |
| `bool isContinuation() const` | Devuelve `true` si `width == 0`. |

#### `Screen`

| Método | Descripción |
| --- | --- |
| `Screen(int width, int height)` | Construye un buffer con las dimensiones indicadas. |
| `void resize(int width, int height)` | Redimensiona el buffer y reinicia todas las celdas. |
| `void clear(const Style& style = {})` | Rellena todo el buffer con espacios usando `style`. |
| `int width() const` / `int height() const` | Dimensiones del buffer. |
| `Size size() const` / `Rect bounds() const` | Tamaño `{width, height}` y rectángulo `{0, 0, width, height}`. |
| `bool inBounds(int x, int y) const` | Comprueba si `(x, y)` está dentro de los límites del buffer (coordenadas 0-based). |
| `void setCell(int x, int y, const Cell& cell)` | Asigna una celda manteniendo coherencia cuando se sobrescriben caracteres de doble anchura. |
| `const Cell& getCell(int x, int y) const` | Devuelve la celda en `(x, y)` (o una celda vacía si está fuera de límites). |
| `void putChar(int x, int y, char ch, const Style& style = {})` | Escribe un carácter ASCII en `(x, y)`. |
| `int putText(int x, int y, std::string_view utf8Text, const Style& style = {}, int maxWidth = -1)` | Escribe texto UTF-8 respetando glifos de doble anchura. `maxWidth = -1` escribe hasta el borde derecho. Devuelve el número de columnas escritas. |

#### Ejemplo: Dibujo directo sobre `Screen`

```cpp
cbitui::Screen screen(40, 5);
screen.clear();
auto style = cbitui::Style{}.withForeground(cbitui::Color::BrightCyan()).withBold();
screen.putText(2, 1, "Hola 日本語 🚀", style);
screen.putChar(2, 3, '>', cbitui::Style{}.withForeground(cbitui::Color::Yellow()));
```

---

### 3.6. `Terminal` y `TerminalSession` (`cbitui/core/terminal.hpp`, `cbitui/core/terminal_session.hpp`)

Proporcionan control de bajo nivel sobre la terminal del sistema operativo. Si se utiliza `Application`, estos componentes se gestionan automáticamente; solo es necesario usarlos directamente si se desea implementar un bucle propio (por ejemplo, un videojuego a FPS fijos).

#### `Terminal` (todos los métodos son `static`)

| Método | Descripción |
| --- | --- |
| `clear()` | Limpia la terminal y sitúa el cursor en `(1, 1)`. |
| `setCursorPosition(int row, int column)` | Sitúa el cursor físico (coordenadas **1-based**). |
| `hideCursor()` / `showCursor()` | Oculta o muestra el cursor de la terminal. |
| `enterAlternateScreen()` / `exitAlternateScreen()` | Entra o sale del buffer de pantalla alternativa. |
| `resetStyle()` | Emite el reset ANSI (`\033[0m`). |
| `write(std::string_view text)` | Escribe texto o secuencias ANSI y vacía el buffer de salida. |
| `flush()` | Vacía el buffer de salida estándar. |
| `Size getSize()` | Devuelve las dimensiones actuales de la terminal en columnas y filas. |
| `bool isInteractive()` | Comprueba si `stdin` y `stdout` corresponden a una TTY interactiva. |

#### `TerminalSession` (RAII)

Configura el modo raw (sin eco ni modo canónico), oculta el cursor y activa opcionalmente la pantalla alternativa al construirse; restaura todo automáticamente al destruirse.

| Método | Descripción |
| --- | --- |
| `explicit TerminalSession(bool useAlternateScreen = true)` | Inicia la sesión de terminal. No es copiable, pero sí movible. |
| `bool isActive() const` | Indica si la sesión se activó correctamente. |
| `const std::string& getError() const` | Mensaje de error si `isActive()` es `false`. |

#### Ejemplo: Bucle personalizado en tiempo real (sin `Application`)

```cpp
#include <cbitui/cbitui.hpp>
#include <iostream>

int main() {
    cbitui::TerminalSession session(true);
    if (!session.isActive()) {
        std::cerr << session.getError() << '\n';
        return 1;
    }

    cbitui::Size sz = cbitui::Terminal::getSize();
    cbitui::Screen screen(sz.width, sz.height);
    cbitui::Renderer renderer;
    cbitui::Input input;

    int x = 2;
    bool running = true;
    while (running) {
        screen.clear();
        cbitui::Drawing::drawBox(screen, screen.bounds(), cbitui::BorderStyle::Rounded,
                                 cbitui::Style{}.withForeground(cbitui::Color::Cyan()),
                                 " Bucle manual (q para salir) ");
        screen.putText(x, sz.height / 2, "@", cbitui::Style{}.withForeground(cbitui::Color::BrightYellow()).withBold());
        renderer.render(screen);

        cbitui::KeyEvent ev;
        if (input.pollKey(ev, 50)) {
            if (ev.key == cbitui::Key::Character && ev.character == 'q') running = false;
            if (ev.key == cbitui::Key::ArrowRight && x < sz.width - 2) ++x;
            if (ev.key == cbitui::Key::ArrowLeft && x > 1) --x;
        }
    }
    return 0; // TerminalSession restaura la terminal automáticamente
}
```

---

## 4. Módulo `graphics` (Colores, estilos, bordes y dibujo)

### 4.1. `Color` (`cbitui/graphics/color.hpp`)

Soporta cuatro modos (`Color::Kind`): `Default`, `Basic` (16 colores ANSI), `Indexed` (paleta de 256 colores) y `Rgb` (color verdadero de 24 bits).

| Constructores estáticos | Descripción |
| --- | --- |
| `Color::Default()` | Color por defecto de la terminal. |
| `Color::Black()`, `Red()`, `Green()`, `Yellow()`, `Blue()`, `Magenta()`, `Cyan()`, `White()` | Colores ANSI estándar (0..7). |
| `Color::BrightBlack()`, `BrightRed()`, `BrightGreen()`, `BrightYellow()`, `BrightBlue()`, `BrightMagenta()`, `BrightCyan()`, `BrightWhite()` | Colores ANSI brillantes (8..15). |
| `Color::indexed(uint8_t index)` | Color de la paleta de 256 colores (`0..255`). |
| `Color::rgb(uint8_t r, uint8_t g, uint8_t b)` | Color verdadero de 24 bits (`0..255` por canal). |

Métodos de inspección y conversión: `kind()`, `isDefault()`, `index()`, `red()`, `green()`, `blue()`, `toAnsiForeground()`, `toAnsiBackground()`, `operator==`, `operator!=`.

### 4.2. `Style` (`cbitui/graphics/style.hpp`)

Combina color de texto, color de fondo y atributos tipográficos.

| Campo | Tipo | Valor por defecto |
| --- | --- | --- |
| `foreground` | `Color` | `Color::Default()` |
| `background` | `Color` | `Color::Default()` |
| `bold` | `bool` | `false` |
| `dim` | `bool` | `false` |
| `italic` | `bool` | `false` |
| `underline` | `bool` | `false` |
| `reverse` | `bool` | `false` |

Métodos fluidos (devuelven una copia modificada):
- `withForeground(Color color)`
- `withBackground(Color color)`
- `withBold(bool value = true)`
- `withDim(bool value = true)`
- `withItalic(bool value = true)`
- `withUnderline(bool value = true)`
- `withReverse(bool value = true)`
- `toAnsiSequence()` — genera la secuencia SGR completa partiendo de `\033[0`.

#### Ejemplo de estilos combinados

```cpp
const auto estiloAlerta = cbitui::Style{}
    .withForeground(cbitui::Color::BrightWhite())
    .withBackground(cbitui::Color::rgb(180, 30, 45))
    .withBold();

const auto estiloNota = cbitui::Style{}
    .withForeground(cbitui::Color::indexed(245))
    .withItalic();
```

---

### 4.3. `BorderStyle` y `BorderChars` (`cbitui/graphics/border.hpp`)

Define los estilos de marco disponibles para `Drawing::drawBox`, `Panel` y `Window`.

| `BorderStyle` | Caracteres (`getBorderChars`) | Aspecto |
| --- | --- | --- |
| `BorderStyle::None` | Espacios | Sin borde |
| `BorderStyle::Single` | `┌ ┐ └ ┘ ─ │` | Línea simple Unicode |
| `BorderStyle::Double` | `╔ ╗ ╚ ╝ ═ ║` | Línea doble Unicode |
| `BorderStyle::Rounded` | `╭ ╮ ╰ ╯ ─ │` | Esquinas redondeadas Unicode |
| `BorderStyle::Ascii` | `+ + + + - \|` | Compatible con terminales ASCII |

La función `BorderChars getBorderChars(BorderStyle style)` devuelve la estructura con los campos `topLeft`, `topRight`, `bottomLeft`, `bottomRight`, `horizontal` y `vertical`.

---

### 4.4. `Drawing` y `Alignment` (`cbitui/graphics/drawing.hpp`)

Primitivas estáticas de dibujo de alto nivel sobre un `Screen`.

- **`Alignment`**: `Alignment::Left`, `Alignment::Center`, `Alignment::Right`.

| Método de `Drawing` | Descripción |
| --- | --- |
| `drawHorizontalLine(Screen& screen, int x, int y, int length, std::string_view glyph = "─", const Style& style = {})` | Traza una línea horizontal desde `(x, y)` de longitud `length`. |
| `drawVerticalLine(Screen& screen, int x, int y, int length, std::string_view glyph = "│", const Style& style = {})` | Traza una línea vertical desde `(x, y)` de longitud `length`. |
| `fillRect(Screen& screen, const Rect& rect, std::string_view glyph = " ", const Style& style = {})` | Rellena el área rectangular `rect` con el glifo y estilo indicados. |
| `drawBox(Screen& screen, const Rect& rect, BorderStyle borderStyle = BorderStyle::Single, const Style& style = {}, std::string_view title = "", const Style& titleStyle = {})` | Dibuja un marco alrededor de `rect` con título opcional en el borde superior. |
| `drawText(Screen& screen, const Rect& rect, std::string_view text, const Style& style = {}, Alignment alignment = Alignment::Left)` | Dibuja una línea de texto dentro de `rect` recortada al ancho disponible y alineada horizontalmente. |

#### Ejemplo: Dibujo de una tarjeta informativa con `Drawing`

```cpp
void drawCard(cbitui::Screen& screen, const cbitui::Rect& area) {
    auto bg = cbitui::Style{}.withBackground(cbitui::Color::rgb(25, 28, 36));
    auto border = bg.withForeground(cbitui::Color::Cyan());
    auto title = bg.withForeground(cbitui::Color::BrightWhite()).withBold();

    cbitui::Drawing::fillRect(screen, area, " ", bg);
    cbitui::Drawing::drawBox(screen, area, cbitui::BorderStyle::Rounded, border, " Resumen ", title);
    cbitui::Drawing::drawHorizontalLine(screen, area.x + 1, area.y + 2, area.width - 2, "─", border);
    cbitui::Drawing::drawText(screen, {area.x + 2, area.y + 1, area.width - 4, 1},
                              "Estado: Activo", bg.withForeground(cbitui::Color::Green()), cbitui::Alignment::Center);
}
```

---

### 4.5. `Renderer` (`cbitui/graphics/renderer.hpp`)

Motor de renderizado diferencial con doble buffer. Compara el `Screen` actual contra el frame anterior y emite únicamente las celdas modificadas para evitar parpadeos y reducir la escritura en terminal.

| Método | Descripción |
| --- | --- |
| `std::string buildDiff(const Screen& current)` | Calcula y devuelve la secuencia ANSI mínima para pasar del estado anterior a `current`, actualizando el buffer interno. |
| `void render(const Screen& current)` | Genera el diff y lo escribe directamente en la terminal (`Terminal::write`). |
| `void invalidate()` | Fuerza un redibujado completo en la siguiente invocación de `render()` o `buildDiff()`. |

---

## 5. Módulo `utils` (Geometría y texto UTF-8)

### 5.1. Geometría (`cbitui/utils/geometry.hpp`)

Tipos de valor basados en coordenadas 0-based en celdas de terminal:

- **`Point`**: `int x = 0`, `int y = 0`.
- **`Size`**: `int width = 0`, `int height = 0`, `bool isEmpty() const`.
- **`Rect`**: `int x = 0`, `int y = 0`, `int width = 0`, `int height = 0`.
  - Límites: `left()`, `top()`, `right()` (`x + width`), `bottom()` (`y + height`).
  - Conversiones: `origin()`, `size()`, `isEmpty()`.
  - Operaciones:
    - `bool contains(int px, int py) const` / `bool contains(const Point& p) const`
    - `Rect intersect(const Rect& other) const` — intersección de dos rectángulos.
    - `Rect inset(int top, int right, int bottom, int left) const` — reduce el rectángulo aplicando márgenes por lado.
    - `Rect inset(int all) const` — reduce uniformemente los cuatro lados.

```cpp
cbitui::Rect ventana{0, 0, 80, 24};
cbitui::Rect interior = ventana.inset(1); // {1, 1, 78, 22}
cbitui::Rect zonaUtil = interior.inset(1, 2, 1, 2); // {3, 2, 74, 20}
```

### 5.2. Utilidades UTF-8 (`cbitui/utils/string_utils.hpp`)

Calculan anchuras reales de visualización en terminal (0 para marcas combinantes/control, 1 para caracteres estándar, 2 para CJK/fullwidth/emojis) evitando desalineaciones en bordes y cajas.

- **`Utf8Glyph`**: `std::string bytes`, `uint32_t codepoint`, `int width`.
- **Funciones en `cbitui::string_utils`**:

| Función | Descripción |
| --- | --- |
| `int codepointWidth(uint32_t codepoint)` | Anchura en columnas (`0`, `1` o `2`) de un punto de código Unicode. |
| `std::vector<Utf8Glyph> decodeUtf8(std::string_view text)` | Divide una cadena UTF-8 en su lista de glifos con anchura individual. |
| `int displayWidth(std::string_view text)` | Anchura total en columnas de una cadena UTF-8. |
| `std::string truncateToWidth(std::string_view text, int maxWidth, std::string_view ellipsis = "")` | Recorta una cadena para que no supere `maxWidth` columnas, añadiendo opcionalmente puntos suspensivos (ej. `"…"` o `"..."`). |
| `std::string padRight(std::string_view text, int targetWidth, char fill = ' ')` | Rellena a la derecha con `fill` hasta alcanzar `targetWidth` columnas visuales. |
| `std::vector<std::string> wrapText(std::string_view text, int maxWidth)` | Divide un texto en líneas respetando saltos `\n` y el límite `maxWidth`. |

```cpp
using namespace cbitui::string_utils;

int w = displayWidth("Configuración 🚀");           // Calcula columnas reales
std::string corto = truncateToWidth("Nombre muy largo de archivo.txt", 16, "...");
std::string columna = padRight("CPU", 10, ' ');
auto lineas = wrapText("Texto largo que se ajustará automáticamente.", 20);
```

---

## 6. Módulo `layout` (Distribución automática)

Los layouts calculan automáticamente la posición y el tamaño (`setBounds`) de todos los widgets visibles dentro de un `Panel` o `Window` cada vez que se dibuja o se redimensiona la terminal.

### 6.1. `Insets` y clase base `Layout` (`cbitui/layout/layout.hpp`)

- **`Insets`**: márgenes internos (`top`, `right`, `bottom`, `left`).
  - `Insets::all(int value)` — mismo margen en los cuatro lados.
  - `Insets::symmetric(int vertical, int horizontal)` — márgenes simétricos vertical y horizontal.
- **`Layout`**:
  - `virtual void arrange(const Rect& bounds, const std::vector<Widget*>& children) const = 0`
  - `void setSpacing(int spacing)` / `int spacing() const` — separación entre widgets consecutivos.
  - `void setPadding(const Insets& padding)` / `const Insets& padding() const` — margen interior del contenedor.

### 6.2. `VerticalLayout` (`cbitui/layout/vertical_layout.hpp`)

Organiza los hijos visibles en columna (de arriba a abajo), asignando a cada uno el ancho completo del área interior.

- Constructor: `VerticalLayout(int spacing = 1, Insets padding = {})`.
- **Regla de reparto de alturas**:
  - Si un hijo devuelve `preferredSize().height > 0`, recibe su altura preferida (tamaño fijo).
  - Si devuelve `preferredSize().height == 0`, se considera **flexible** y se reparte el espacio vertical sobrante de forma equitativa entre todos los hijos flexibles.

### 6.3. `HorizontalLayout` (`cbitui/layout/horizontal_layout.hpp`)

Organiza los hijos visibles en fila (de izquierda a derecha), asignando a cada uno la altura completa del área interior.

- Constructor: `HorizontalLayout(int spacing = 1, Insets padding = {})`.
- **Regla de reparto de anchuras**:
  - Si un hijo devuelve `preferredSize().width > 0`, recibe su ancho preferido.
  - Si devuelve `preferredSize().width == 0`, se considera **flexible** y reparte el espacio horizontal sobrante.
  - Si no hay hijos flexibles y la suma de anchos preferidos excede el espacio disponible, el ancho disponible se reparte equitativamente entre todos los hijos.

### 6.4. `GridLayout` (`cbitui/layout/grid_layout.hpp`)

Organiza los hijos visibles en una cuadrícula uniforme de `columns` columnas y tantas filas como sean necesarias.

- Constructor: `GridLayout(int columns = 2, int horizontalSpacing = 1, int verticalSpacing = 1, Insets padding = {})`.
- Métodos adicionales: `setColumns(int)`, `columns()`, `setHorizontalSpacing(int)`, `setVerticalSpacing(int)`.

#### Ejemplo: Cuadrícula 2x2 de paneles

```cpp
cbitui::Window window(" Monitor de sistema ");
window.setLayout(std::make_unique<cbitui::GridLayout>(2, 1, 1, cbitui::Insets::all(1)));

cbitui::Panel pCpu(cbitui::BorderStyle::Single, " CPU ");
cbitui::Panel pRam(cbitui::BorderStyle::Single, " Memoria ");
cbitui::Panel pDisk(cbitui::BorderStyle::Single, " Disco ");
cbitui::Panel pNet(cbitui::BorderStyle::Single, " Red ");

window.add(pCpu);
window.add(pRam);
window.add(pDisk);
window.add(pNet);
```

### 6.5. Patrón recomendado: paneles con tamaño fijo o flexible (`SizedPanel`)

Por defecto, `Widget::preferredSize()` devuelve `{width_, height_}`. Al primer dibujado un `Panel` tiene `{0, 0}` (flexible), pero tras asignarle dimensiones en `arrange()` su `width_` y `height_` dejan de ser cero. Si se desea que un panel mantenga siempre una altura fija (por ejemplo, una barra de botones de 3 líneas) o que sea siempre flexible al redimensionar la ventana, se recomienda definir una subclase ligera de `Panel`:

```cpp
class SizedPanel : public cbitui::Panel {
public:
    SizedPanel(int prefWidth, int prefHeight,
               cbitui::BorderStyle border = cbitui::BorderStyle::None,
               std::string title = "")
        : cbitui::Panel(border, std::move(title)),
          prefWidth_(prefWidth), prefHeight_(prefHeight) {}

    cbitui::Size preferredSize() const override {
        return {prefWidth_, prefHeight_}; // 0 en un eje significa "flexible"
    }

private:
    int prefWidth_;
    int prefHeight_;
};
```

Con `SizedPanel(0, 3)` se obtiene un panel de ancho flexible y altura fija de 3 filas; con `SizedPanel(0, 0)` se obtiene un panel que siempre se expande para ocupar el espacio restante incluso tras redimensionar la terminal.

---

## 7. Módulo `widgets` (Componentes de interfaz)

### 7.1. `Widget` (clase base) (`cbitui/widgets/widget.hpp`)

Todos los componentes heredan de `Widget` y comparten los siguientes métodos:

| Categoría | Métodos |
| --- | --- |
| Ciclo y eventos | `virtual void draw(Screen& screen) = 0`, `virtual bool handleEvent(const Event& event)`, `virtual Size preferredSize() const`, `virtual void collectFocusable(std::vector<Widget*>& outList)` |
| Geometría | `setPosition(int x, int y)`, `setSize(int w, int h)`, `setBounds(const Rect&)`, `x()`, `y()`, `width()`, `height()`, `bounds()` |
| Estado | `isVisible()` / `setVisible(bool)`, `isEnabled()` / `setEnabled(bool)`, `isFocusable()` / `setFocusable(bool)`, `isFocused()` / `virtual setFocused(bool)` |

---

### 7.2. `Panel` (`cbitui/widgets/panel.hpp`)

Contenedor genérico que agrupa widgets hijos con fondo, borde, título y layout opcionales.

| Método | Descripción |
| --- | --- |
| `explicit Panel(BorderStyle border = BorderStyle::None, std::string title = "")` | Crea un panel con estilo de borde y título opcionales. |
| `void add(Widget* child)` / `void add(Widget& child)` | Añade un widget hijo (puntero no propietario). |
| `void clearChildren()` | Elimina todos los hijos del panel. |
| `const std::vector<Widget*>& children() const` | Lista de hijos actuales. |
| `void setLayout(std::unique_ptr<Layout> layout)` / `Layout* layout() const` | Asigna o consulta el gestor de layout. |
| `void setBorder(BorderStyle)` / `border()` | Configura o consulta el borde. |
| `void setTitle(std::string)` / `title()` | Configura o consulta el título mostrado en el borde superior. |
| `void setBackgroundStyle(const Style&)` | Estilo de relleno del fondo. |
| `void setBorderStyle(const Style&)` | Estilo de las líneas del borde. |
| `void setTitleStyle(const Style&)` | Estilo del texto del título. |
| `Rect contentBounds() const` | Devuelve el rectángulo interior disponible para los hijos (descuenta 1 celda por lado si hay borde). |
| `void performLayout()` | Ejecuta el layout del panel y de forma recursiva en los paneles hijos. |

> Si no se asigna ningún `Layout` al panel, los hijos conservan las coordenadas asignadas manualmente mediante `setBounds()` / `setPosition()` + `setSize()`.

---

### 7.3. `Window` (`cbitui/widgets/window.hpp`)

Especialización de `Panel` pensada como contenedor raíz o ventana principal.

- Constructor: `explicit Window(std::string title = "", BorderStyle border = BorderStyle::Rounded)`.
- Configuración inicial por defecto:
  - Borde: `BorderStyle::Rounded` en color `Color::Cyan()`.
  - Título: `Color::BrightWhite()` en negrita.
  - Layout: `VerticalLayout(1, Insets::symmetric(1, 2))`.

Al heredar de `Panel`, admite todos sus métodos (`add`, `setLayout`, `setBorderStyle`, `setTitleStyle`, `setBackgroundStyle`, etc.).

---

### 7.4. `Label` (`cbitui/widgets/label.hpp`)

Muestra texto estático o dinámico con soporte para saltos de línea `\n`, ajuste automático de líneas (*word wrap*) y alineación horizontal. No es enfocable.

| Método | Descripción |
| --- | --- |
| `explicit Label(std::string text = "", Style style = {}, Alignment alignment = Alignment::Left)` | Crea una etiqueta. |
| `setText(std::string)` / `text()` | Cambia o lee el texto. |
| `setStyle(const Style&)` / `style()` | Cambia o lee el estilo visual. |
| `setAlignment(Alignment)` / `alignment()` | Alineación horizontal (`Left`, `Center`, `Right`). |
| `setWrap(bool)` / `wrap()` | Activa o desactiva el ajuste automático al ancho asignado. |

#### Ejemplo

```cpp
cbitui::Label titulo("INFORME DEL SISTEMA",
                     cbitui::Style{}.withForeground(cbitui::Color::BrightCyan()).withBold(),
                     cbitui::Alignment::Center);

cbitui::Label descripcion("Este texto se dividirá automáticamente en varias líneas "
                          "cuando supere el ancho disponible del contenedor.");
descripcion.setWrap(true);
```

---

### 7.5. `Button` (`cbitui/widgets/button.hpp`)

Botón interactivo enfocable que se representa como `[ Etiqueta ]`.

- **Teclas**: `Enter` o `Espacio` (cuando tiene el foco).

| Método | Descripción |
| --- | --- |
| `explicit Button(std::string label = "Button")` | Crea un botón enfocable. |
| `setLabel(std::string)` / `label()` | Cambia o lee el texto del botón. |
| `onClick(std::function<void()> callback)` | Registra la acción al pulsar el botón. |
| `click()` | Dispara programáticamente el callback si el botón está habilitado. |
| `setNormalStyle(const Style&)` | Estilo sin foco (por defecto: texto blanco). |
| `setFocusedStyle(const Style&)` | Estilo con foco (por defecto: texto negro sobre fondo cian en negrita). |

#### Ejemplo

```cpp
cbitui::Button btnGuardar("Guardar");
btnGuardar.setFocusedStyle(
    cbitui::Style{}.withForeground(cbitui::Color::Black())
                   .withBackground(cbitui::Color::BrightGreen())
                   .withBold());
btnGuardar.onClick([&]() {
    statusLabel.setText("Cambios guardados.");
});
```

---

### 7.6. `Checkbox` (`cbitui/widgets/checkbox.hpp`)

Casilla de verificación enfocable representada como `[x] Etiqueta` o `[ ] Etiqueta`.

- **Teclas**: `Enter` o `Espacio` alternan el estado.

| Método | Descripción |
| --- | --- |
| `explicit Checkbox(std::string label = "", bool checked = false)` | Crea una casilla de verificación. |
| `setLabel(std::string)` / `label()` | Cambia o lee el texto asociado. |
| `isChecked() const` | Devuelve `true` si está marcada. |
| `setChecked(bool checked)` | Establece el estado; si cambia, invoca `onChange`. |
| `toggle()` | Invierte el estado actual. |
| `onChange(std::function<void(bool)> callback)` | Callback invocado al cambiar de estado. |

#### Ejemplo

```cpp
cbitui::Checkbox chkAutoSave("Guardado automático", true);
chkAutoSave.onChange([&](bool activo) {
    statusLabel.setText(activo ? "Autoguardado activado" : "Autoguardado desactivado");
});
```

---

### 7.7. `RadioButton` y `RadioGroup` (`cbitui/widgets/radio_button.hpp`)

Botones de opción de selección exclusiva representados como `(*) Etiqueta` y `( ) Etiqueta`. `RadioGroup` coordina la exclusividad entre varios `RadioButton`.

- **Teclas**: `Enter` o `Espacio` seleccionan el botón enfocado.

#### `RadioGroup`

| Método | Descripción |
| --- | --- |
| `void add(RadioButton* button)` | Registra un botón en el grupo (sin duplicados). |
| `void select(RadioButton* button)` | Selecciona el botón indicado, desmarca el resto e invoca `button->onSelect_` y `group.onChange_`. |
| `RadioButton* selected() const` | Devuelve el botón seleccionado actualmente (o `nullptr`). |
| `void onChange(std::function<void(RadioButton*)> callback)` | Callback al cambiar la selección del grupo. |

#### `RadioButton`

| Método | Descripción |
| --- | --- |
| `explicit RadioButton(std::string label = "", RadioGroup* group = nullptr, bool selected = false)` | Crea una opción y, si se indica `group`, la registra automáticamente. |
| `setLabel(std::string)` / `label()` | Cambia o lee la etiqueta. |
| `setGroup(RadioGroup* group)` / `group()` | Asocia o consulta el grupo. |
| `isSelected() const` / `setSelected(bool)` / `select()` | Consulta o modifica la selección. |
| `onSelect(std::function<void()> callback)` | Callback ejecutado cuando esta opción resulta seleccionada. |

#### Ejemplo

```cpp
cbitui::RadioGroup themeGroup;
cbitui::RadioButton rbClaro("Tema claro", &themeGroup, false);
cbitui::RadioButton rbOscuro("Tema oscuro", &themeGroup, true);
cbitui::RadioButton rbSistema("Seguir al sistema", &themeGroup, false);

themeGroup.onChange([&](cbitui::RadioButton* elegido) {
    if (elegido != nullptr) {
        statusLabel.setText("Tema seleccionado: " + elegido->label());
    }
});
```

---

### 7.8. `TextInput` (`cbitui/widgets/text_input.hpp`)

Campo de texto editable de una línea con soporte completo UTF-8, desplazamiento horizontal automático cuando el texto supera el ancho visible y marcador de posición (*placeholder*).

- **Teclas**:
  - Escritura normal (ASCII y UTF-8).
  - `ArrowLeft` / `ArrowRight`: mover el cursor.
  - `Home` / `End`: ir al inicio o al final del texto.
  - `Backspace` / `Delete`: borrar carácter anterior o actual.
  - `Enter`: dispara `onSubmit`.

| Método | Descripción |
| --- | --- |
| `explicit TextInput(std::string placeholder = "")` | Crea el campo de texto con un texto guía opcional. |
| `setText(std::string_view text)` / `text()` | Establece o devuelve el texto actual (UTF-8). |
| `setPlaceholder(std::string)` / `placeholder()` | Texto mostrado cuando el campo está vacío y sin foco. |
| `setMaxLength(std::size_t maxLen)` | Límite máximo de glifos (`0` = sin límite). |
| `std::size_t cursorPosition() const` | Posición actual del cursor en índice de glifos. |
| `onChange(std::function<void(const std::string&)> callback)` | Callback en cada inserción o borrado. |
| `onSubmit(std::function<void(const std::string&)> callback)` | Callback al pulsar `Enter`. |

#### Ejemplo

```cpp
cbitui::TextInput inputNombre("Introduce tu nombre...");
inputNombre.setMaxLength(32);
inputNombre.onChange([&](const std::string& valor) {
    previewLabel.setText("Hola, " + valor);
});
inputNombre.onSubmit([&](const std::string& valor) {
    statusLabel.setText("Enviado: " + valor);
});
```

---

### 7.9. `List` (`cbitui/widgets/list.hpp`)

Lista vertical seleccionable con desplazamiento (*scroll*) automático cuando hay más elementos que filas visibles. El elemento seleccionado se muestra con el prefijo `> `.

- **Teclas**: `ArrowUp`, `ArrowDown`, `Home`, `End`, `PageUp`, `PageDown` (navegación) y `Enter` (`onActivate`).

| Método | Descripción |
| --- | --- |
| `explicit List(std::vector<std::string> items = {})` | Crea una lista; si no está vacía, selecciona el índice `0`. |
| `setItems(std::vector<std::string> items)` | Reemplaza los elementos y reinicia el desplazamiento. |
| `addItem(std::string item)` | Añade un elemento al final. |
| `clearItems()` | Vacía la lista (`selectedIndex` pasa a `-1`). |
| `items()` | Referencia constante al vector de elementos. |
| `selectedIndex()` / `setSelectedIndex(int index)` | Consulta o cambia el índice seleccionado (invoca `onSelect` si cambia). |
| `selectedItem()` | Devuelve el texto del elemento seleccionado (o cadena vacía). |
| `onSelect(std::function<void(int, const std::string&)> callback)` | Callback al cambiar la selección. |
| `onActivate(std::function<void(int, const std::string&)> callback)` | Callback al pulsar `Enter` sobre el elemento actual. |

#### Ejemplo

```cpp
cbitui::List archivos({"README.md", "Makefile", "src/main.cpp", "include/app.hpp"});
archivos.onSelect([&](int idx, const std::string& nombre) {
    infoLabel.setText("Seleccionado #" + std::to_string(idx) + ": " + nombre);
});
archivos.onActivate([&](int, const std::string& nombre) {
    statusLabel.setText("Abriendo " + nombre + "...");
});
```

---

### 7.10. `Dropdown` (`cbitui/widgets/dropdown.hpp`)

Selector desplegable compacto (ocupa 1 fila cuando está cerrado con indicador `▼`, y despliega sus opciones hacia abajo con indicador `▲` al abrirse). Al perder el foco se cierra automáticamente.

- **Teclas**:
  - Cerrado: `Enter` o `Espacio` para desplegar.
  - Abierto: `ArrowUp` / `ArrowDown` para resaltar, `Enter` para confirmar selección y cerrar, `Escape` para cerrar sin cambiar.

| Método | Descripción |
| --- | --- |
| `explicit Dropdown(std::vector<std::string> options = {})` | Crea el desplegable con las opciones indicadas. |
| `setOptions(std::vector<std::string> options)` / `options()` | Reemplaza o consulta la lista de opciones. |
| `selectedIndex()` / `setSelectedIndex(int index)` | Consulta o cambia la opción seleccionada (invoca `onSelect` si cambia). |
| `selectedOption()` | Devuelve el texto de la opción actual. |
| `isExpanded()` / `setExpanded(bool)` | Consulta o controla si la lista está desplegada. |
| `onSelect(std::function<void(int, const std::string&)> callback)` | Callback al confirmar una opción distinta. |

#### Ejemplo

```cpp
cbitui::Dropdown selectorNivel({"Debug", "Info", "Warning", "Error"});
selectorNivel.setSelectedIndex(1); // "Info"
selectorNivel.onSelect([&](int idx, const std::string& nivel) {
    statusLabel.setText("Nivel de log: " + nivel + " (" + std::to_string(idx) + ")");
});
```

---

### 7.11. `Menu` (`cbitui/widgets/menu.hpp`)

Menú interactivo con acciones asociadas a cada opción. Puede presentarse en vertical (`MenuOrientation::Vertical`) o como barra horizontal (`MenuOrientation::Horizontal`). Omite automáticamente las entradas deshabilitadas al navegar.

- **Teclas**:
  - Vertical: `ArrowUp` / `ArrowDown` (navegación circular).
  - Horizontal: `ArrowLeft` / `ArrowRight` (navegación circular).
  - Activación: `Enter` o `Espacio`.

- **`MenuItem`**: estructura con `std::string label`, `std::function<void()> action`, `bool enabled = true`.

| Método | Descripción |
| --- | --- |
| `explicit Menu(MenuOrientation orientation = MenuOrientation::Vertical)` | Crea el menú en la orientación indicada. |
| `addItem(std::string label, std::function<void()> action, bool enabled = true)` | Añade una entrada al menú. |
| `clearItems()` | Elimina todas las entradas. |
| `items()` | Devuelve la lista de `MenuItem`. |
| `selectedIndex()` / `setSelectedIndex(int index)` | Consulta o cambia la entrada seleccionada (ignora índices deshabilitados). |
| `setOrientation(MenuOrientation)` / `orientation()` | Cambia o consulta la orientación. |

#### Ejemplo

```cpp
cbitui::Menu barra(cbitui::MenuOrientation::Horizontal);
barra.addItem("Nuevo", [&]() { statusLabel.setText("Nuevo documento"); });
barra.addItem("Abrir", [&]() { statusLabel.setText("Abrir archivo"); });
barra.addItem("Exportar", [&]() {}, /*enabled=*/false); // Deshabilitada
barra.addItem("Salir", [&]() { app.quit(); });
```

---

### 7.12. `ProgressBar` (`cbitui/widgets/progress_bar.hpp`)

Barra de progreso no enfocable con valor normalizado en `[0.0f, 1.0f]` (los valores fuera de rango se ajustan automáticamente con `std::clamp`). Se dibuja con bloques `█` y `░`, y muestra el porcentaje a la derecha si hay espacio suficiente (`width >= 8`).

| Método | Descripción |
| --- | --- |
| `explicit ProgressBar(float progress = 0.0f)` | Crea la barra con un progreso inicial en `[0.0, 1.0]`. |
| `setProgress(float progress)` / `progress()` | Asigna o lee el progreso actual. |
| `setShowPercentage(bool show)` / `showPercentage()` | Muestra u oculta el sufijo numérico (` 75%`). |
| `setFilledStyle(const Style&)` | Estilo de la porción completada (por defecto: verde). |
| `setEmptyStyle(const Style&)` | Estilo de la porción restante (por defecto: gris oscuro). |

#### Ejemplo

```cpp
cbitui::ProgressBar progreso(0.65f);
progreso.setFilledStyle(cbitui::Style{}.withForeground(cbitui::Color::BrightCyan()));
progreso.setEmptyStyle(cbitui::Style{}.withForeground(cbitui::Color::BrightBlack()));
progreso.setShowPercentage(true);
```

---

## 8. Creación de widgets personalizados

Cuando los widgets integrados no cubren una necesidad concreta (un selector numérico, un gráfico ASCII, una tabla o un separador), basta con heredar de `cbitui::Widget` e implementar `preferredSize()`, `draw(Screen&)` y, si es interactivo, `handleEvent(const Event&)`.

### Ejemplo: Widget personalizado `SpinBox` (selector numérico con `←`/`→` o `+`/`-`)

```cpp
#include <cbitui/cbitui.hpp>
#include <algorithm>
#include <functional>
#include <string>

class SpinBox : public cbitui::Widget {
public:
    SpinBox(int minVal, int maxVal, int initial)
        : min_(minVal), max_(maxVal), value_(std::clamp(initial, minVal, maxVal)) {
        focusable_ = true;
    }

    int value() const { return value_; }

    void setValue(int v) {
        const int clamped = std::clamp(v, min_, max_);
        if (clamped != value_) {
            value_ = clamped;
            if (onChange_) {
                onChange_(value_);
            }
        }
    }

    void onChange(std::function<void(int)> cb) { onChange_ = std::move(cb); }

    cbitui::Size preferredSize() const override {
        return {14, 1};
    }

    void draw(cbitui::Screen& screen) override {
        if (!visible_ || width_ <= 0 || height_ <= 0) {
            return;
        }
        const auto style = focused_
            ? cbitui::Style{}.withForeground(cbitui::Color::Black())
                             .withBackground(cbitui::Color::Cyan())
                             .withBold()
            : cbitui::Style{}.withForeground(cbitui::Color::White());

        const std::string text = "< " + std::to_string(value_) + " >";
        cbitui::Drawing::drawText(screen, {x_, y_, width_, 1}, text, style, cbitui::Alignment::Left);
    }

    bool handleEvent(const cbitui::Event& event) override {
        if (!visible_ || !enabled_ || !focused_ || event.type != cbitui::EventType::Key) {
            return false;
        }
        const auto& k = event.key;
        if (k.key == cbitui::Key::ArrowLeft || (k.key == cbitui::Key::Character && k.character == '-')) {
            setValue(value_ - 1);
            return true;
        }
        if (k.key == cbitui::Key::ArrowRight || (k.key == cbitui::Key::Character && k.character == '+')) {
            setValue(value_ + 1);
            return true;
        }
        return false;
    }

private:
    int min_;
    int max_;
    int value_;
    std::function<void(int)> onChange_;
};
```

---

## 9. Ejemplos completos de aplicaciones

### Ejemplo 1: Formulario interactivo completo con validación

Combina `TextInput`, `Checkbox`, `RadioGroup`, `RadioButton`, `Dropdown`, `Button` y `Label` dentro de un diseño estructurado.

```cpp
#include <cbitui/cbitui.hpp>
#include <memory>
#include <string>

class FixedHeightPanel : public cbitui::Panel {
public:
    explicit FixedHeightPanel(int height, cbitui::BorderStyle border = cbitui::BorderStyle::None,
                              std::string title = "")
        : cbitui::Panel(border, std::move(title)), prefHeight_(height) {}

    cbitui::Size preferredSize() const override { return {0, prefHeight_}; }

private:
    int prefHeight_;
};

int main() {
    cbitui::Application app;

    cbitui::Window window(" Registro de proyecto ", cbitui::BorderStyle::Rounded);
    window.setLayout(std::make_unique<cbitui::VerticalLayout>(1, cbitui::Insets::all(1)));

    // Campo de nombre
    cbitui::Label lblNombre("Nombre del proyecto:");
    cbitui::TextInput txtNombre("ej. mi_servicio");
    txtNombre.setMaxLength(40);

    // Selección exclusiva de lenguaje
    FixedHeightPanel langPanel(5, cbitui::BorderStyle::Single, " Lenguaje ");
    langPanel.setLayout(std::make_unique<cbitui::VerticalLayout>(0, cbitui::Insets::symmetric(0, 1)));
    cbitui::RadioGroup langGroup;
    cbitui::RadioButton rbCpp("C++17", &langGroup, true);
    cbitui::RadioButton rbRust("Rust", &langGroup, false);
    cbitui::RadioButton rbGo("Go", &langGroup, false);
    langPanel.add(rbCpp);
    langPanel.add(rbRust);
    langPanel.add(rbGo);

    // Opciones adicionales
    cbitui::Checkbox chkGit("Inicializar repositorio Git", true);
    cbitui::Checkbox chkTests("Generar estructura de tests", true);

    // Selector de licencia
    cbitui::Label lblLicencia("Licencia:");
    cbitui::Dropdown ddLicencia({"MIT", "Apache-2.0", "GPL-3.0", "Propietaria"});

    // Estado
    cbitui::Label lblEstado("Usa Tab para navegar, Enter/Espacio para interactuar y Esc para salir.",
                            cbitui::Style{}.withForeground(cbitui::Color::Yellow()));

    // Barra de botones
    FixedHeightPanel actions(1);
    actions.setLayout(std::make_unique<cbitui::HorizontalLayout>(2));

    cbitui::Button btnCrear("Crear proyecto");
    btnCrear.onClick([&]() {
        if (txtNombre.text().empty()) {
            lblEstado.setStyle(cbitui::Style{}.withForeground(cbitui::Color::BrightRed()).withBold());
            lblEstado.setText("Error: el nombre del proyecto no puede estar vacío.");
            return;
        }
        const std::string lang = langGroup.selected() ? langGroup.selected()->label() : "N/A";
        lblEstado.setStyle(cbitui::Style{}.withForeground(cbitui::Color::BrightGreen()).withBold());
        lblEstado.setText("Proyecto '" + txtNombre.text() + "' (" + lang + ", " +
                          ddLicencia.selectedOption() + ") listo para crear.");
    });

    cbitui::Button btnSalir("Salir");
    btnSalir.onClick([&]() { app.quit(); });

    actions.add(btnCrear);
    actions.add(btnSalir);

    // Montaje del árbol
    window.add(lblNombre);
    window.add(txtNombre);
    window.add(langPanel);
    window.add(chkGit);
    window.add(chkTests);
    window.add(lblLicencia);
    window.add(ddLicencia);
    window.add(actions);
    window.add(lblEstado);

    app.onEvent([&](const cbitui::Event& ev) {
        if (ev.type == cbitui::EventType::Key && ev.key.key == cbitui::Key::Escape && !ddLicencia.isExpanded()) {
            app.quit();
            return true;
        }
        return false;
    });

    app.setRoot(window);
    return app.run();
}
```

---

### Ejemplo 2: Dashboard con menú superior, vista dividida y progreso

Muestra cómo construir una aplicación tipo panel de control con barra de menú horizontal, columna izquierda con lista interactiva y columna derecha con detalles dinámicos.

```cpp
#include <cbitui/cbitui.hpp>
#include <memory>
#include <string>
#include <vector>

class FlexPanel : public cbitui::Panel {
public:
    FlexPanel(int prefW, int prefH, cbitui::BorderStyle border = cbitui::BorderStyle::None,
              std::string title = "")
        : cbitui::Panel(border, std::move(title)), prefW_(prefW), prefH_(prefH) {}

    cbitui::Size preferredSize() const override { return {prefW_, prefH_}; }

private:
    int prefW_;
    int prefH_;
};

struct Tarea {
    std::string nombre;
    std::string descripcion;
    float progreso;
};

int main() {
    std::vector<Tarea> tareas = {
        {"Compilar núcleo", "Generar libcbita_utils.a con g++ -O2.", 1.0f},
        {"Ejecutar pruebas", "Suite de verificación unitaria en tests/.", 0.75f},
        {"Empaquetar release", "Copiar binarios y plantillas en bin/.", 0.30f},
        {"Documentación", "Actualizar manuales técnicos y ejemplos.", 0.55f}
    };

    cbitui::Application app;

    cbitui::Window root(" Panel de control ", cbitui::BorderStyle::Rounded);
    root.setLayout(std::make_unique<cbitui::VerticalLayout>(1, cbitui::Insets::symmetric(0, 1)));

    // 1. Barra superior (altura fija 1)
    cbitui::Menu topMenu(cbitui::MenuOrientation::Horizontal);

    // 2. Cuerpo dividido (altura flexible = 0)
    FlexPanel body(0, 0);
    body.setLayout(std::make_unique<cbitui::HorizontalLayout>(1));

    FlexPanel leftPane(28, 0, cbitui::BorderStyle::Single, " Tareas ");
    leftPane.setLayout(std::make_unique<cbitui::VerticalLayout>(0, cbitui::Insets::all(1)));

    FlexPanel rightPane(0, 0, cbitui::BorderStyle::Single, " Detalle ");
    rightPane.setLayout(std::make_unique<cbitui::VerticalLayout>(1, cbitui::Insets::all(1)));

    std::vector<std::string> nombres;
    for (const auto& t : tareas) nombres.push_back(t.nombre);

    cbitui::List taskList(nombres);
    cbitui::Label lblTitulo(tareas[0].nombre, cbitui::Style{}.withForeground(cbitui::Color::BrightCyan()).withBold());
    cbitui::Label lblDesc(tareas[0].descripcion);
    lblDesc.setWrap(true);
    cbitui::ProgressBar barProgreso(tareas[0].progreso);

    auto actualizarDetalle = [&](int idx) {
        if (idx < 0 || idx >= static_cast<int>(tareas.size())) return;
        const auto& t = tareas[static_cast<std::size_t>(idx)];
        lblTitulo.setText(t.nombre);
        lblDesc.setText(t.descripcion);
        barProgreso.setProgress(t.progreso);
    };

    taskList.onSelect([&](int idx, const std::string&) {
        actualizarDetalle(idx);
    });

    // Barra de estado
    cbitui::Label statusBar("Tab: cambiar foco | Flechas: navegar | Enter: activar",
                            cbitui::Style{}.withForeground(cbitui::Color::BrightBlack()));

    topMenu.addItem("Avanzar +10%", [&]() {
        const int idx = taskList.selectedIndex();
        if (idx >= 0) {
            auto& t = tareas[static_cast<std::size_t>(idx)];
            t.progreso = std::min(1.0f, t.progreso + 0.10f);
            actualizarDetalle(idx);
            statusBar.setText("Progreso actualizado en '" + t.nombre + "'.");
        }
    });
    topMenu.addItem("Reiniciar", [&]() {
        const int idx = taskList.selectedIndex();
        if (idx >= 0) {
            auto& t = tareas[static_cast<std::size_t>(idx)];
            t.progreso = 0.0f;
            actualizarDetalle(idx);
            statusBar.setText("Tarea '" + t.nombre + "' reiniciada.");
        }
    });
    topMenu.addItem("Salir", [&]() { app.quit(); });

    leftPane.add(taskList);
    rightPane.add(lblTitulo);
    rightPane.add(lblDesc);
    rightPane.add(barProgreso);

    body.add(leftPane);
    body.add(rightPane);

    root.add(topMenu);
    root.add(body);
    root.add(statusBar);

    app.setRoot(root);
    return app.run();
}
```

---

### Ejemplo 3: Navegación entre múltiples vistas (pantallas)

Es posible cambiar dinámicamente de pantalla dentro de la misma aplicación sustituyendo el widget raíz con `app.setRoot(...)`.

```cpp
#include <cbitui/cbitui.hpp>

int main() {
    cbitui::Application app;

    // Vista 1: Menú principal
    cbitui::Window mainView(" Menú principal ");
    cbitui::Label mainTitle("Selecciona una vista:");
    cbitui::Button toSettings("Ir a configuración");
    cbitui::Button btnExit("Salir");
    mainView.add(mainTitle);
    mainView.add(toSettings);
    mainView.add(btnExit);

    // Vista 2: Configuración
    cbitui::Window settingsView(" Configuración ");
    cbitui::Checkbox chkDebug("Activar modo depuración", false);
    cbitui::Button backBtn("Volver al menú");
    settingsView.add(chkDebug);
    settingsView.add(backBtn);

    // Transiciones
    toSettings.onClick([&]() { app.setRoot(settingsView); });
    backBtn.onClick([&]() { app.setRoot(mainView); });
    btnExit.onClick([&]() { app.quit(); });

    app.setRoot(mainView);
    return app.run();
}
```

---

### Ejemplo 4: Pruebas unitarias sin terminal interactiva (*headless*)

Gracias a que `Screen`, `Renderer` y `Application::handleEvent` / `renderTo` están desacoplados de la terminal física, cualquier interfaz puede probarse de forma determinista en tests automatizados:

```cpp
#include <cbitui/cbitui.hpp>
#include <cassert>

int main() {
    cbitui::Application app;
    cbitui::Window window(" Test ");

    bool clicked = false;
    cbitui::Button btn("Ejecutar");
    btn.onClick([&]() { clicked = true; });
    window.add(btn);

    app.setRoot(window);

    // Simular pulsación de Enter sobre el botón enfocado
    app.handleEvent(cbitui::Event::fromKey(cbitui::Input::makeKey(cbitui::Key::Enter)));
    assert(clicked);

    // Renderizar a un buffer en memoria y comprobar contenido
    cbitui::Screen screen(40, 10);
    app.renderTo(screen);
    assert(screen.getCell(0, 0).glyph == "╭"); // Esquina superior izquierda del borde Rounded

    return 0;
}
```

---

## 10. Buenas prácticas y consideraciones técnicas

- **Propiedad de memoria**: `Application::setRoot` y `Panel::add` no toman propiedad de los widgets (`Widget*`). Todos los widgets deben permanecer en ámbito hasta que `app.run()` retorne. Para colecciones dinámicas, utilizar `std::vector<std::unique_ptr<T>>`.
- **Actualización tras cambios estructurales**:
  - Si se añaden, eliminan, ocultan (`setVisible(false)`) o deshabilitan (`setEnabled(false)`) widgets en tiempo de ejecución, llamar a `app.refreshFocusables()` para mantener la cadena de foco coherente.
  - Si el estado visual cambia desde fuera de un `handleEvent` (por ejemplo, tras una operación externa), invocar `app.requestRedraw()`.
- **Control de tamaños en layouts**: Para paneles anidados dentro de `VerticalLayout` o `HorizontalLayout`, sobrescribir `preferredSize()` (como en el patrón `SizedPanel`) garantiza que los paneles fijos conserven su tamaño y los flexibles (`0`) se adapten correctamente al redimensionar la terminal.
- **Orden de dibujado con `Dropdown`**: Cuando un `Dropdown` se despliega, dibuja sus opciones en las filas inmediatamente inferiores a su cabecera. Dado que `Panel::draw` dibuja los hijos en el orden en que fueron añadidos, conviene situar el `Dropdown` de forma que los widgets añadidos posteriormente no sobrescriban el área desplegada (o dejar espacio/colocarlo al final del contenedor correspondiente).
- **Gestión de terminales no interactivas**: Si una aplicación puede ejecutarse en tuberías (*pipes*) o entornos sin TTY, invocar explícitamente `app.init()` antes de `app.run()` para capturar el error con `app.lastError()` y ofrecer una salida alternativa limpia.
