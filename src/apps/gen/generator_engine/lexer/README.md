# Fase 1: Lexer (`generator_engine/lexer/`)

El analizador léxico transforma el texto fuente `.tplbg` en una secuencia de `Token` anotados con su `SourceSpan` (`line`, `column`, `length`).

## Diseño de dos modos

Para que el formato `.tplbg` sea tan cómodo en proyectos simples como expresivo en generadores con lógica, el `Lexer` alterna automáticamente entre dos modos al encontrar encabezados de sección al inicio de línea (y con `braceDepth == 0`):

1. **Modo declarativo** (`[dirs]`, `[files]`, `[use]`, `[next_steps]`):
   - Ignora líneas vacías y comentarios (`#` o `//`).
   - Emite la primera línea `@tplbg ...` como `TokenKind::HeaderLine`.
   - Emite cada línea útil como `TokenKind::DeclLine` sin exigir comillas alrededor de rutas como `src/main.cpp` o comandos como `make && make run`.
2. **Modo código C++** (`[run]`):
   - Ignora espacios, saltos de línea, comentarios de línea `//` y comentarios de bloque `/* ... */`.
   - Reconoce palabras clave (`if`, `else`, `for`, `int`, `string`, `bool`, `true`, `false`), identificadores, literales enteros y cadenas entre comillas con secuencias de escape (`\n`, `\t`, `\"`, `\\`).
   - Reconoce operadores de 1 y 2 caracteres (`==`, `!=`, `<=`, `>=`, `&&`, `||`, `++`, `--`, `+=`, `-=`, `+`, `-`, `*`, `/`, `%`, `!`, `<`, `>`, `=`) y delimitadores (`( ) { } , ;`).

## Diagnósticos

Cualquier error léxico (cadena sin cerrar, comentario `/*` sin cerrar, `&` o `|` aislado, carácter no reconocido) se registra en `LexResult::diagnostics` con archivo, línea y columna exactos.
