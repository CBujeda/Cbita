# `gen` CLI Usage Reference

`gen` (packaged as `cbita-gen`) dynamically discovers all commands, file shortcuts, and project generators from `.tplbg` files at runtime. Always run discovery before assuming which generators exist in the current environment.

## Discovery & Info Commands

| Command | Aliases | Purpose |
| --- | --- | --- |
| `gen generators` | `gen list` | List all detected `.tplbg` generators and print the active `Directorio:` path. |
| `gen templates` | — | List all detected `.tplb` templates and print the active `Directorio:` path. |
| `gen help` | `-h`, `--help` | Show dynamic CLI help grouped by category and detected projects. |
| `gen --version` | `-v` | Show version, authorship, and GPLv3+ license notice. |

## Generating Individual Files

### Direct filename shortcut (recommended)
Pass a filename or exact build file name directly; `gen` matches it against `ext=` fields in `kind=file` generators:

```bash
gen main.cpp
gen Persona.hpp
gen Makefile
gen .gitignore
gen file app.py util.js       # Explicit form for one or more filenames
```

### Dynamic subcommands (`gen <cmd> <args...>`)
Common built-in generators (confirm exact list with `gen generators`):

| Command | Aliases | Typical output |
| --- | --- | --- |
| `gen c <file...>` | — | `.c` source (`main.c` gets `main()`; others get module template) |
| `gen h <file...>` | — | `.h` header with include guards and `extern "C"` |
| `gen cpp <file...>` | `c++`, `cc` | `.cpp` source (`main.cpp`, PascalCase class, or module) |
| `gen hpp <file...>` | — | `.hpp` C++ header |
| `gen class <Name...>` | `clase` | Paired `<Name>.hpp` and `<Name>.cpp` |
| `gen java <file...>` | — | `.java` source |
| `gen py <file...>` | — | `.py` Python file |
| `gen sh <file...>` | — | `.sh` Bash script |
| `gen html <file...>` / `css` / `js` | — | Web assets |
| `gen md <file...>` | — | Markdown document |
| `gen Makefile [lang] [name]` | `makefile` | Project `Makefile` (`args=optional`; suggests `cpp,c,java`) |
| `gen gitignore [lang]` | — | Tailored `.gitignore` (`args=optional`; suggests `cpp,c,java,python,web`) |

If a generator sets `default_ext=.cpp`, omitting the extension works automatically (for example `gen cpp main` creates `main.cpp`).

## Generating Full Projects

```bash
gen project <lang[/variant]> [name] [extra_args...]
```

- Aliases for `project`: `proyect`, `proyecto`.
- Both `/` and `:` separators are accepted for variants (for example `cpp/ejercicios` or `cpp:ejercicios`).
- Generators with `variant=main` can be invoked by language name alone (for example `gen project cpp my_app`) or by alias (`gen project c++ my_app`).
- If `[name]` is omitted, `gen` scaffolds into `.` and uses the current directory name as `PROJECT_NAME`.
- Extra positional arguments after `[name]` are passed to the generator as `ARG_0`, `ARG_1`, ... (`ARG_COUNT`).

## Utilities & Shell Completions

| Command | Notes |
| --- | --- |
| `gen pass [length]` | Alias `password`. Random password, default `16`, clamped to `[4, 128]`. |
| `gen --completion bash\|zsh\|fish` | Prints a dynamic shell completion script reflecting current `.tplbg` generators. |

## Overwrite Safety

- Existing target files are **skipped** with `[OMIT]` by default.
- Pass `-f` or `--force` **only** when the user explicitly asks to overwrite existing files.

## Runtime Asset Overrides

Both environment variables override the entire root directory when set to an existing directory:

```bash
CBITA_GEN_TEMPLATES=/path/to/templates \
CBITA_GEN_GENERATORS=/path/to/generators \
gen generators
```

See [install-modes.md](./install-modes.md) for how overrides interact with system packages and source builds.
