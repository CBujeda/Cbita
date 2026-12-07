# Fase 2: AST (`generator_engine/ast/`)

Define el Árbol de Sintaxis Abstracta en [ast.hpp](ast.hpp). Todas las secciones declarativas y todas las sentencias del bloque `[run]` se normalizan a **una única jerarquía de nodos**, evitando lógica duplicada en el evaluador.

## Jerarquía de nodos

### Expresiones (`Expr`)
Construidas por el Parser de Pratt:
- `LiteralExpr`: entero (`int64_t`), booleano (`bool`) o cadena (`std::string`, con bandera `interpolate` para sustituir `{{VAR}}` en secciones declarativas).
- `VarExpr`: referencia a una variable del entorno.
- `UnaryExpr`: `-x`, `!x`, `++x`, `--x`.
- `PostfixExpr`: `x++`, `x--`.
- `BinaryExpr`: `+`, `-`, `*`, `/`, `%`, `==`, `!=`, `<`, `<=`, `>`, `>=`, `&&`, `||`.
- `AssignExpr`: `=`, `+=`, `-=`.
- `CallExpr`: llamadas a funciones helper (`lower`, `upper`, `to_int`, `to_string`, `guard`, `sanitize`, `is_class`, `defined`, `exists`, `stem`, `ext`).

### Sentencias (`Stmt`)
Construidas por Descenso Recursivo:
- Acciones de generación: `DirStmt`, `FileStmt`, `EmptyFileStmt`, `UseStmt`, `NextStepStmt`.
- Control de flujo y variables: `VarDeclStmt`, `ExprStmt`, `BlockStmt`, `IfStmt`, `ForStmt`.

### Raíz
- `GeneratorProgram`: contiene `sourcePath`, `GeneratorMetadata` (`@tplbg`) y `std::vector<StmtPtr> statements`.
