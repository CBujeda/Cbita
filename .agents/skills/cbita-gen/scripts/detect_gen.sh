#!/usr/bin/env bash
# Detect how Cbita's `gen` CLI is installed and where it loads assets from.
set -euo pipefail

TARGET_INPUT="${1:-$PWD}"
if [[ -d "$TARGET_INPUT" ]]; then
    TARGET_DIR="$(cd "$TARGET_INPUT" && pwd -P)"
else
    TARGET_DIR="$(readlink -f "$TARGET_INPUT" 2>/dev/null || printf '%s' "$TARGET_INPUT")"
fi

strip_ansi() {
    sed -E $'s/\x1B\\[[0-9;]*[A-Za-z]//g'
}

extract_asset_dir() {
    local bin="$1"
    local subcmd="$2"
    local out
    out="$("$bin" "$subcmd" 2>/dev/null || true)"
    printf '%s\n' "$out" | strip_ansi | sed -nE 's/^Directorio:[[:space:]]*(.+)$/\1/p' | head -n 1
}

# 1. Walk upward to locate a Cbita source repository root
REPO_ROOT=""
cur="$TARGET_DIR"
while [[ -n "$cur" ]]; do
    if [[ -f "$cur/src/apps/gen/main.cpp" && -f "$cur/Makefile" ]]; then
        REPO_ROOT="$cur"
        break
    fi
    parent="$(dirname "$cur")"
    if [[ "$parent" == "$cur" ]]; then
        break
    fi
    cur="$parent"
done

# 2. Discover local build and PATH binaries
LOCAL_BIN=""
LOCAL_BIN_REAL=""
if [[ -n "$REPO_ROOT" && -x "$REPO_ROOT/bin/gen" ]]; then
    LOCAL_BIN="$REPO_ROOT/bin/gen"
    LOCAL_BIN_REAL="$(readlink -f "$LOCAL_BIN" 2>/dev/null || printf '%s' "$LOCAL_BIN")"
fi

PATH_BIN="$(command -v gen 2>/dev/null || true)"
PATH_BIN_REAL=""
if [[ -n "$PATH_BIN" ]]; then
    PATH_BIN_REAL="$(readlink -f "$PATH_BIN" 2>/dev/null || printf '%s' "$PATH_BIN")"
fi

# Prefer PATH binary (what plain `gen` invokes); fall back to local bin/gen
GEN_BIN=""
GEN_BIN_REAL=""
if [[ -n "$PATH_BIN" ]]; then
    GEN_BIN="$PATH_BIN"
    GEN_BIN_REAL="$PATH_BIN_REAL"
elif [[ -n "$LOCAL_BIN" ]]; then
    GEN_BIN="$LOCAL_BIN"
    GEN_BIN_REAL="$LOCAL_BIN_REAL"
fi

# 3. Inspect environment overrides
ENV_TEMPLATES="${CBITA_GEN_TEMPLATES:-}"
ENV_GENERATORS="${CBITA_GEN_GENERATORS:-}"
ENV_TPL_VALID=0
ENV_GEN_VALID=0
if [[ -n "$ENV_TEMPLATES" && -d "$ENV_TEMPLATES" ]]; then
    ENV_TPL_VALID=1
fi
if [[ -n "$ENV_GENERATORS" && -d "$ENV_GENERATORS" ]]; then
    ENV_GEN_VALID=1
fi

# 4. Query binary metadata and active asset directories
GEN_VERSION=""
TEMPLATES_DIR=""
GENERATORS_DIR=""
PKG_OWNER=""

if [[ -n "$GEN_BIN" ]]; then
    GEN_VERSION="$("$GEN_BIN" --version 2>/dev/null | strip_ansi | head -n 1 || true)"
    TEMPLATES_DIR="$(extract_asset_dir "$GEN_BIN" "templates")"
    GENERATORS_DIR="$(extract_asset_dir "$GEN_BIN" "generators")"

    if command -v dpkg-query >/dev/null 2>&1; then
        PKG_OWNER="$(dpkg-query -S "$GEN_BIN_REAL" 2>/dev/null | head -n 1 | cut -d: -f1 || true)"
    fi
fi

# 5. Classify installation mode in strict priority order
GEN_MODE=""
if [[ -z "$GEN_BIN" && -z "$REPO_ROOT" ]]; then
    GEN_MODE="not-installed"
elif [[ -z "$GEN_BIN" && -n "$REPO_ROOT" ]]; then
    GEN_MODE="repo-unbuilt"
elif [[ "$ENV_TPL_VALID" -eq 1 || "$ENV_GEN_VALID" -eq 1 ]]; then
    GEN_MODE="env-override"
elif [[ "$PKG_OWNER" == "cbita-gen" ]] || \
     [[ "$GEN_BIN_REAL" == "/usr/bin/gen" && "$GENERATORS_DIR" == /usr/share/cbita-gen* ]]; then
    GEN_MODE="deb-package"
elif [[ -n "$REPO_ROOT" && "$GEN_BIN_REAL" == "$REPO_ROOT/bin/"* ]] || \
     [[ "$GENERATORS_DIR" == */assets/gen/generators ]] || \
     [[ "$GENERATORS_DIR" == */src/apps/gen/assets/generators ]]; then
    GEN_MODE="raw-build"
else
    GEN_MODE="system-manual"
fi

# 6. Determine whether authoring locations are writable
ASSETS_WRITABLE="no"
if [[ "$GEN_MODE" == "raw-build" ]]; then
    if [[ -n "$REPO_ROOT" && -w "$REPO_ROOT/src/apps/gen/assets" ]]; then
        ASSETS_WRITABLE="yes"
    elif [[ -n "$TEMPLATES_DIR" && -n "$GENERATORS_DIR" && -w "$TEMPLATES_DIR" && -w "$GENERATORS_DIR" ]]; then
        ASSETS_WRITABLE="yes"
    fi
elif [[ -n "$GEN_BIN" ]]; then
    if [[ -n "$TEMPLATES_DIR" && -n "$GENERATORS_DIR" && -w "$TEMPLATES_DIR" && -w "$GENERATORS_DIR" ]]; then
        ASSETS_WRITABLE="yes"
    fi
fi

# 7. Collect actionable warnings
warning_items=()
if [[ -n "$PATH_BIN_REAL" && -n "$LOCAL_BIN_REAL" && "$PATH_BIN_REAL" != "$LOCAL_BIN_REAL" ]]; then
    warning_items+=("Both PATH gen ($PATH_BIN_REAL) and local build ($LOCAL_BIN_REAL) exist; active is $PATH_BIN. Check with 'cb pkg local status'.")
fi
if [[ ( "$GEN_MODE" == "deb-package" || "$GEN_MODE" == "system-manual" ) && -n "$REPO_ROOT" ]]; then
    warning_items+=("gen reads system assets ($GENERATORS_DIR), not repo source ($REPO_ROOT/src/apps/gen/assets/).")
fi
if [[ -n "$ENV_TEMPLATES" && "$ENV_TPL_VALID" -eq 0 ]]; then
    warning_items+=("CBITA_GEN_TEMPLATES is set to an invalid directory ($ENV_TEMPLATES); gen ignores it and falls back.")
fi
if [[ -n "$ENV_GENERATORS" && "$ENV_GEN_VALID" -eq 0 ]]; then
    warning_items+=("CBITA_GEN_GENERATORS is set to an invalid directory ($ENV_GENERATORS); gen ignores it and falls back.")
fi

WARNINGS=""
for item in "${warning_items[@]}"; do
    if [[ -z "$WARNINGS" ]]; then
        WARNINGS="$item"
    else
        WARNINGS="$WARNINGS | $item"
    fi
done

printf 'GEN_MODE=%s\n' "$GEN_MODE"
printf 'GEN_BIN=%s\n' "$GEN_BIN"
printf 'GEN_BIN_REAL=%s\n' "$GEN_BIN_REAL"
printf 'GEN_VERSION=%s\n' "$GEN_VERSION"
printf 'PKG_OWNER=%s\n' "$PKG_OWNER"
printf 'TEMPLATES_DIR=%s\n' "$TEMPLATES_DIR"
printf 'GENERATORS_DIR=%s\n' "$GENERATORS_DIR"
printf 'ASSETS_WRITABLE=%s\n' "$ASSETS_WRITABLE"
printf 'REPO_ROOT=%s\n' "$REPO_ROOT"
printf 'LOCAL_BIN=%s\n' "$LOCAL_BIN"
printf 'ENV_TEMPLATES=%s\n' "$ENV_TEMPLATES"
printf 'ENV_GENERATORS=%s\n' "$ENV_GENERATORS"
printf 'WARNINGS=%s\n' "$WARNINGS"
