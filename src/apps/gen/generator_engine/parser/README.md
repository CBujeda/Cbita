# Fase 3: Parser (`generator_engine/parser/`)

Implementa un **parser manual híbrido** dividido en tres archivos con responsabilidades bien delimitadas:

1. **[parser_sections.cpp](parser_sections.cpp)** — *Descenso Recursivo (estructura)*:
   - Parsea la cabecera `@tplbg` y las secciones declarativas `[dirs]`, `[files]`, `[use]` y `[next_steps]`.
   - Traduce cada línea declarativa directamente a nodos `DirStmt`, `FileStmt`, `EmptyFileStmt`, `UseStmt` y `NextStepStmt`.
2. **[parser_stmt.cpp](parser_stmt.cpp)** — *Descenso Recursivo (sentencias `[run]`)*:
   - Parsea bloques `{ ... }`, `if (...) ... else if (...) ... else ...`, `for (init; cond; step) ...`, declaraciones tipadas (`int`, `string`, `bool`), acciones integradas (`dir`, `empty`, `file`, `use`, `use_in`, `next_step`) y sentencias de expresión.
   - Incluye recuperación básica de errores (`synchronizeStmt`) para reportar múltiples errores sin entrar en bucles infinitos.
3. **[parser_expr.cpp](parser_expr.cpp)** — *Parser de Pratt (expresiones)*:
   - Algoritmo *Top-Down Operator Precedence* (`parseExpression(minPrec)`):
     - `parsePrefix()` (**nud**): literales, identificadores, operadores unarios (`-`, `!`, `++`, `--`) y paréntesis `(...)`.
     - `parseInfix()` (**led**): operadores binarios, asignaciones (`=`, `+=`, `-=`), postfijos (`++`, `--`) y llamadas `fn(...)`.

## Tabla de precedencias ([precedence.hpp](precedence.hpp))

| Nivel | Enum | Operadores | Asociatividad |
| ---: | --- | --- | --- |
| 1 | `Assignment` | `=`, `+=`, `-=` | Derecha |
| 2 | `LogicalOr` | `\|\|` | Izquierda |
| 3 | `LogicalAnd` | `&&` | Izquierda |
| 4 | `Equality` | `==`, `!=` | Izquierda |
| 5 | `Comparison` | `<`, `<=`, `>`, `>=` | Izquierda |
| 6 | `Term` | `+`, `-` | Izquierda |
| 7 | `Factor` | `*`, `/`, `%` | Izquierda |
| 8 | `Unary` | `-x`, `!x`, `++x`, `--x` | Prefijo |
| 9 | `Postfix` | `x++`, `x--`, `fn(...)` | Postfijo |
