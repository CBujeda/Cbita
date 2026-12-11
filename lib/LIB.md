# Librerías de Terceros / Third-Party Libraries

Este documento recoge las librerías externas incluidas o enlazadas por **Cbita**, junto con sus repositorios originales y licencias.  
This document lists the third-party libraries bundled or linked by **Cbita**, along with their original repositories and licenses.

---

## 1. CLI11 (incluida / bundled)

- **Versión / Version:** `2.7.2`
- **Archivos / Files:** `lib/libCLI11.a`, `include/CLI11.hpp`, `include/CLI/**`
- **Repositorio original / Original repository:** <https://github.com/CLIUtils/CLI11>
- **Licencia / License:** `BSD-3-Clause` (compatible con GNU GPLv3 / compatible with GNU GPLv3)
- **Uso en Cbita / Usage in Cbita:** Autocompletado CLI (`include/utils/cliCompletion.hpp`, `src/utils/cliCompletion.cpp`).

### Texto completo de la licencia / Full License Text (BSD-3-Clause)

```text
CLI11 2.7.2
Copyright (c) 2017-2026, University of Cincinnati, developed by Henry Schreiner
under NSF AWARD 1414736 and by the respective contributors.
All rights reserved.

Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this
   list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its contributors
   may be used to endorse or promote products derived from this software without
   specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR
ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

---

## 2. OpenSSL (dependencia opcional del sistema / optional system dependency)

- **Enlace / Linking:** Dinámico mediante `pkg-config` (`-lssl -lcrypto`), no se incluye código fuente ni binarios en este repositorio. / Dynamically linked via `pkg-config` (`-lssl -lcrypto`); no source or binaries are bundled in this repository.
- **Repositorio original / Original repository:** <https://github.com/openssl/openssl>
- **Sitio oficial / Official website:** <https://www.openssl.org/>
- **Licencia / License:** `Apache-2.0` (OpenSSL 3.x, compatible con GNU GPLv3 / compatible with GNU GPLv3)
- **Uso en Cbita / Usage in Cbita:** Soporte HTTPS opcional en `mininet_b` (`MININET_B_HAS_OPENSSL`).
