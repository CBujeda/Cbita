# Fase 4: Runtime y Evaluador (`generator_engine/runtime/`)

Ejecuta el AST construido por el parser interactuando con `template_engine` (`.tplb`) y `fs_helper`.

## Componentes

- **[value.hpp](value.hpp) / [value.cpp](value.cpp)**: tipo `Value` sobre `std::variant<int64_t, bool, std::string>` con conversiones seguras y coerción para declaraciones `int`, `bool` y `string`.
- **[environment.hpp](environment.hpp) / [environment.cpp](environment.cpp)**: tabla de símbolos con cadena de padres (`parent_`) para ámbitos léxicos independientes en bloques `{ ... }`, bucles `for` y llamadas `use`.
- **[evaluator.hpp](evaluator.hpp) / [evaluator.cpp](evaluator.cpp)**:
  - Evalúa expresiones con cortocircuito en `&&` y `||`.
  - Aplica interpolación `{{VAR}}` en cadenas declarativas usando `template_engine/template_renderer`.
  - Protege la ejecución contra bucles infinitos (`maxLoopIterations = 10000`) y contra ciclos en composición `use` (`activeStack_` + `maxUseDepth = 16`).
  - Expone funciones helper puras: `defined`, `lower`, `upper`, `to_int`, `to_string`, `guard`, `sanitize`, `is_class`, `stem`, `ext`, `exists`.
