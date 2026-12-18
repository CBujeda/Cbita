# Guía de empaquetado y publicación de Cbita

Manual rápido para compilar paquetes, gestionar versiones, publicar nuevas releases de `cbita-gen` y añadir futuras apps o sistemas.

---

## 1. Estructura de empaquetado

```text
Cbita/
├── .github/workflows/
│   └── release-deb.yml            # CI: compila, firma y publica en Releases + gh-pages
├── dist/                          # (ignorado en git) paquetes .deb generados en local
└── packaging/
    ├── README.md                  # Este manual
    ├── common/                    # Compartido entre sistemas Unix (deb, rpm, arch...)
    │   ├── completions/           # gen.bash, _gen, gen.fish
    │   └── man/                   # gen.1
    └── deb/
        ├── build.sh               # Compila en /tmp, deja el .deb en dist/ y ejecuta lintian
        └── debian/                # control, rules, changelog, copyright, source/format
```

> **Nota:** `packaging/deb/debian/` vive dentro de `packaging/` para no ensuciar la raíz del repositorio. Al ejecutar `make deb-gen` (o `./packaging/deb/build.sh`), el script copia el proyecto a `/tmp`, coloca `debian/` en su raíz temporal y guarda el resultado final en `dist/`.

---

## 2. Cómo funcionan las versiones

En Cbita conviven **tres niveles de versión**. Mantenerlos claros evita errores con `apt`:

| Nivel | Dónde se guarda | Ejemplo | Cuándo subirlo |
| --- | --- | --- | --- |
| **Versión general del repo** | `app.ver` (`version = ...`) | `0.0.1 : 06` | Cada hito o cambio relevante del proyecto completo. |
| **Versión de la app** *(upstream)* | `src/apps/<app>/main.cpp` y `app.ver` (`# Commands`) | `1.2.0` | Cuando cambia el código o las plantillas de esa app. |
| **Versión del paquete Debian** | `packaging/deb/debian/changelog` | `1.2.0-1` | Cada vez que publicas un `.deb` nuevo. |

### Regla de versionado semántico (*SemVer*: `MAJOR.MINOR.PATCH`)
- **`PATCH` (`1.2.0` → `1.2.1`):** correcciones de errores, ajustes de plantillas o mejoras pequeñas sin romper nada.
- **`MINOR` (`1.2.0` → `1.3.0`):** nuevas funciones, comandos o plantillas compatibles hacia atrás.
- **`MAJOR` (`1.2.0` → `2.0.0`):** cambios grandes o incompatibles con versiones anteriores.

### Formato de la versión Debian (`<upstream>-<revisión>`)
- **`1.2.0-1` → `1.2.0-2`:** sube solo el número tras el guion si **no** cambió el código de `gen`, pero corregiste algo del empaquetado (por ejemplo `control`, `man`, autocompletado o permisos).
- **`1.2.0-2` → `1.2.1-1`:** cuando sube la versión de `gen`, la revisión Debian vuelve a `-1`.
- **Regla de oro:** `apt upgrade` solo actualiza si la versión nueva es **estrictamente mayor** que la instalada. No reutilices la misma versión en dos publicaciones distintas.

### Tags de Git
El workflow se dispara automáticamente al subir un tag con prefijo **`gen-v`**:
- Ejemplo: `gen-v1.2.0`, `gen-v1.2.1`, `gen-v1.3.0`.

---

## 3. Publicar una nueva versión de `cbita-gen`

### Paso 1 — Actualiza el código y las versiones
1. Haz los cambios en `gen` (código, `.tplb`, `.tplbg`, etc.).
2. Actualiza la versión en `src/apps/gen/main.cpp` (línea `printVersionNotice("gen", "...")`).
3. Actualiza `app.ver` (versión de `gen`, versión general y entrada en `# History`).

### Paso 2 — Añade la entrada en `packaging/deb/debian/changelog`
Añade un bloque nuevo **al principio** del archivo respetando exactamente el formato y los espacios:

```text
cbita-gen (1.2.1-1) unstable; urgency=medium

  * Descripción breve del cambio 1.
  * Descripción breve del cambio 2.

 -- Clara Bujeda Muñoz <clarabujedamunoz@gmail.com>  Fri, 18 Dec 2026 14:00:00 +0100
```

> **Consejo para la fecha:** obtén la fecha exacta en formato RFC 2822 con `date -R`.  
> Si tienes instalado `devscripts`, también puedes usar:
> ```bash
> dch -c packaging/deb/debian/changelog -v 1.2.1-1 "Descripción del cambio"
> ```

### Paso 3 — Prueba en local (opcional pero recomendado)
```bash
make deb-gen
sudo apt install ./dist/cbita-gen_1.2.1-1_amd64.deb
gen --version
```
Comprueba que `lintian` no reporta errores (`E:`). El aviso `W: cbita-gen: initial-upload-closes-no-bugs` es normal mientras no se envíe a Debian oficial.

### Paso 4 — Sube el commit y el tag
```bash
git add .
git commit -m "release(gen): v1.2.1"
git push origin main
git tag gen-v1.2.1
git push origin gen-v1.2.1
```

### Paso 5 — Verifica la publicación
En GitHub → pestaña **Actions**, verás ejecutarse **Release cbita-gen (.deb)**. Automáticamente:
1. Compila en `ubuntu-22.04` (para compatibilidad con Ubuntu 22.04, 24.04, 26.04 y Debian 12/13).
2. Crea el **GitHub Release** con el `.deb` adjunto.
3. Añade el `.deb` a `pool/` en la rama `gh-pages` (conservando los paquetes previos).
4. Regenera `Packages`, `Packages.gz`, `Release` y firma `Release.gpg` e `InRelease` con GPG.

Los usuarios recibirán la actualización con:
```bash
sudo apt update && sudo apt upgrade
```

*(También puedes lanzar el workflow manualmente desde **Actions → Release cbita-gen (.deb) → Run workflow** si quieres regenerar el repositorio sin crear un tag nuevo.)*

---

## 4. Cómo añadir otra app (ej. `game`, `ayuda` o `cb`)

El repositorio APT en `gh-pages` (`pool/`) **puede alojar todos los paquetes de Cbita a la vez** (`cbita-gen`, `cbita-game`, `cbita-ayuda`, `cbita`). Los usuarios solo añaden el repositorio una vez y luego instalan lo que quieran.

### Antes de empaquetar una app nueva
1. **Rutas de assets de solo lectura:** igual que en `gen`, la app debe buscar sus recursos en `/usr/share/cbita-<app>/` (o `<exeDir>/../share/cbita-<app>/`) además de `bin/assets/` para desarrollo local.
2. **Archivos de escritura / datos de usuario:** `/usr/share/` es de **solo lectura** sin `root`. Si la app guarda partidas, configuración o historial (como `game` con Wordle: `history_es.tsv`, `stats_es.cfg`), debe guardarlos en `~/.local/share/cbita/<app>/` o `~/.config/cbita/<app>/` (respetando `XDG_DATA_HOME` / `XDG_CONFIG_HOME`).
3. **Dependencias:** evita depender de binarios precompilados como `lib/libCLI11.a`. Si la app necesita OpenSSL (como `cb` con `mininet_b`), añade `libssl-dev, pkg-config` en `Build-Depends` de `debian/control` y pasa `USE_OPENSSL=auto` en `rules`.

### Dos formas de añadirla
- **Paquetes independientes (recomendado si cada app tiene su propia versión):**
  1. Crea `packaging/deb/<app>/` con su propio `debian/` (por ejemplo `cbita-game`, con su `changelog` independiente) y su `build.sh` (o parametriza `packaging/deb/build.sh` para aceptar el nombre de la app).
  2. Añade `install-<app>` y `uninstall-<app>` en el `Makefile`.
  3. Añade su autocompletado y página `man` en `packaging/common/`.
  4. Crea un workflow `.github/workflows/release-game.yml` (o amplia el existente) que se dispare con tags `game-v*`. Al clonar `gh-pages` y copiar en `pool/`, convivirá automáticamente con `cbita-gen`.
- **Metapaquete `cbita` (opcional en el futuro):**
  Un paquete vacío `Architecture: all` con `Depends: cbita-gen, cbita-game, cbita-ayuda` para que `sudo apt install cbita` instale toda la suite de golpe.

---

## 5. Cómo añadir otro sistema (RPM, Arch, Windows...)

1. Crea una carpeta nueva en `packaging/<sistema>/` (por ejemplo `packaging/rpm/`, `packaging/arch/`, `packaging/windows/`).
2. Reutiliza `packaging/common/` (autocompletados y páginas `man`) y los targets `make install-gen PREFIX=... DESTDIR=...` del `Makefile`.
3. Añade un script `build.sh` (o `build.ps1`) dentro de esa carpeta que compile en un directorio temporal y deje el resultado en `dist/`.
4. Añade un atajo de una línea en el `Makefile` (p. ej. `rpm-gen:`).

---

## 6. Mantenimiento y uso diario

### Comandos de instalación para usuarios

Formato clásico (`.list`):
```bash
curl -fsSL https://cbujeda.github.io/Cbita/cbita.asc | sudo gpg --dearmor -o /etc/apt/keyrings/cbita.gpg
echo "deb [signed-by=/etc/apt/keyrings/cbita.gpg] https://cbujeda.github.io/Cbita ./" | sudo tee /etc/apt/sources.list.d/cbita.list
sudo apt update
sudo apt install cbita-gen
```

Formato moderno DEB822 (`.sources`, recomendado en Ubuntu 24.04+ y Debian 12+):
```bash
curl -fsSL https://cbujeda.github.io/Cbita/cbita.asc | sudo gpg --dearmor -o /etc/apt/keyrings/cbita.gpg
cat << 'EOF' | sudo tee /etc/apt/sources.list.d/cbita.sources > /dev/null
Types: deb
URIs: https://cbujeda.github.io/Cbita
Suites: ./
Signed-By: /etc/apt/keyrings/cbita.gpg
EOF
sudo apt update
sudo apt install cbita-gen
```

### Evitar conflictos entre `bin/` local y el paquete instalado
```bash
cb pkg local status        # Lista apps locales y detecta duplicados en el sistema
cb pkg local clean         # Elimina de bin/ las apps de Cbita ya instaladas (con confirmación)
```
Opciones útiles de `clean`: `--dry-run` (vista previa), `--yes` (sin confirmación), `--with-assets` (borra también `bin/assets/<app>`).

### Renovar la clave GPG cuando caduque (cada 2 años)
Si la clave del repositorio está cerca de caducar:
1. Busca su fingerprint en tu PC: `gpg --list-secret-keys --keyid-format=long`.
2. Extiende la caducidad 2 años más:
   ```bash
   gpg --quick-set-expire <FINGERPRINT> 2y
   ```
3. Exporta de nuevo la clave privada completa (`BEGIN` a `END`) y actualiza el secreto `GPG_PRIVATE_KEY` en GitHub (**Settings → Secrets and variables → Actions**).
4. Ejecuta manualmente **Release cbita-gen (.deb) → Run workflow** para republicar `cbita.asc` y refirmar `InRelease`.

### Problemas frecuentes
- **El autocompletado no aparece en Zsh tras instalar el `.deb`:** borra la caché de `compinit` y recarga la shell:
  ```bash
  rm -f ~/.zcompdump* && exec zsh
  ```
- **Me equivoqué en un tag antes de que saliera bien el release:**
  ```bash
  git tag -d gen-v1.2.1
  git push origin :refs/tags/gen-v1.2.1
  ```
  Corrige el problema, haz commit y vuelve a crear el tag.
- **Limpiar paquetes antiguos de `dist/` en local:**
  ```bash
  make deb-clean
  ```
