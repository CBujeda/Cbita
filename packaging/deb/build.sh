#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"
DIST_DIR="${REPO_ROOT}/dist"

if ! command -v dpkg-buildpackage >/dev/null 2>&1; then
    echo "Error: falta 'dpkg-buildpackage'. Instala: sudo apt install build-essential debhelper" >&2
    exit 1
fi

if ! command -v dh >/dev/null 2>&1; then
    echo "Error: falta 'debhelper' (comando dh). Instala: sudo apt install debhelper" >&2
    exit 1
fi

STAGE_DIR="$(mktemp -d "${TMPDIR:-/tmp}/cbita-deb.XXXXXX")"
trap 'rm -rf "${STAGE_DIR}"' EXIT

SRC_DIR="${STAGE_DIR}/src"
mkdir -p "${SRC_DIR}" "${DIST_DIR}"

echo "==> Preparando copia limpia en ${SRC_DIR}..."
tar -C "${REPO_ROOT}" \
    --exclude='./.git' \
    --exclude='./bin' \
    --exclude='./build' \
    --exclude='./dist' \
    --exclude='./debian' \
    -cf - . | tar -C "${SRC_DIR}" -xf -

cp -a "${SCRIPT_DIR}/debian" "${SRC_DIR}/debian"
chmod +x "${SRC_DIR}/debian/rules"

echo "==> Construyendo paquete .deb..."
(
    cd "${SRC_DIR}"
    dpkg-buildpackage -us -uc -b -jauto
)

cp -f "${STAGE_DIR}"/*.deb "${DIST_DIR}/"

echo ""
echo "==> Paquete(s) generado(s) en ${DIST_DIR}:"
ls -lh "${DIST_DIR}"/*.deb

if command -v lintian >/dev/null 2>&1; then
    echo ""
    echo "==> Ejecutando lintian..."
    lintian "${DIST_DIR}"/*.deb || true
else
    echo ""
    echo "Tip: instala 'lintian' (sudo apt install lintian) para validar el .deb."
fi
