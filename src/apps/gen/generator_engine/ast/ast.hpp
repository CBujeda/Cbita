// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GEN_ENGINE_AST_AST_HPP
#define CBITA_GEN_ENGINE_AST_AST_HPP

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

#include "generator_engine/diagnostics/diagnostic.hpp"
#include "generator_engine/lexer/token.hpp"

namespace gen::engine {

// ============================================================================
// Metadata (@tplbg)
// ============================================================================

struct GeneratorMetadata {
    std::string id;
    std::string kind;          // "project" | "file"
    std::string lang;          // p. ej. "cpp", "c", "java", "web", "python"
    std::string variant;       // p. ej. "main", "lib", "ejercicios"
    std::string cmd;           // comando CLI para kind=file (p. ej. "cpp", "class", "Makefile")
    std::string defaultExt;    // extensión por defecto si el usuario la omite (p. ej. ".cpp")
    std::string description;
    std::vector<std::string> aliases;
    std::vector<std::string> extensions;   // extensiones para atajo `gen archivo.ext`
    std::vector<std::string> suggestions;  // sugerencias para autocompletado CLI11
    std::unordered_map<std::string, std::string> fields;
};

// ============================================================================
// Expresiones (AST construido por el Parser de Pratt)
// ============================================================================

struct Expr {
    SourceSpan span;
    virtual ~Expr() = default;
protected:
    explicit Expr(SourceSpan s) : span(s) {}
};

using ExprPtr = std::unique_ptr<Expr>;

using LiteralValue = std::variant<std::int64_t, bool, std::string>;

struct LiteralExpr final : Expr {
    LiteralValue value;
    bool interpolate = false; // true para cadenas provenientes de secciones declarativas con {{VAR}}

    LiteralExpr(LiteralValue v, SourceSpan s, bool interp = false)
        : Expr(s), value(std::move(v)), interpolate(interp) {}
};

struct VarExpr final : Expr {
    std::string name;

    VarExpr(std::string n, SourceSpan s) : Expr(s), name(std::move(n)) {}
};

struct UnaryExpr final : Expr {
    TokenKind op;
    ExprPtr operand;

    UnaryExpr(TokenKind o, ExprPtr expr, SourceSpan s)
        : Expr(s), op(o), operand(std::move(expr)) {}
};

struct PostfixExpr final : Expr {
    std::string varName;
    TokenKind op; // PlusPlus | MinusMinus

    PostfixExpr(std::string name, TokenKind o, SourceSpan s)
        : Expr(s), varName(std::move(name)), op(o) {}
};

struct BinaryExpr final : Expr {
    TokenKind op;
    ExprPtr left;
    ExprPtr right;

    BinaryExpr(TokenKind o, ExprPtr l, ExprPtr r, SourceSpan s)
        : Expr(s), op(o), left(std::move(l)), right(std::move(r)) {}
};

struct AssignExpr final : Expr {
    std::string varName;
    TokenKind op; // Equal | PlusEqual | MinusEqual
    ExprPtr value;

    AssignExpr(std::string name, TokenKind o, ExprPtr val, SourceSpan s)
        : Expr(s), varName(std::move(name)), op(o), value(std::move(val)) {}
};

struct CallExpr final : Expr {
    std::string callee;
    std::vector<ExprPtr> args;

    CallExpr(std::string fn, std::vector<ExprPtr> a, SourceSpan s)
        : Expr(s), callee(std::move(fn)), args(std::move(a)) {}
};

// ============================================================================
// Sentencias (AST construido por el Parser de Descenso Recursivo)
// ============================================================================

struct NamedArg {
    std::string name;
    ExprPtr value;
    SourceSpan span;
};

enum class VarType {
    Int,
    String,
    Bool
};

struct Stmt {
    SourceSpan span;
    virtual ~Stmt() = default;
protected:
    explicit Stmt(SourceSpan s) : span(s) {}
};

using StmtPtr = std::unique_ptr<Stmt>;

struct DirStmt final : Stmt {
    ExprPtr path;

    DirStmt(ExprPtr p, SourceSpan s) : Stmt(s), path(std::move(p)) {}
};

struct FileStmt final : Stmt {
    ExprPtr targetPath;
    ExprPtr templateId;
    std::vector<NamedArg> vars;

    FileStmt(ExprPtr target, ExprPtr tpl, std::vector<NamedArg> v, SourceSpan s)
        : Stmt(s), targetPath(std::move(target)), templateId(std::move(tpl)), vars(std::move(v)) {}
};

struct EmptyFileStmt final : Stmt {
    ExprPtr targetPath;

    EmptyFileStmt(ExprPtr target, SourceSpan s) : Stmt(s), targetPath(std::move(target)) {}
};

struct UseStmt final : Stmt {
    ExprPtr generatorId;
    ExprPtr subDir; // opcional: carpeta destino relativa al root actual
    std::vector<NamedArg> vars;

    UseStmt(ExprPtr genId, ExprPtr dir, std::vector<NamedArg> v, SourceSpan s)
        : Stmt(s), generatorId(std::move(genId)), subDir(std::move(dir)), vars(std::move(v)) {}
};

struct NextStepStmt final : Stmt {
    ExprPtr text;

    NextStepStmt(ExprPtr t, SourceSpan s) : Stmt(s), text(std::move(t)) {}
};

struct VarDeclStmt final : Stmt {
    VarType type;
    std::string name;
    ExprPtr initializer;

    VarDeclStmt(VarType t, std::string n, ExprPtr init, SourceSpan s)
        : Stmt(s), type(t), name(std::move(n)), initializer(std::move(init)) {}
};

struct ExprStmt final : Stmt {
    ExprPtr expr;

    ExprStmt(ExprPtr e, SourceSpan s) : Stmt(s), expr(std::move(e)) {}
};

struct BlockStmt final : Stmt {
    std::vector<StmtPtr> statements;

    BlockStmt(std::vector<StmtPtr> stmts, SourceSpan s)
        : Stmt(s), statements(std::move(stmts)) {}
};

struct IfStmt final : Stmt {
    ExprPtr condition;
    StmtPtr thenBranch;
    StmtPtr elseBranch; // puede ser nullptr, BlockStmt o IfStmt (else if)

    IfStmt(ExprPtr cond, StmtPtr thenB, StmtPtr elseB, SourceSpan s)
        : Stmt(s), condition(std::move(cond)), thenBranch(std::move(thenB)),
          elseBranch(std::move(elseB)) {}
};

struct ForStmt final : Stmt {
    StmtPtr init;       // opcional (VarDeclStmt o ExprStmt)
    ExprPtr condition;  // opcional (true por defecto)
    ExprPtr step;       // opcional (p. ej. i++ o i += 1)
    StmtPtr body;

    ForStmt(StmtPtr i, ExprPtr c, ExprPtr st, StmtPtr b, SourceSpan s)
        : Stmt(s), init(std::move(i)), condition(std::move(c)),
          step(std::move(st)), body(std::move(b)) {}
};

// ============================================================================
// Programa raíz (.tplbg)
// ============================================================================

struct GeneratorProgram {
    std::filesystem::path sourcePath;
    GeneratorMetadata meta;
    std::vector<StmtPtr> statements;
};

} // namespace gen::engine

#endif // CBITA_GEN_ENGINE_AST_AST_HPP
