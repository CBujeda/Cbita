# `generator_engine` — Motor compilador para archivos `.tplbg`

`generator_engine` es el motor que interpreta los archivos estructurales **`.tplbg`** (Template Blueprint Generator) de `gen`, desacoplando completamente la definición de proyectos y generadores de código del binario C++.

## Pipeline de compilación y ejecución

```text
  archivo .tplbg
        │
        ▼
  ┌───────────┐   lexer/
  │   Lexer   │   Escaneo manual en dos modos (Declarativo y Código [run])
  └─────┬─────┘
        │ std::vector<Token>
        ▼
  ┌───────────┐   parser/ + ast/
  │  Parser   │   Descenso Recursivo (secciones/sentencias) + Pratt (expresiones)
  └─────┬─────┘
        │ GeneratorProgram (AST)
        ▼
  ┌───────────┐   runtime/
  │ Evaluator │   Ámbitos léxicos, control de flujo, composición `use`, emisión .tplb
  └─────┬─────┘
        │
        ▼
  Carpetas y archivos en disco
```

## Fases y módulos

| Carpeta | Responsabilidad | Documentación |
| --- | --- | --- |
| `diagnostics/` | `SourceSpan` y formateo de errores (`archivo:linea:col`) | [diagnostic.hpp](diagnostics/diagnostic.hpp) |
| `lexer/` | Tokenizador manual sensible a secciones | [lexer/README.md](lexer/README.md) |
| `ast/` | Árbol de sintaxis abstracta (`Expr`, `Stmt`, `GeneratorProgram`) | [ast/README.md](ast/README.md) |
| `parser/` | Descenso Recursivo + Parser de Pratt | [parser/README.md](parser/README.md) |
| `runtime/` | Valores dinámicos, entornos léxicos y evaluador con protección de ciclos | [runtime/README.md](runtime/README.md) |
| `loader/` | Descubrimiento dinámico de `.tplbg` en `bin/assets/gen/generators/` | [generator_loader.hpp](loader/generator_loader.hpp) |

## Gramática EBNF resumida

```ebnf
program        ::= header section* EOF ;
header         ::= "@tplbg" key_value (";" key_value)* ;
section        ::= dirs_section | files_section | use_section | next_steps_section | run_section ;

dirs_section   ::= "[dirs]"       decl_line* ;
files_section  ::= "[files]"      (dest "<-" ("@empty" | tpl_id (key "=" val)*))* ;
use_section    ::= "[use]"        (gen_id (key "=" val)*)* ;
next_steps     ::= "[next_steps]" decl_line* ;
run_section    ::= "[run]"        stmt* ;

stmt           ::= block | if_stmt | for_stmt | var_decl | action_stmt | expr ";" ;
block          ::= "{" stmt* "}" ;
if_stmt        ::= "if" "(" expr ")" stmt ("else" stmt)? ;
for_stmt       ::= "for" "(" (var_decl | expr? ";") expr? ";" expr? ")" stmt ;
var_decl       ::= ("int" | "string" | "bool") IDENT ("=" expr)? ";" ;
action_stmt    ::= ("dir" | "empty" | "next_step") "(" expr ")" ";"
                 | "file" "(" expr "," expr ("," IDENT "=" expr)* ")" ";"
                 | "use" "(" expr ("," IDENT "=" expr)* ")" ";"
                 | "use_in" "(" expr "," expr ("," IDENT "=" expr)* ")" ";" ;
```
