# Manual de referencia: Plantillas `.tplb` y Generadores `.tplbg`

Este directorio contiene todos los recursos declarativos e imperativos que gobiernan el comportamiento de `gen`. El ejecutable `gen` no contiene plantillas ni estructuras de proyecto fijas en código C++; en su lugar, descubre, compila y ejecuta dinámicamente los archivos ubicados en:

- `src/apps/gen/assets/templates/**/*.tplb` — **Plantillas de contenido** de archivos individuales.
- `src/apps/gen/assets/generators/**/*.tplbg` — **Generadores estructurales y lógicos** de archivos y proyectos.

Al ejecutar `make` o `make gen`, el sistema de compilación sincroniza de forma incremental ambos directorios hacia:

- `bin/assets/gen/templates/`
- `bin/assets/gen/generators/`

Añadir o modificar archivos `.tplb` o `.tplbg` no requiere recompilar código C++; basta con ejecutar `make gen` (o `make gen-assets`) para copiar únicamente los archivos modificados. Los nuevos comandos, variantes de proyecto, descripciones de ayuda y sugerencias de autocompletado (`CLI11`) pasan a estar disponibles de inmediato.

---

## Índice

1. [Arquitectura general de `assets/`](#1-arquitectura-general-de-assets)
2. [Lenguaje `.tplb` (Template de Cbita)](#2-lenguaje-tplb-template-de-cbita)
   - [Formato y cabecera `@tplb`](#21-formato-y-cabecera-tplb)
   - [Variables e interpolación `{{VAR}}`](#22-variables-e-interpolación-var)
   - [Reglas y buenas prácticas en `.tplb`](#23-reglas-y-buenas-prácticas-en-tplb)
3. [Lenguaje `.tplbg` (Template Blueprint Generator)](#3-lenguaje-tplbg-template-blueprint-generator)
   - [Cabecera `@tplbg` y campos de metadata](#31-cabecera-tplbg-y-campos-de-metadata)
   - [Secciones declarativas (`[dirs]`, `[use]`, `[files]`, `[next_steps]`)](#32-secciones-declarativas)
   - [Sección imperativa `[run]` (sintaxis estilo C++)](#33-sección-imperativa-run-sintaxis-estilo-c)
   - [Tipos de datos, variables y ámbitos](#34-tipos-de-datos-variables-y-ámbitos)
   - [Operadores y tabla de precedencias](#35-operadores-y-tabla-de-precedencias)
   - [Control de flujo (`if / else if / else`, `for`)](#36-control-de-flujo)
   - [Acciones integradas del generador](#37-acciones-integradas-del-generador)
   - [Funciones helper disponibles en expresiones](#38-funciones-helper-disponibles-en-expresiones)
4. [Variables globales y de contexto automático](#4-variables-globales-y-de-contexto-automático)
   - [Variables en generadores `kind=file`](#41-variables-en-generadores-kindfile)
   - [Variables en generadores `kind=project`](#42-variables-en-generadores-kindproject)
   - [Variables de argumentos posicionales (`ARG_*`)](#43-variables-de-argumentos-posicionales-arg_)
   - [Comportamiento de variables al usar `use` / `use_in`](#44-comportamiento-de-variables-al-usar-use--use_in)
5. [Cómo `gen` descubre y expone comandos](#5-cómo-gen-descubre-y-expone-comandos)
6. [Ejemplos progresivos (de menos a más)](#6-ejemplos-progresivos-de-menos-a-más)
   - [Nivel 1: Plantilla `.tplb` y generador de archivo simple](#nivel-1-plantilla-tplb-y-generador-de-archivo-simple)
   - [Nivel 2: Generador con decisiones `if / else if / else`](#nivel-2-generador-con-decisiones-if--else-if--else)
   - [Nivel 3: Generador compuesto que reutiliza otros `.tplbg` con `use`](#nivel-3-generador-compuesto-que-reutiliza-otros-tplbg-con-use)
   - [Nivel 4: Proyecto declarativo completo](#nivel-4-proyecto-declarativo-completo)
   - [Nivel 5: Proyecto parametrizado con `[run]`, `for`, `use_in` y argumentos CLI](#nivel-5-proyecto-parametrizado-con-run-for-use_in-y-argumentos-cli)
7. [Verificación, depuración y errores comunes](#7-verificación-depuración-y-errores-comunes)

---

## 1. Arquitectura general de `assets/`

```text
src/apps/gen/assets/
├── README.md                   # Este manual de referencia
├── templates/                  # Archivos .tplb (contenido de ficheros)
│   ├── c/
│   ├── cpp/
│   ├── docs/
│   ├── gitignore/
│   ├── java/
│   ├── makefiles/
│   ├── python/
│   ├── scripts/
│   └── web/
└── generators/                 # Archivos .tplbg (estructura, comandos y lógica)
    ├── build/
    │   ├── gitignore.tplbg
    │   └── makefile.tplbg
    ├── c/
    │   ├── file.tplbg
    │   ├── header.tplbg
    │   └── main.tplbg
    ├── cpp/
    │   ├── class.tplbg
    │   ├── file.tplbg
    │   ├── header.tplbg
    │   └── main.tplbg
    ├── docs/
    ├── java/
    ├── python/
    ├── scripts/
    └── web/
```

Separación de responsabilidades:
- Un archivo **`.tplb`** define **qué contenido** tendrá un fichero concreto (código fuente, `Makefile`, `README.md`, `.gitignore`, etc.).
- Un archivo **`.tplbg`** define **cómo, dónde y bajo qué condiciones** se crean carpetas y se renderizan una o varias plantillas `.tplb` (o se invocan otros `.tplbg`).

### Resolución de rutas en tiempo de ejecución

Al ejecutarse `gen`, los directorios de activos se resuelven en el siguiente orden de prioridad:
1. Variables de entorno (útiles para pruebas aisladas):
   - `CBITA_GEN_TEMPLATES` para `.tplb`.
   - `CBITA_GEN_GENERATORS` para `.tplbg`.
2. Directorio junto al binario: `<carpeta_del_binario>/assets/gen/{templates,generators}` (normalmente `bin/assets/gen/`).
3. Respaldo de desarrollo relativo al binario: `../src/apps/gen/assets/{templates,generators}`.

---

## 2. Lenguaje `.tplb` (Template de Cbita)

### 2.1. Formato y cabecera `@tplb`

Todo archivo `.tplb` consta exactamente de dos partes:

1. **Línea 1 (obligatoria)**: cabecera de metadata que debe comenzar por `@tplb`, seguida de pares `clave=valor` separados por punto y coma (`;`).
2. **Líneas 2 hasta el final del archivo**: contenido literal de la plantilla, conservando indentación, tabuladores y saltos de línea exactamente tal como se escriban.

Sintaxis de la primera línea:
```text
@tplb id=<carpeta/nombre>; lang=<lenguaje>; ext=<extension>; role=<rol>; desc=<descripción>
```

| Campo | Obligatorio | Descripción |
| --- | --- | --- |
| `id` | Recomendado | Identificador lógico de la plantilla (p. ej. `cpp/main`). Si se omite, se deriva de la ruta relativa sin `.tplb`. |
| `lang` | Opcional | Lenguaje asociado (`cpp`, `c`, `java`, `python`, `html`, `markdown`, etc.). Informativo para `gen templates`. |
| `ext` | Opcional | Extensión o nombre típico de salida (`.cpp`, `.hpp`, `Makefile`). |
| `role` | Opcional | Función de la plantilla (`main`, `class_impl`, `header`, `build`, `project_starter`, etc.). |
| `desc` | Opcional | Descripción legible mostrada al ejecutar `gen templates` (también acepta `description`). |

> **Importante**: el carácter `;` actúa como separador de campos en la línea `@tplb`. No debe incluirse `;` dentro del texto de `desc` (usar `,` en su lugar).

### 2.2. Variables e interpolación `{{VAR}}`

Dentro del cuerpo de un `.tplb`, cualquier marcador encerrado entre dobles llaves `{{NOMBRE}}` es sustituido por el valor correspondiente al renderizarse la plantilla.

- Se ignoran espacios alrededor del nombre dentro de las llaves: `{{CLASS_NAME}}` y `{{ CLASS_NAME }}` son equivalentes.
- La sustitución se realiza en una sola pasada (si el valor sustituido contiene `{{...}}`, no se vuelve a expandir).
- Si un marcador no existe en el mapa de variables proporcionado, se conserva literalmente como `{{NOMBRE}}` en el archivo generado.

Ejemplo completo (`templates/cpp/header_module.tplb`):
```cpp
@tplb id=cpp/header_module; lang=cpp; ext=.hpp; role=module_header; desc=Cabecera C++ con include guards y namespace
#ifndef {{INCLUDE_GUARD}}
#define {{INCLUDE_GUARD}}

namespace {{NAMESPACE}} {

// Declaraciones del módulo {{STEM}}

} // namespace {{NAMESPACE}}

#endif // {{INCLUDE_GUARD}}
```

### 2.3. Reglas y buenas prácticas en `.tplb`

- **Tabuladores literales en Makefiles**: en plantillas de `makefiles/*.tplb`, las recetas de Make deben usar tabuladores literales (`\t`), no espacios. El motor `.tplb` preserva los bytes exactos del cuerpo.
- **Nombres de variables en `MAYÚSCULAS_CON_GUIONES`**: facilita distinguir visualmente los marcadores (`{{PROJECT_NAME}}`, `{{INCLUDE_GUARD}}`) del código del lenguaje destino.
- **Referencias desde `.tplbg`**: una plantilla ubicada en `templates/rust/main.tplb` se referencia por su ruta relativa sin extensión: `"rust/main"`.

---

## 3. Lenguaje `.tplbg` (Template Blueprint Generator)

Un archivo `.tplbg` describe un generador ejecutable por `gen`. Su sintaxis combina:
- **Secciones declarativas** (pensadas para definir árboles de carpetas y ficheros de forma limpia y sin ruido sintáctico).
- **Sección imperativa `[run]`** (pensada para decisiones `if / else if / else`, bucles `for`, cálculos con operadores y composición dinámica).

Ambos estilos pueden combinarse libremente en un mismo archivo `.tplbg`.

### 3.1. Cabecera `@tplbg` y campos de metadata

La primera línea no vacía del archivo debe empezar por `@tplbg` seguido de pares `clave=valor` separados por `;`:

```ini
@tplbg id=cpp/file; kind=file; cmd=cpp; aliases=c++,cc; ext=.cpp,.cc,.cxx; default_ext=.cpp; desc=Genera archivo fuente C++
```

| Campo | Aplica a | Descripción |
| --- | --- | --- |
| `id` | Todos | Identificador único (p. ej. `cpp/main`, `cpp/file`). Si se omite, se toma la ruta relativa sin `.tplbg`. |
| `kind` | Todos | Tipo de generador: `project` (por defecto) o `file`. |
| `lang` | `project` | Lenguaje principal del proyecto (p. ej. `cpp`, `java`, `rust`). Si se omite, se extrae de la primera carpeta del `id`. |
| `variant` | `project` | Nombre de variante dentro del lenguaje. Si es `main`, el proyecto puede invocarse directamente como `gen project <lang>`. Otras variantes se invocan como `gen project <lang>/<variant>`. |
| `cmd` | `file` | Nombre del subcomando CLI que se registra automáticamente en `gen` (p. ej. `cpp`, `class`, `Makefile`). |
| `aliases` | Todos | Lista separada por comas de nombres alternativos (`c++,cc`, `py`, `clase`). |
| `ext` | `file` | Lista separada por comas de extensiones (`.cpp,.cc`) o nombres exactos (`Makefile`, `.gitignore`) que permiten el atajo `gen <archivo>` y `gen file <archivo>`. |
| `default_ext` | `file` | Extensión que se añade automáticamente si el usuario no escribe extensión (p. ej. `default_ext=.cpp` convierte `gen cpp main` en `main.cpp`). |
| `args` | `file` | Modo de argumentos posicionales: `files` (por defecto: exige al menos un archivo y ejecuta el generador una vez por cada argumento) u `optional` (permite 0 o más argumentos y ejecuta el generador una única vez pasando `ARG_0`, `ARG_1`, ..., `ARG_COUNT`). |
| `suggestions` | `file` | Lista separada por comas de valores sugeridos por el autocompletado de terminal (`CLI11`) y mostrados en la ayuda (p. ej. `suggestions=cpp,c,java`). |
| `desc` | Todos | Descripción mostrada en `gen help`, `gen generators` y en el menú de autocompletado (no usar `;` dentro del texto). |

### 3.2. Secciones declarativas

En modo declarativo se ignoran las líneas vacías y las líneas de comentario que comiencen por `#` o `//`. Todas las cadenas admiten interpolación `{{VARIABLE}}`.

#### `[dirs]`
Crea directorios relativos al directorio raíz de ejecución (uno por línea). Se crean de forma recursiva si hay subcarpetas anidadas:
```ini
[dirs]
build
include
src/core
src/utils
tests
```

#### `[files]`
Genera archivos a partir de plantillas `.tplb` o archivos vacíos mediante el operador `<-`:
```ini
[files]
# Formato: ruta_destino <- id_plantilla [VAR1=valor1 VAR2="valor con espacios"]
Makefile            <- makefiles/cpp        PROJECT_NAME={{PROJECT_NAME}}
src/main.cpp        <- cpp/main_project     HEADER_INCLUDE=app.hpp
include/app.hpp     <- cpp/starter_app_hpp  INCLUDE_GUARD=APP_HPP
docs/README.md      <- docs/docs_readme     PROJECT_NAME={{PROJECT_NAME}}
lib/.gitkeep        <- @empty
```
- El token especial `@empty` crea un archivo vacío (útil para `.gitkeep` o `__init__.py`).
- Si un valor contiene espacios, debe encerrarse entre comillas dobles (`GREETING="Hola mundo"`).
- Además de las variables pasadas explícitamente en la línea, la plantilla `.tplb` hereda automáticamente todas las variables del entorno actual.

#### `[use]`
Invoca otro archivo `.tplbg` por su `id`, permitiendo reutilizar generadores existentes:
```ini
[use]
build/makefile   LANG=cpp  PROJECT_NAME={{PROJECT_NAME}}
build/gitignore  LANG=cpp
```

#### `[next_steps]`
Define instrucciones informativas que se muestran al usuario al finalizar la generación de un proyecto:
```ini
[next_steps]
make && make run
make test
```

### 3.3. Sección imperativa `[run]` (sintaxis estilo C++)

Al declarar el encabezado `[run]`, el analizador cambia a modo código con sintaxis familiar de C++:
- Soporta comentarios de línea (`// ...`) y comentarios de bloque (`/* ... */`).
- Todas las declaraciones y acciones terminan con punto y coma (`;`).
- Las cadenas de texto se escriben entre comillas dobles (`"..."`) y admiten secuencias de escape: `\n`, `\t`, `\r`, `\"`, `\\`.
- Es posible abrir otra sección declarativa (`[dirs]`, `[files]`, `[next_steps]`, etc.) después de `[run]` siempre que esté fuera de llaves (`{ }`) y al inicio de línea.

### 3.4. Tipos de datos, variables y ámbitos

Existen tres tipos de datos en `[run]`:

| Tipo | Valor por defecto | Ejemplos |
| --- | --- | --- |
| `int` | `0` (entero con signo de 64 bits) | `int n = 5;`, `int neg = -10;` |
| `string` | `""` | `string s = "hola";` |
| `bool` | `false` | `bool ok = true;`, `bool empty = false;` |

Reglas de conversión y ámbito:
- Una declaración `int x = expr;`, `string s = expr;` o `bool b = expr;` convierte el resultado de `expr` al tipo declarado.
- En condiciones (`if`, `for`, `!`, `&&`, `||`):
  - `bool`: su valor booleano.
  - `int`: `false` si es `0`, `true` en caso contrario.
  - `string`: `false` si está vacía, `"false"` o `"0"` (ignorando mayúsculas y espacios); `true` en caso contrario.
- Los bloques `{ ... }`, los bucles `for` y las invocaciones `use` crean **ámbitos léxicos propios**: las variables declaradas dentro de un bloque no contaminan el ámbito exterior, pero las asignaciones a variables ya declaradas fuera modifican la variable del ámbito padre.

### 3.5. Operadores y tabla de precedencias

Las expresiones de `[run]` se analizan mediante un **Parser de Pratt** con los siguientes niveles de precedencia (de menor a mayor):

| Nivel | Operadores | Asociatividad | Comportamiento |
| ---: | --- | --- | --- |
| 1 | `=`, `+=`, `-=` | Derecha | Asignación simple y compuesta (`+=` suma enteros o concatena cadenas). |
| 2 | `\|\|` | Izquierda | OR lógico con cortocircuito (no evalúa el lado derecho si el izquierdo es verdadero). |
| 3 | `&&` | Izquierda | AND lógico con cortocircuito (no evalúa el lado derecho si el izquierdo es falso). |
| 4 | `==`, `!=` | Izquierda | Igualdad y desigualdad entre valores. |
| 5 | `<`, `<=`, `>`, `>=` | Izquierda | Comparación numérica (enteros) o lexicográfica (cadenas). |
| 6 | `+`, `-` | Izquierda | `+` suma enteros o concatena si alguno de los operandos es `string`; `-` resta enteros. |
| 7 | `*`, `/`, `%` | Izquierda | Multiplicación, división entera y módulo (división o módulo por cero produce error controlado). |
| 8 | `-x`, `!x`, `++x`, `--x` | Prefijo | Negación aritmética, negación lógica, pre-incremento y pre-decremento. |
| 9 | `x++`, `x--`, `fn(...)` | Postfijo | Post-incremento, post-decremento y llamada a función helper. |

Los paréntesis `(...)` permiten agrupar y alterar el orden de evaluación en cualquier nivel.

### 3.6. Control de flujo

#### Condicional `if / else if / else`
```cpp
[run]
if (STEM_LOWER == "main") {
    file(TARGET, "cpp/main", GREETING = "Hola desde C++!");
} else if (IS_CLASS) {
    file(TARGET, "cpp/class", HEADER_INCLUDE = STEM + ".hpp", CLASS_NAME = CLASS_NAME);
} else {
    file(TARGET, "cpp/module", HEADER_INCLUDE = STEM + ".hpp", NAMESPACE = NAMESPACE, STEM = STEM);
}
```

#### Bucle `for`
Admite la forma completa estilo C++ `for (init; cond; step) { ... }` (cualquiera de las tres cláusulas es opcional):
```cpp
[run]
for (int i = 0; i < 4; i++) {
    string idx = to_string(i + 1);
    dir("modulo_" + idx);
    empty("modulo_" + idx + "/.gitkeep");
}
```
> Por seguridad frente a errores tipográficos, el evaluador impone un límite máximo de **10 000 iteraciones** por bucle `for`.

### 3.7. Acciones integradas del generador

Todas las acciones se escriben como sentencias terminadas en `;` dentro de `[run]`:

| Acción | Descripción |
| --- | --- |
| `dir(ruta);` | Crea el directorio `ruta` (relativo a la raíz actual). |
| `empty(ruta);` | Crea un archivo vacío en `ruta` (crea directorios padres automáticamente). |
| `file(destino, tpl_id [, K = expr, ...]);` | Renderiza la plantilla `.tplb` identificada por `tpl_id` y escribe el resultado en `destino`. |
| `use(gen_id [, K = expr, ...]);` | Ejecuta otro generador `.tplbg` en la misma raíz actual, pasando variables opcionales. |
| `use_in(subcarpeta, gen_id [, K = expr, ...]);` | Ejecuta otro generador `.tplbg` tomando `subcarpeta` como su directorio raíz. |
| `next_step(texto);` | Añade una línea al resumen de "Siguientes pasos" mostrado al concluir la ejecución. |

Protecciones automáticas al ejecutar acciones:
- **No sobrescritura accidental**: si un archivo destino ya existe, se omite con aviso `[OMIT]` salvo que el usuario haya pasado `-f` o `--force`.
- **Detección de ciclos en `use`**: el motor mantiene una pila de generadores activos y un límite de profundidad de 16 niveles; cualquier ciclo (`A -> B -> A`) se detiene con un error descriptivo.

### 3.8. Funciones helper disponibles en expresiones

| Función | Firma | Resultado |
| --- | --- | --- |
| `defined(nombre)` | `defined(string) -> bool` | Devuelve `true` si la variable `nombre` está definida en el entorno actual. |
| `lower(texto)` | `lower(string) -> string` | Convierte a minúsculas. |
| `upper(texto)` | `upper(string) -> string` | Convierte a mayúsculas. |
| `to_int(val [, def])` | `to_int(any [, int]) -> int` | Convierte a entero; si falla o está vacío devuelve `def` (o `0` si no se indica). |
| `to_string(val)` | `to_string(any) -> string` | Convierte un `int`, `bool` o `string` a cadena. |
| `guard(ruta)` | `guard(string) -> string` | Genera un include guard C/C++ válido en mayúsculas omitiendo prefijos `include/`, `inc/` o `src/` (p. ej. `include/core/Motor.hpp` → `CORE_MOTOR_HPP`). |
| `sanitize(texto)` | `sanitize(string) -> string` | Normaliza un texto a identificador válido (`[A-Za-z_][A-Za-z0-9_]*`). |
| `is_class(texto)` | `is_class(string) -> bool` | Devuelve `true` si empieza por mayúscula y contiene solo caracteres alfanuméricos o `_` (PascalCase). |
| `stem(ruta)` | `stem(string) -> string` | Devuelve el nombre del archivo sin directorio ni extensión (`src/Motor.cpp` → `Motor`). |
| `ext(ruta)` | `ext(string) -> string` | Devuelve la extensión en minúsculas (`src/Motor.HPP` → `.hpp`). |
| `exists(ruta)` | `exists(string) -> bool` | Comprueba si `ruta` existe en disco (relativa a la raíz actual). |

---

## 4. Variables globales y de contexto automático

Antes de ejecutar un `.tplbg`, el motor inyecta automáticamente un conjunto de variables de contexto en el entorno raíz. Todas pueden usarse tanto en `{{VAR}}` (secciones declarativas y `.tplb`) como directamente por nombre en `[run]`.

### 4.1. Variables en generadores `kind=file`

Supóngase la invocación `gen cpp src/core/Persona` (con `default_ext=.cpp` en `cpp/file.tplbg`):

| Variable | Tipo | Ejemplo de valor | Descripción |
| --- | --- | --- | --- |
| `TARGET` | `string` | `"src/core/Persona.cpp"` | Ruta destino final tras aplicar `default_ext` si faltaba extensión. |
| `BASE_PATH` | `string` | `"src/core/Persona"` | Ruta destino sin extensión (útil para generar pares `.hpp` / `.cpp`). |
| `FILENAME` | `string` | `"Persona.cpp"` | Nombre de archivo con extensión (sin carpetas). |
| `STEM` | `string` | `"Persona"` | Nombre de archivo sin carpetas ni extensión. |
| `STEM_LOWER` | `string` | `"persona"` | `STEM` en minúsculas. |
| `EXT` | `string` | `".cpp"` | Extensión en minúsculas. |
| `CLASS_NAME` | `string` | `"Persona"` | Identificador válido derivado de `STEM`. |
| `NAMESPACE` | `string` | `"persona"` | Identificador válido derivado de `STEM_LOWER`. |
| `FN_PREFIX` | `string` | `"persona"` | Prefijo válido para funciones C derivado de `STEM_LOWER`. |
| `INCLUDE_GUARD` | `string` | `"CORE_PERSONA_CPP"` | Include guard derivado de `TARGET`. |
| `INCLUDE_GUARD_HPP` | `string` | `"CORE_PERSONA_HPP"` | Include guard derivado de `BASE_PATH + ".hpp"`. |
| `IS_CLASS` | `bool` | `true` | `true` si `STEM` sigue convención de clase (`PascalCase`). |
| `PROJECT_NAME` | `string` | nombre de carpeta actual | Nombre resuelto del directorio de trabajo actual. |

### 4.2. Variables en generadores `kind=project`

Supóngase la invocación `gen project cpp mi_app`:

| Variable | Tipo | Ejemplo de valor | Descripción |
| --- | --- | --- | --- |
| `PROJECT_NAME` | `string` | `"mi_app"` | Nombre del proyecto (si no se indica en CLI, toma el nombre de la carpeta actual). |
| `ROOT_DIR` | `string` | `"mi_app"` o `"."` | Directorio raíz donde se genera el proyecto. |

### 4.3. Variables de argumentos posicionales (`ARG_*`)

Tanto en `kind=project` (argumentos adicionales tras el nombre del proyecto) como en `kind=file` con `args=optional`:

| Variable | Tipo | Descripción |
| --- | --- | --- |
| `ARG_COUNT` | `int` | Cantidad de argumentos adicionales recibidos. |
| `ARG_0`, `ARG_1`, ... | `string` | Valor de cada argumento posicional adicional (solo definidos si `i < ARG_COUNT`). |

Ejemplos de cómo se reciben:
- `gen Makefile java mi_app` → `ARG_COUNT = 2`, `ARG_0 = "java"`, `ARG_1 = "mi_app"`.
- `gen project cpp/ejercicios curso_cpp 5` → `PROJECT_NAME = "curso_cpp"`, `ARG_COUNT = 1`, `ARG_0 = "5"`.

### 4.4. Comportamiento de variables al usar `use` / `use_in`

Al invocar un sub-generador mediante `use("otro/gen", KEY = valor)`:
- El sub-generador hereda todas las variables visibles del llamador en un entorno hijo, sobrescribiendo las pasadas explícitamente.
- **Recálculo inteligente de `TARGET`**: si el llamador pasa un `TARGET` distinto al actual (por ejemplo `use("cpp/header", TARGET = BASE_PATH + ".hpp")`), el motor recalcula automáticamente `STEM`, `STEM_LOWER`, `EXT`, `CLASS_NAME`, `INCLUDE_GUARD`, `IS_CLASS`, etc. para ese nuevo `TARGET`, respetando cualquier otra variable explícita pasada en el mismo `use`.

---

## 5. Cómo `gen` descubre y expone comandos

Al iniciarse, `gen` escanea recursivamente `bin/assets/gen/generators/**/*.tplbg`:

1. **Generadores `kind=project`**:
   - Quedan disponibles bajo `gen project` (y sus alias `gen proyect` / `gen proyecto`).
   - Si `variant=main`, se invocan por lenguaje o alias: `gen project cpp mi_app` o `gen project c++ mi_app`.
   - Si `variant` es distinto de `main`, se invocan como `gen project <lang>/<variant> [nombre]` (también se acepta `:` como separador: `cpp:lib`).
   - El autocompletado `CLI11` sugiere automáticamente todos los proyectos y variantes encontrados al pulsar `gen project <Tab>`.
2. **Generadores `kind=file`**:
   - Cada generador con `cmd` no vacío se registra como comando de primer nivel `gen <cmd>` junto con sus `aliases`.
   - Si define `ext`, también funciona el atajo directo `gen <archivo.ext>` y `gen file <archivo.ext>`.
   - Si define `suggestions`, el autocompletado sugiere dichos valores; de lo contrario, activa el completado de archivos del sistema.

---

## 6. Ejemplos progresivos (de menos a más)

### Nivel 1: Plantilla `.tplb` y generador de archivo simple

Objetivo: añadir el comando `gen json <archivo>` (y el atajo `gen config.json`) para generar un archivo JSON base.

**Paso 1** — Crear `src/apps/gen/assets/templates/data/json.tplb`:
```json
@tplb id=data/json; lang=json; ext=.json; role=config; desc=Archivo JSON base
{
  "name": "{{STEM}}",
  "version": "1.0.0",
  "enabled": true
}
```

**Paso 2** — Crear `src/apps/gen/assets/generators/data/json.tplbg`:
```cpp
@tplbg id=data/json; kind=file; cmd=json; ext=.json; default_ext=.json; desc=Genera un archivo JSON base

[run]
file(TARGET, "data/json", STEM = STEM);
```

**Paso 3** — Sincronizar y probar:
```bash
make gen
gen json configuracion        # Crea configuracion.json
gen datos.json                # Atajo directo por extensión
```

---

### Nivel 2: Generador con decisiones `if / else if / else`

Objetivo: añadir `gen rs <archivo>` para Rust, generando `fn main()` si el archivo es `main.rs`, estructura de librería si es `lib.rs`, o un módulo normal en el resto de casos.

**Paso 1** — Crear las plantillas `.tplb` en `src/apps/gen/assets/templates/rust/`:

`main.tplb`:
```rust
@tplb id=rust/main; lang=rust; ext=.rs; role=main; desc=Punto de entrada Rust
fn main() {
    println!("Hola desde {{PROJECT_NAME}}!");
}
```

`lib.tplb`:
```rust
@tplb id=rust/lib; lang=rust; ext=.rs; role=lib; desc=Raíz de librería Rust
pub fn greeting(target: &str) -> String {
    if target.is_empty() {
        "Hola, mundo!".to_string()
    } else {
        format!("Hola, {}!", target)
    }
}
```

`module.tplb`:
```rust
@tplb id=rust/module; lang=rust; ext=.rs; role=module; desc=Módulo Rust base
/// Módulo {{STEM}}.
pub fn init() {
    // Implementación del módulo {{STEM}}
}
```

**Paso 2** — Crear `src/apps/gen/assets/generators/rust/file.tplbg`:
```cpp
@tplbg id=rust/file; kind=file; cmd=rs; aliases=rust; ext=.rs; default_ext=.rs; desc=Genera archivo fuente Rust (.rs)

[run]
if (STEM_LOWER == "main") {
    file(TARGET, "rust/main", PROJECT_NAME = PROJECT_NAME);
} else if (STEM_LOWER == "lib") {
    file(TARGET, "rust/lib");
} else {
    file(TARGET, "rust/module", STEM = STEM);
}
```

Uso tras `make gen`:
```bash
gen rs main.rs      # Usa rust/main
gen rs lib.rs       # Usa rust/lib
gen rs parser.rs    # Usa rust/module
```

---

### Nivel 3: Generador compuesto que reutiliza otros `.tplbg` con `use`

Objetivo: crear un comando `gen component <Nombre>` que genere una carpeta con tres archivos (`<Nombre>.html`, `<Nombre>.css`, `<Nombre>.js`) reutilizando los generadores `web/html`, `web/css` y `web/js` ya existentes.

Crear `src/apps/gen/assets/generators/web/component.tplbg`:
```cpp
@tplbg id=web/component; kind=file; cmd=component; aliases=comp; desc=Genera un componente web (HTML, CSS y JS)

[run]
string folder = "components/" + STEM_LOWER;
dir(folder);

use("web/html", TARGET = folder + "/" + STEM_LOWER + ".html");
use("web/css",  TARGET = folder + "/" + STEM_LOWER + ".css");
use("web/js",   TARGET = folder + "/" + STEM_LOWER + ".js");
```

Uso tras `make gen`:
```bash
gen component Navbar
# Crea:
#   components/navbar/navbar.html
#   components/navbar/navbar.css
#   components/navbar/navbar.js
```

---

### Nivel 4: Proyecto declarativo completo

Objetivo: añadir un nuevo tipo de proyecto `gen project rust [nombre]` combinando secciones declarativas (`[dirs]`, `[use]`, `[files]`, `[next_steps]`).

**Paso 1** — Crear `src/apps/gen/assets/templates/rust/cargo.tplb`:
```toml
@tplb id=rust/cargo; lang=toml; ext=.toml; role=project_config; desc=Manifiesto Cargo.toml
[package]
name = "{{PROJECT_NAME}}"
version = "0.1.0"
edition = "2021"

[dependencies]
```

**Paso 2** — Crear `src/apps/gen/assets/generators/rust/main.tplbg`:
```ini
@tplbg id=rust/main; kind=project; lang=rust; variant=main; aliases=rs; desc=Proyecto Rust con Cargo (src, tests, docs)

[dirs]
docs
src
tests

[use]
build/gitignore  LANG=cpp

[files]
Cargo.toml     <- rust/cargo       PROJECT_NAME={{PROJECT_NAME}}
src/main.rs    <- rust/main        PROJECT_NAME={{PROJECT_NAME}}
src/lib.rs     <- rust/lib
docs/README.md <- docs/docs_readme PROJECT_NAME={{PROJECT_NAME}}
tests/.gitkeep <- @empty

[next_steps]
cargo build
cargo run
```

Uso tras `make gen`:
```bash
gen project rust mi_crate
```
Al tener `variant=main`, `rust` aparece automáticamente en `gen help`, en `gen generators` y al pulsar `gen project <Tab>`.

---

### Nivel 5: Proyecto parametrizado con `[run]`, `for`, `use_in` y argumentos CLI

Objetivo: crear una variante de proyecto C++ (`cpp/ejercicios`) que reutilice la base de `cpp/main` y genere dinámicamente `N` subcarpetas de ejercicios (pasando `N` como argumento extra, o `3` por defecto), cada una con su propio `main.cpp` y una clase auxiliar.

Crear `src/apps/gen/assets/generators/cpp/ejercicios.tplbg`:
```cpp
@tplbg id=cpp/ejercicios; kind=project; lang=cpp; variant=ejercicios; desc=Proyecto C++ con N ejercicios generados en bucle

[use]
cpp/main

[run]
int total = 3;
if (ARG_COUNT >= 1) {
    total = to_int(ARG_0, 3);
}

// Acotar el rango por seguridad
if (total < 1) {
    total = 1;
} else if (total > 20) {
    total = 20;
}

for (int i = 0; i < total; i++) {
    string num = to_string(i + 1);
    string sub = "ejercicios/ej" + num;
    dir(sub);

    file(sub + "/main.cpp", "cpp/main", GREETING = "Ejercicio " + num + " de " + PROJECT_NAME);
    use_in(sub, "cpp/class", TARGET = "Ejercicio" + num);
}

next_step("Revisa las carpetas generadas en ejercicios/ej1..ej" + to_string(total));
```

Uso tras `make gen`:
```bash
# Genera el proyecto base C++ + 5 subcarpetas ejercicios/ej1 .. ejercicios/ej5
gen project cpp/ejercicios practicas_cpp 5
```

---

## 7. Verificación, depuración y errores comunes

### Comandos útiles de inspección
```bash
make gen          # Sincroniza los .tplb y .tplbg modificados a bin/assets/gen/
gen generators    # Verifica que todos los .tplbg nuevos aparecen listados
gen templates     # Verifica que todas las plantillas .tplb son válidas
make test         # Ejecuta la suite de tests (incluyendo test_gen_engine)
```

### Probar plantillas sin modificar `bin/assets/`
Es posible apuntar temporalmente a carpetas experimentales mediante variables de entorno:
```bash
CBITA_GEN_GENERATORS=/tmp/mis_generadores CBITA_GEN_TEMPLATES=/tmp/mis_templates ./bin/gen generators
```

### Errores frecuentes y solución

| Síntoma / Error | Causa | Solución |
| --- | --- | --- |
| El `.tplb` o `.tplbg` no aparece en `gen templates` / `gen generators`. | Falta la cabecera `@tplb` o `@tplbg` en la primera línea no vacía, o no se ejecutó `make gen`. | Asegurar que la línea 1 empieza por `@tplb` / `@tplbg` y ejecutar `make gen`. |
| La descripción (`desc=`) aparece cortada a la mitad. | Hay un carácter `;` dentro del valor de `desc`. | Sustituir `;` por `,` dentro de la metadata. |
| `error [parser]: Se esperaba ';' al final de la sentencia` | Falta punto y coma en una línea dentro de `[run]`. | Revisar la línea y columna indicadas en el diagnóstico. |
| `error [runtime]: Variable no definida: 'X'` | Se usó una variable no inyectada ni declarada en `[run]`. | Comprobar con `defined("X")` antes de leerla o declararla con `string`/`int`/`bool`. |
| `error [runtime]: Ciclo detectado al invocar generador '...'` | Un `.tplbg` invoca directa o indirectamente a sí mismo con `use`. | Romper la dependencia circular extrayendo la parte común a un tercer `.tplbg`. |
| `[OMIT] archivo ya existe` | Protección frente a sobrescritura accidental. | Ejecutar el comando añadiendo `-f` o `--force`. |
| En un `Makefile` generado aparece `missing separator`. | La plantilla `.tplb` del `Makefile` usó espacios en vez de tabuladores (`\t`). | Reemplazar los espacios iniciales de las recetas por tabuladores literales en `makefiles/*.tplb`. |
