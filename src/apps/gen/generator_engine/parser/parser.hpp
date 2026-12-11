// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GEN_ENGINE_PARSER_PARSER_HPP
#define CBITA_GEN_ENGINE_PARSER_PARSER_HPP

#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "generator_engine/ast/ast.hpp"
#include "generator_engine/diagnostics/diagnostic.hpp"
#include "generator_engine/lexer/token.hpp"
#include "generator_engine/parser/precedence.hpp"

namespace gen::engine {

struct ParseResult {
    std::unique_ptr<GeneratorProgram> program;
    std::vector<Diagnostic> diagnostics;

    bool ok() const { return program != nullptr && diagnostics.empty(); }
};

/**
 * @brief Parser manual híbrido para archivos .tplbg:
 *  - Descenso Recursivo para cabecera, secciones declarativas y sentencias de control
 *    (parser_sections.cpp y parser_stmt.cpp).
 *  - Parser de Pratt (Top-Down Operator Precedence) para expresiones (parser_expr.cpp).
 */
class Parser {
public:
    Parser(std::vector<Token> tokens, std::string fileName = "");

    ParseResult parse();

    static GeneratorMetadata parseMetadataHeader(std::string_view headerLine);

private:
    // --- Utilidades de navegación de tokens ---
    bool isAtEnd() const;
    const Token& peek(std::size_t offset = 0) const;
    const Token& previous() const;
    const Token& advance();
    bool check(TokenKind kind) const;
    bool match(TokenKind kind);
    bool expect(TokenKind kind, std::string_view message);
    void reportError(SourceSpan span, std::string message);
    void synchronizeStmt();

    // --- Fase 1: Descenso Recursivo de secciones declarativas (parser_sections.cpp) ---
    void parseSection(GeneratorProgram& program);
    void parseDirsSection(GeneratorProgram& program);
    void parseFilesSection(GeneratorProgram& program);
    void parseUseSection(GeneratorProgram& program);
    void parseNextStepsSection(GeneratorProgram& program);
    void parseDeclarativeFileLine(const Token& tok, GeneratorProgram& program);
    void parseDeclarativeUseLine(const Token& tok, GeneratorProgram& program);
    static std::vector<NamedArg> parseDeclarativeKeyValues(std::string_view text, SourceSpan span);

    // --- Fase 2: Descenso Recursivo de sentencias [run] (parser_stmt.cpp) ---
    void parseRunSection(GeneratorProgram& program);
    StmtPtr parseStatement();
    StmtPtr parseBlock();
    StmtPtr parseIfStatement();
    StmtPtr parseForStatement();
    StmtPtr parseVarDecl(bool consumeSemicolon);
    StmtPtr parseActionOrExprStatement();
    StmtPtr parseDirAction(SourceSpan span);
    StmtPtr parseEmptyAction(SourceSpan span);
    StmtPtr parseFileAction(SourceSpan span);
    StmtPtr parseUseAction(SourceSpan span, bool withSubDir);
    StmtPtr parseNextStepAction(SourceSpan span);
    bool parseNamedArgsList(std::vector<NamedArg>& outArgs);

    // --- Fase 3: Parser de Pratt para expresiones (parser_expr.cpp) ---
    ExprPtr parseExpression(Precedence minPrec = Precedence::None);
    ExprPtr parsePrefix();
    ExprPtr parseInfix(ExprPtr left, const Token& opTok);
    ExprPtr parseCallArguments(ExprPtr calleeExpr);

    std::vector<Token> tokens_;
    std::string fileName_;
    std::size_t current_ = 0;
    std::vector<Diagnostic> diagnostics_;
};

} // namespace gen::engine

#endif // CBITA_GEN_ENGINE_PARSER_PARSER_HPP
