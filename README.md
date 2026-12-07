# Cbita

Suit de herramientas CLI y TUI.

---

## Compilación y configuración rápida

```bash
make            # Compila utilidades, todas las apps en bin/ y sincroniza assets (.tplb / .tplbg)
make test       # Compila y ejecuta los tests (CbitUI + motor de generadores .tplbg)
./bin/cb config # Configura de forma segura PATH y autocompletado en ~/.bashrc, ~/.zshrc, etc.
```

> Si actualizas únicamente archivos `.tplb` o `.tplbg`, `make gen` sincroniza solo los assets modificados en `bin/assets/gen/` sin recompilar el binario C++.

---

## Aplicaciones incluidas (`src/apps/`)

| Binario | Descripción |
| --- | --- |
| `cb` | Configurador del entorno (`cb config` con interfaz CbitUI, `cb status`, `cb config --apply`, `cb config --remove`). |
| `gen` | Motor de plantillas `.tplb` y generadores `.tplbg` para archivos, Makefiles y proyectos completos. |
| `game` | Minijuegos en terminal (`marcianos`, `wordle`). |
| `ayuda` | Tabla de comandos y listado de ejecutables en `bin/` (`ayuda list`). |

---

Documentación de gen en [src/apps/gen/assets/README.md](src/apps/gen/assets/README.md).