# `gen` Installation Modes & Asset Resolution

## Exact Asset Resolution Priority

Both `template_loader.cpp` and `generator_loader.cpp` resolve their root directory in this exact order:

1. **Environment variables** (if set and directory exists):
   - `CBITA_GEN_TEMPLATES`
   - `CBITA_GEN_GENERATORS`
   - **Important:** each env var **replaces** the entire root directory. It does **not** merge with or overlay `/usr/share/cbita-gen/`.
2. **Beside the binary**: `<exeDir>/assets/gen/{templates,generators}` (typical `bin/assets/gen/` raw build).
3. **Repo dev fallback**: `<exeDir>/../src/apps/gen/assets/{templates,generators}`.
4. **Compile-time data dir**: `CBITA_GEN_DATADIR/{templates,generators}` (e.g. `/usr/share/cbita-gen/` in `.deb`, `/usr/local/share/cbita-gen/` in `make install-gen`).
5. **Prefix share fallback**: `<exeDir>/../share/cbita-gen/{templates,generators}`.

Always trust `TEMPLATES_DIR` and `GENERATORS_DIR` reported by `scripts/detect_gen.sh` (which reads the live `Directorio:` output of `gen`).

## Authoring Playbook by `GEN_MODE`

### `raw-build` (local compiled `./bin/gen`)
- **Where to edit:** `<REPO_ROOT>/src/apps/gen/assets/templates/` and `<REPO_ROOT>/src/apps/gen/assets/generators/`.
- **Never** edit only `bin/assets/gen/` — it is overwritten/deleted by `make` and `make clean`.
- **Sync without recompiling C++:**
  ```bash
  make -C "$REPO_ROOT" gen-assets    # or: make -C "$REPO_ROOT" gen
  ```
- **Verify:**
  ```bash
  "$GEN_BIN" templates
  "$GEN_BIN" generators
  make -C "$REPO_ROOT" test-gen
  ```

### `deb-package` or `system-manual` (outside Cbita repo)
- **Never** edit `/usr/share/cbita-gen/` or `/usr/local/share/cbita-gen/` — they are read-only and overwritten by package upgrades (`apt upgrade`).
- Create a user-owned workspace, for example `~/.local/share/cbita-gen/{templates,generators}` (or a folder inside the user's project).
- **If the new generator reuses official templates/generators via `use(...)` or `file(...)`**, seed the user workspace with a copy of the system defaults first (because env overrides replace the root instead of merging):
  ```bash
  mkdir -p ~/.local/share/cbita-gen
  cp -a /usr/share/cbita-gen/templates  ~/.local/share/cbita-gen/
  cp -a /usr/share/cbita-gen/generators ~/.local/share/cbita-gen/
  ```
- Add the new `.tplb` / `.tplbg` files inside that user workspace.
- Run and verify with explicit env vars:
  ```bash
  CBITA_GEN_TEMPLATES="$HOME/.local/share/cbita-gen/templates" \
  CBITA_GEN_GENERATORS="$HOME/.local/share/cbita-gen/generators" \
  gen generators
  ```
- Offer the user the option to export `CBITA_GEN_TEMPLATES` and `CBITA_GEN_GENERATORS` in `~/.bashrc` or `~/.zshrc` if they want the custom assets permanently active (do not modify shell profiles without asking).

### `deb-package` or `system-manual` **while inside a Cbita `REPO_ROOT`**
- Watch for the warning from `detect_gen.sh`: plain `gen` is reading `/usr/share/cbita-gen/`, **not** `$REPO_ROOT/src/apps/gen/assets/`.
- Decide with the user whether they want to:
  - **Edit repo source assets** under `$REPO_ROOT/src/apps/gen/assets/`, and test them immediately against installed `/usr/bin/gen`:
    ```bash
    CBITA_GEN_TEMPLATES="$REPO_ROOT/src/apps/gen/assets/templates" \
    CBITA_GEN_GENERATORS="$REPO_ROOT/src/apps/gen/assets/generators" \
    gen generators
    ```
  - Or build the local binary with `make -C "$REPO_ROOT" gen` and run `"$REPO_ROOT/bin/gen"`.
  - Check/clean duplicate local binaries using `cb pkg local status` / `cb pkg local clean`.

### `env-override`
- `CBITA_GEN_TEMPLATES` and/or `CBITA_GEN_GENERATORS` are already pointing to valid directories.
- Edit inside those active directories if `ASSETS_WRITABLE=yes`, and verify directly with `"$GEN_BIN" templates` and `"$GEN_BIN" generators`.
- If only one of the two env vars is set, note that the other still resolves via normal priority rules.

### `repo-unbuilt`
- You are inside a Cbita repository, but neither `gen` in `PATH` nor `bin/gen` exists.
- Build it with:
  ```bash
  make -C "$REPO_ROOT" gen
  ```
- Then re-run `scripts/detect_gen.sh`.

### `not-installed`
- Inform the user that `gen` is not installed and present both official installation options:
  - **APT (Ubuntu/Debian):**
    ```bash
    curl -fsSL https://cbujeda.github.io/Cbita/cbita.asc | sudo gpg --dearmor -o /etc/apt/keyrings/cbita.gpg
    echo "deb [signed-by=/etc/apt/keyrings/cbita.gpg] https://cbujeda.github.io/Cbita ./" | sudo tee /etc/apt/sources.list.d/cbita.list
    sudo apt update && sudo apt install cbita-gen
    ```
  - **From source:**
    ```bash
    git clone https://github.com/CBujeda/Cbita.git && cd Cbita && make && ./bin/cb config
    ```
