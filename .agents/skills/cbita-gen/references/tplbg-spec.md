# `.tplbg` Generator Format Specification

A `.tplbg` file defines **how, where, and under what conditions** directories and files are generated. It supports declarative sections (`[dirs]`, `[files]`, `[use]`, `[next_steps]`) and an imperative C++-like `[run]` section. Both styles may be combined in the same file.

## 1. Metadata Header (`@tplbg`)

The first non-empty, non-comment (`#`) line must start with `@tplbg` followed by `;`-separated `key=value` pairs. Never put `;` inside `desc` (use `,` instead).

```ini
@tplbg id=cpp/file; kind=file; cmd=cpp; aliases=c++,cc; ext=.cpp,.cc,.cxx; default_ext=.cpp; desc=Generate C++ source file
```

| Field | Applies to | Description |
| --- | --- | --- |
| `id` | All | Unique ID (e.g. `cpp/main`). Defaults to relative path without `.tplbg`. |
| `kind` | All | `project` (default) or `file`. |
| `lang` | `project` | Project language (defaults to first path segment of `id`). |
| `variant` | `project` | Variant name. `main` enables `gen project <lang>`; others use `gen project <lang>/<variant>`. |
| `cmd` | `file` | Top-level CLI subcommand exposed by `gen` (e.g. `cpp`, `class`, `Makefile`). |
| `aliases` | All | Comma-separated alternative names (`c++,cc`, `py`, `clase`). |
| `ext` | `file` | Comma-separated extensions (`.cpp,.cc`) or exact filenames (`Makefile`, `.gitignore`) enabling `gen <file.ext>` and `gen file <file.ext>`. |
| `default_ext` | `file` | Extension appended automatically when omitted by the user (e.g. `.cpp`). |
| `args` | `file` | `files` (default: requires >=1 target, runs once per arg) or `optional` (0+ args, runs once with `ARG_0..`). |
| `suggestions` | `file` | Comma-separated completion/help hints (e.g. `cpp,c,java`). |
| `desc` | All | Description shown in `gen help`, `gen generators`, and completions. |

## 2. Declarative Sections

In declarative sections, empty lines and lines starting with `#` or `//` are ignored. `{{VAR}}` interpolation works on all lines.

- **`[dirs]`**: One relative directory per line; created recursively.
- **`[files]`**: `dest_path <- template_id [VAR1=val1 VAR2="value with spaces"]`. Use `@empty` instead of `template_id` to create an empty file (e.g. `.gitkeep`). Templates inherit all current environment variables automatically.
- **`[use]`**: `generator_id [VAR1=val1 ...]` to invoke another `.tplbg`.
- **`[next_steps]`**: Lines printed as suggested follow-up commands after generation.

## 3. Imperative `[run]` Section

`[run]` switches the parser to C++-like syntax:
- Comments: `// line` and `/* block */`.
- Statements end with `;`.
- String literals use double quotes `"..."` with escapes: `\n`, `\t`, `\r`, `\"`, `\\`.
- You can reopen a declarative section (`[dirs]`, `[files]`, `[next_steps]`, etc.) after `[run]` at top level (outside `{ }`).

### Types, Truthiness & Scope
- `int` (64-bit signed, default `0`), `string` (default `""`), `bool` (default `false`).
- Truthiness in conditions: `bool` as-is; `int` false only if `0`; `string` false if empty, `"false"`, or `"0"` (case/whitespace-insensitive).
- `{ ... }`, `for`, and `use` create child lexical scopes. Assigning to an existing outer variable updates it.

### Operator Precedence (Pratt Parser, lowest to highest)
| Level | Operators | Assoc | Notes |
| ---: | --- | --- | --- |
| 1 | `=`, `+=`, `-=` | Right | Assignment (`+=` adds ints or concatenates strings) |
| 2 | `\|\|` | Left | Short-circuit logical OR |
| 3 | `&&` | Left | Short-circuit logical AND |
| 4 | `==`, `!=` | Left | Equality |
| 5 | `<`, `<=`, `>`, `>=` | Left | Numeric or lexicographical comparison |
| 6 | `+`, `-` | Left | `+` adds ints or concatenates if either side is `string` |
| 7 | `*`, `/`, `%` | Left | Integer math (divide/mod by 0 errors safely) |
| 8 | `-x`, `!x`, `++x`, `--x` | Prefix | Unary negation, logical NOT, pre-inc/dec |
| 9 | `x++`, `x--`, `fn(...)` | Postfix | Post-inc/dec, helper function call |

### Control Flow
- `if (cond) { ... } else if (cond) { ... } else { ... }`
- `for (init; cond; step) { ... }` (all three clauses optional; capped at **10,000 iterations** for safety).

## 4. Built-in Actions

| Action | Behavior |
| --- | --- |
| `dir(path);` | Create directory relative to active root. |
| `empty(path);` | Create empty file (creating parent dirs automatically). |
| `file(dest, tpl_id [, K = expr, ...]);` | Render `.tplb` template to `dest`. |
| `use(gen_id [, K = expr, ...]);` | Run another `.tplbg` in the same root directory. |
| `use_in(subdir, gen_id [, K = expr, ...]);` | Run another `.tplbg` rooted at `subdir`. |
| `next_step(text);` | Append a line to the post-run next-steps summary. |

Protections: existing files emit `[OMIT]` unless `-f`/`--force` is used; `use` detects cycles and enforces a max call depth of **16**.

## 5. Helper Functions

| Function | Return | Behavior |
| --- | --- | --- |
| `defined(name)` | `bool` | `true` if variable `name` exists in current scope. |
| `lower(text)` / `upper(text)` | `string` | Case conversion. |
| `to_int(val [, def])` | `int` | Parse integer; returns `def` (or `0`) on failure. |
| `to_string(val)` | `string` | Convert `int`, `bool`, or `string` to string. |
| `guard(path)` | `string` | Uppercase C/C++ include guard stripping `include/`, `inc/`, `src/`. |
| `sanitize(text)` | `string` | Normalize to valid identifier `[A-Za-z_][A-Za-z0-9_]*`. |
| `is_class(text)` | `bool` | `true` if PascalCase (starts uppercase, alphanumeric/`_`). |
| `stem(path)` | `string` | Filename without directory or extension. |
| `ext(path)` | `string` | Lowercase extension including dot. |
| `exists(path)` | `bool` | Whether `path` exists relative to active root. |

## 6. Auto-Injected Context Variables

- **`kind=file`**: `TARGET`, `BASE_PATH`, `FILENAME`, `STEM`, `STEM_LOWER`, `EXT`, `CLASS_NAME`, `NAMESPACE`, `FN_PREFIX`, `INCLUDE_GUARD`, `INCLUDE_GUARD_HPP`, `IS_CLASS`, `PROJECT_NAME`.
- **`kind=project`**: `PROJECT_NAME`, `ROOT_DIR`.
- **Positional args** (`kind=project` extra args, or `kind=file` with `args=optional`): `ARG_COUNT`, `ARG_0`, `ARG_1`, ... (only defined when `i < ARG_COUNT`).
- **Smart `TARGET` recalculation**: calling `use("cpp/header", TARGET = BASE_PATH + ".hpp")` automatically recomputes `STEM`, `STEM_LOWER`, `EXT`, `CLASS_NAME`, `INCLUDE_GUARD`, `IS_CLASS`, etc. for the new `TARGET` while preserving other explicit args.

## 7. Common Errors & Fixes

| Symptom | Cause | Fix |
| --- | --- | --- |
| Generator/template missing from `gen generators` / `gen templates` | Missing `@tplbg`/`@tplb` header on line 1, or forgot `make gen` in `raw-build` mode | Fix header and re-sync assets. |
| `desc=` text truncated | `;` inside header value | Replace `;` with `,`. |
| `error [parser]: Se esperaba ';'` | Missing semicolon in `[run]` | Check line/column reported in diagnostic. |
| `error [runtime]: Variable no definida: 'X'` | Unchecked optional variable | Guard with `defined("X")` or declare `string`/`int`/`bool`. |
| `error [runtime]: Ciclo detectado` | Circular `use` chain | Extract shared logic into a third `.tplbg`. |
| `[OMIT]` on output file | Existing file protection | Do not pass `-f` unless user explicitly approves overwriting. |
