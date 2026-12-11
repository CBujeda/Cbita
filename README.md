# Cbita

[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)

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

---

## Licencia y Autoría / License & Copyright

**Cbita** — Copyright © 2026 **Clara Bujeda Muñoz** y contribuidores / and contributors ([CONTRIBUTORS.md](CONTRIBUTORS.md))  
Creadora original / Original creator: **Clara Bujeda Muñoz**  
Proyecto original / Original project: <https://github.com/CBujeda/Cbita>

### Español
Este proyecto es software libre licenciado bajo la **GNU General Public License v3.0 (GPLv3)**.  
Puedes usar, estudiar, compartir y modificar este código siempre que:
- Mantengas la licencia **GPLv3** en cualquier redistribución o trabajo derivado (no puede cerrarse como software propietario).
- Conserves intactos los avisos de copyright de **Clara Bujeda Muñoz** (y los contribuidores listados en [CONTRIBUTORS.md](CONTRIBUTORS.md)), el archivo [NOTICE](NOTICE) y la referencia al proyecto original ([github.com/CBujeda/Cbita](https://github.com/CBujeda/Cbita)).
- Indiques de forma visible cualquier modificación realizada y su fecha.

Consulta los archivos [LICENSE](LICENSE), [NOTICE](NOTICE), [CONTRIBUTORS.md](CONTRIBUTORS.md), [lib/LIB.md](lib/LIB.md), [CONTRIBUTING.md](CONTRIBUTING.md) y [SECURITY.md](SECURITY.md) para ver el detalle completo.

### English
This project is free software licensed under the **GNU General Public License v3.0 (GPLv3)**.  
You may use, study, share, and modify this code provided that you:
- Keep any redistribution or derivative work under the **GPLv3** license (it cannot be closed or turned into proprietary software).
- Preserve the copyright notices of **Clara Bujeda Muñoz** (and the contributors listed in [CONTRIBUTORS.md](CONTRIBUTORS.md)), the [NOTICE](NOTICE) file, and a clear attribution to the original project ([github.com/CBujeda/Cbita](https://github.com/CBujeda/Cbita)).
- Clearly mark any modified versions with a prominent notice and date of modification.

See the [LICENSE](LICENSE), [NOTICE](NOTICE), [CONTRIBUTORS.md](CONTRIBUTORS.md), [lib/LIB.md](lib/LIB.md), [CONTRIBUTING.md](CONTRIBUTING.md), and [SECURITY.md](SECURITY.md) files for full details.
