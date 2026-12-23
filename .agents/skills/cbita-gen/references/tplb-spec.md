# `.tplb` Template Format Specification

A `.tplb` file defines the **content** of a single generated file. It is loaded by `template_loader.cpp` and rendered by `template_renderer.cpp`.

## File Structure

Every `.tplb` file has exactly two parts:

1. **Line 1 (mandatory)**: metadata header starting with `@tplb`, containing `key=value` pairs separated by `;`.
2. **Line 2 to EOF**: literal file body. Indentation, tabs, and newlines are preserved byte-for-byte.

```text
@tplb id=cpp/header_module; lang=cpp; ext=.hpp; role=module_header; desc=C++ header with include guards
#ifndef {{INCLUDE_GUARD}}
#define {{INCLUDE_GUARD}}

namespace {{NAMESPACE}} {

// Declarations for {{STEM}}

} // namespace {{NAMESPACE}}

#endif // {{INCLUDE_GUARD}}
```

## Header Fields

| Field | Required | Description |
| --- | --- | --- |
| `id` | Recommended | Logical ID (e.g. `cpp/main`). If omitted, derived from relative path without `.tplb`. |
| `lang` | Optional | Target language label (`cpp`, `c`, `java`, `python`, `rust`, `toml`, `json`, etc.). |
| `ext` | Optional | Typical output extension or filename (`.cpp`, `.hpp`, `Makefile`). |
| `role` | Optional | Purpose label (`main`, `class_impl`, `header`, `build`, `project_config`, etc.). |
| `desc` | Optional | Human-readable summary shown in `gen templates` (also accepts `description`). |

### Critical Header Rule

- `;` is the field delimiter in the `@tplb` line. **Never** put `;` inside `desc` or any other header value — use `,` instead.

## Variable Interpolation (`{{VAR}}`)

- Any `{{NAME}}` marker in the body is replaced with the value of `NAME` from the active variable map.
- Whitespace inside braces is ignored: `{{VAR}}` and `{{ VAR }}` are equivalent.
- Substitution is **single-pass**: if a replacement value contains `{{...}}`, it is not expanded again.
- Undefined markers are left literally as `{{NAME}}` in the generated output.

## Authoring Rules & Best Practices

- Use **literal tab characters (`\t`)** for recipe lines in `Makefile` templates (`makefiles/*.tplb`). Spaces cause `make: missing separator`.
- Name placeholders in `UPPER_SNAKE_CASE` (`{{PROJECT_NAME}}`, `{{INCLUDE_GUARD}}`) to distinguish them clearly from target language syntax.
- Reference templates from `.tplbg` files by their relative path without `.tplb` (for example, `templates/data/json.tplb` is referenced as `"data/json"`).
- Always inspect generated output for leftover `{{...}}` markers during verification.
