---
name: cbita-gen
description: >-
  Use this skill when the user wants to scaffold files, Makefiles, .gitignore files, or full
  projects with Cbita's `gen` CLI, or when creating, modifying, debugging, or testing `.tplb`
  templates and `.tplbg` generators. Automatically detects whether `gen` is installed as a
  system package (`cbita-gen`), manual system install, raw source build (`bin/gen`), or via
  `CBITA_GEN_*` environment overrides.
---

# Cbita `gen` Skill

`gen` (packaged as `cbita-gen`) is a dynamic template and project scaffolding engine driven by `.tplb` (file content) and `.tplbg` (structure and logic) files. Because `gen` discovers all commands at runtime, always inspect the active environment before running or authoring anything.

## Step 1 — Detect the `gen` Environment

Run the bundled detector script first (pass the target working directory if different from `$PWD`):

```bash
bash ./scripts/detect_gen.sh
```

Read its `KEY=VALUE` output:

| Key | Meaning |
| --- | --- |
| `GEN_MODE` | `deb-package`, `system-manual`, `raw-build`, `env-override`, `repo-unbuilt`, or `not-installed`. |
| `GEN_BIN` | Exact executable to invoke (`gen` or `<repo>/bin/gen`). |
| `TEMPLATES_DIR` / `GENERATORS_DIR` | Live asset roots parsed from `gen templates` and `gen generators`. |
| `ASSETS_WRITABLE` | `yes` if the authoring root can be edited directly without root/package conflicts. |
| `REPO_ROOT` | Nearest ancestor Cbita repo root, if working inside the source repository. |
| `WARNINGS` | Duplicate binary notices, invalid env overrides, or system-vs-repo mismatches. |

Always surface relevant `WARNINGS` to the user before editing assets or running commands.

## Workflow A — Use `gen` to Scaffold Files & Projects

1. **Discover available generators dynamically** (do not assume fixed commands):
   ```bash
   "$GEN_BIN" generators
   ```
   Optionally run `"$GEN_BIN" templates` to inspect available `.tplb` templates.
2. **Choose the most direct invocation** (see [cli-usage.md](./references/cli-usage.md)):
   - Direct filename shortcut: `"$GEN_BIN" main.cpp`, `"$GEN_BIN" Persona.hpp`, `"$GEN_BIN" Makefile`, `"$GEN_BIN" .gitignore`
   - Explicit file command: `"$GEN_BIN" class Motor`, `"$GEN_BIN" cpp src/app.cpp`, `"$GEN_BIN" file a.py b.js`
   - Project scaffolding: `"$GEN_BIN" project <lang[/variant]> [name] [extra_args...]` (aliases: `proyect`, `proyecto`)
3. **Overwrite safety**: existing files are skipped with `[OMIT]`. **Never** pass `-f` / `--force` unless the user explicitly asks to overwrite existing files.
4. **Verify output**: confirm created paths and ensure no unintended `{{PLACEHOLDER}}` markers remain.

## Workflow B — Create or Update `.tplb` Templates & `.tplbg` Generators

Before writing assets, read the relevant compact specs:
- Template format (`.tplb`): [tplb-spec.md](./references/tplb-spec.md)
- Generator format (`.tplbg`, `[run]`, helpers, auto variables): [tplbg-spec.md](./references/tplbg-spec.md)
- Installation modes & resolution priority: [install-modes.md](./references/install-modes.md)
- Starter examples:
  - Simple file: [json.tplb](./examples/simple-file/json.tplb), [json.tplbg](./examples/simple-file/json.tplbg)
  - Basic project: [cargo.tplb](./examples/basic-project/cargo.tplb), [main.tplbg](./examples/basic-project/main.tplbg)
  - Dynamic `[run]` loop: [exercises.tplbg](./examples/dynamic-run/exercises.tplbg)

### Branch Strictly by `GEN_MODE`

- **`raw-build`**:
  - Edit **only** under `$REPO_ROOT/src/apps/gen/assets/{templates,generators}/` (never edit only `bin/assets/gen/`, which is overwritten/cleaned by `make`).
  - Sync assets without recompiling C++: `make -C "$REPO_ROOT" gen-assets` (or `make -C "$REPO_ROOT" gen`).
  - Run `make -C "$REPO_ROOT" test-gen` after verifying.
- **`deb-package` or `system-manual` (outside Cbita repo)**:
  - **Never** edit `/usr/share/cbita-gen/` or `/usr/local/share/cbita-gen/` (read-only and wiped on upgrades).
  - Create a user workspace (e.g. `~/.local/share/cbita-gen/{templates,generators}` or a project folder).
  - Remember that `CBITA_GEN_TEMPLATES` and `CBITA_GEN_GENERATORS` **replace** the entire root — if reusing built-in templates/generators via `use(...)`, copy the base directories from `$TEMPLATES_DIR` / `$GENERATORS_DIR` first.
  - Test with `CBITA_GEN_TEMPLATES=... CBITA_GEN_GENERATORS=... "$GEN_BIN" ...` and offer to persist those exports only if the user wants them globally.
- **`deb-package` or `system-manual` (inside `REPO_ROOT`)**:
  - Note the warning: plain `gen` reads system assets, not `$REPO_ROOT/src/apps/gen/assets/`.
  - Edit source assets under `$REPO_ROOT/src/apps/gen/assets/` and test with `CBITA_GEN_TEMPLATES="$REPO_ROOT/src/apps/gen/assets/templates" CBITA_GEN_GENERATORS="$REPO_ROOT/src/apps/gen/assets/generators" "$GEN_BIN" ...`, or compile local `./bin/gen` via `make -C "$REPO_ROOT" gen`.
- **`env-override`**:
  - Author inside the active overridden directories (if `ASSETS_WRITABLE=yes`) and run `"$GEN_BIN"` directly.
- **`repo-unbuilt`**:
  - Run `make -C "$REPO_ROOT" gen`, then re-run `./scripts/detect_gen.sh`.
- **`not-installed`**:
  - Stop and show the user how to install `cbita-gen` via APT or build from source (see [install-modes.md](./references/install-modes.md)).

### Mandatory Verification Checklist

Before declaring any new or modified `.tplb`/`.tplbg` done:
1. Line 1 (or first non-empty/non-comment line for `.tplbg`) starts with `@tplb` or `@tplbg`.
2. **No `;` inside `desc=`** or any other header value (use `,`).
3. Any `Makefile` template preserves **literal tab characters (`\t`)** on recipe lines.
4. In `[run]`, every statement ends with `;`, optional variables are guarded with `defined("VAR")`, and `use(...)` calls form no cycles.
5. Both `"$GEN_BIN" templates` and `"$GEN_BIN" generators` list the new IDs (with active env overrides if applicable).
6. Smoke-test generation inside a temporary directory (e.g. `mktemp -d /tmp/gen-verify.XXXXXX`), inspect created files for leftover `{{...}}`, and delete the temporary directory.
7. In `raw-build` mode (or when editing `REPO_ROOT` assets), run `make -C "$REPO_ROOT" test-gen`.

## Using This Skill Across Multiple AI Agent Apps

This skill uses the standard `.agents/skills/<name>/SKILL.md` layout and neutral YAML frontmatter (`name`, `description`) so it scales cleanly alongside future Cbita skills (e.g., `cbita-cb`, `cbita-game`).

To expose it to other AI coding agents via symlinks (no file duplication):

```bash
bash ./scripts/link_skill.sh --dry-run --scope global --target all
bash ./scripts/link_skill.sh --scope project --project-dir /path/to/repo --target claude,cursor,agents
```
