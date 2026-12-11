// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GEN_ENGINE_LEXER_LEXER_HPP
#define CBITA_GEN_ENGINE_LEXER_LEXER_HPP

#include <string>
#include <string_view>
#include <vector>

#include "generator_engine/diagnostics/diagnostic.hpp"
#include "generator_engine/lexer/token.hpp"

namespace gen::engine {

struct LexResult {
    std::vector<Token> tokens;
    std::vector<Diagnostic> diagnostics;

    bool ok() const { return diagnostics.empty(); }
};

/**
 * @brief Analizador léxico manual para archivos .tplbg.
 *
 * Opera en dos modos coordinados por los encabezados de sección:
 *  - Modo declarativo: [dirs], [files], [use], [next_steps]
 *  - Modo código C++:  [run]
 */
class Lexer {
public:
    Lexer(std::string_view source, std::string fileName = "");

    LexResult tokenize();

private:
    enum class Mode {
        Declarative,
        Code
    };

    bool isAtEnd() const;
    char peek(std::size_t offset = 0) const;
    char advance();
    bool match(char expected);

    void reportError(SourceSpan span, std::string message);

    bool tryReadSectionHeader(std::vector<Token>& out);
    void lexDeclarativeLine(std::vector<Token>& out);
    void lexCodeToken(std::vector<Token>& out);
    void skipCodeWhitespaceAndComments();
    Token readStringLiteral(std::size_t startLine, std::size_t startCol);
    Token readNumberLiteral(std::size_t startLine, std::size_t startCol);
    Token readIdentifierOrKeyword(std::size_t startLine, std::size_t startCol);

    std::string_view source_;
    std::string fileName_;
    std::size_t pos_ = 0;
    std::size_t line_ = 1;
    std::size_t col_ = 1;
    bool atLineStart_ = true;
    bool headerConsumed_ = false;
    int braceDepth_ = 0;
    Mode mode_ = Mode::Declarative;
    std::vector<Diagnostic> diagnostics_;
};

} // namespace gen::engine

#endif // CBITA_GEN_ENGINE_LEXER_LEXER_HPP
