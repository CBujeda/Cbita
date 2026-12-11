// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "generator_engine/lexer/lexer.hpp"

#include <cctype>
#include <unordered_map>

#include "core/string_utils.hpp"

namespace gen::engine {

namespace {

bool isIdentStart(char c) {
    unsigned char uc = static_cast<unsigned char>(c);
    return std::isalpha(uc) || c == '_';
}

bool isIdentPart(char c) {
    unsigned char uc = static_cast<unsigned char>(c);
    return std::isalnum(uc) || c == '_';
}

bool isKnownSectionName(const std::string& lowerName) {
    return lowerName == "dirs" || lowerName == "files" ||
           lowerName == "use"  || lowerName == "next_steps" ||
           lowerName == "run";
}

} // namespace

Lexer::Lexer(std::string_view source, std::string fileName)
    : source_(source), fileName_(std::move(fileName)) {}

bool Lexer::isAtEnd() const {
    return pos_ >= source_.size();
}

char Lexer::peek(std::size_t offset) const {
    if (pos_ + offset >= source_.size()) {
        return '\0';
    }
    return source_[pos_ + offset];
}

char Lexer::advance() {
    char c = source_[pos_++];
    if (c == '\n') {
        ++line_;
        col_ = 1;
        atLineStart_ = true;
    } else {
        ++col_;
        if (c != ' ' && c != '\t' && c != '\r') {
            atLineStart_ = false;
        }
    }
    return c;
}

bool Lexer::match(char expected) {
    if (isAtEnd() || source_[pos_] != expected) {
        return false;
    }
    advance();
    return true;
}

void Lexer::reportError(SourceSpan span, std::string message) {
    diagnostics_.push_back(Diagnostic{"lexer", fileName_, span, std::move(message)});
}

bool Lexer::tryReadSectionHeader(std::vector<Token>& out) {
    // Miramos hacia adelante sin consumir si la línea actual es exactamente [<seccion>]
    std::size_t scan = pos_;
    while (scan < source_.size() && (source_[scan] == ' ' || source_[scan] == '\t')) {
        ++scan;
    }
    if (scan >= source_.size() || source_[scan] != '[') {
        return false;
    }

    std::size_t lineEnd = scan;
    while (lineEnd < source_.size() && source_[lineEnd] != '\n') {
        ++lineEnd;
    }

    std::string raw = str::trim(source_.substr(scan, lineEnd - scan));
    if (raw.size() < 3 || raw.front() != '[' || raw.back() != ']') {
        return false;
    }

    std::string sectionName = str::toLower(str::trim(std::string_view(raw).substr(1, raw.size() - 2)));
    if (!isKnownSectionName(sectionName)) {
        return false;
    }

    // Consumimos espacios iniciales hasta '['
    while (!isAtEnd() && (peek() == ' ' || peek() == '\t')) {
        advance();
    }
    SourceSpan span{line_, col_, raw.size()};

    // Consumimos hasta fin de línea
    while (!isAtEnd() && peek() != '\n') {
        advance();
    }
    if (!isAtEnd() && peek() == '\n') {
        advance();
    }

    out.push_back(Token{TokenKind::SectionHeader, sectionName, span});
    mode_ = (sectionName == "run") ? Mode::Code : Mode::Declarative;
    return true;
}

void Lexer::lexDeclarativeLine(std::vector<Token>& out) {
    // Saltamos espacios/tabuladores iniciales
    while (!isAtEnd() && (peek() == ' ' || peek() == '\t' || peek() == '\r')) {
        advance();
    }
    if (isAtEnd()) {
        return;
    }
    if (peek() == '\n') {
        advance();
        return;
    }

    std::size_t startLine = line_;
    std::size_t startCol = col_;
    std::size_t lineStartPos = pos_;
    while (!isAtEnd() && peek() != '\n') {
        advance();
    }
    std::string content = str::trim(source_.substr(lineStartPos, pos_ - lineStartPos));
    if (!isAtEnd() && peek() == '\n') {
        advance();
    }

    if (content.empty()) {
        return;
    }

    // Comentarios en secciones declarativas (# o //)
    if (content[0] == '#' || (content.size() >= 2 && content[0] == '/' && content[1] == '/')) {
        return;
    }

    // Primera línea de metadata @tplbg
    if (!headerConsumed_ && content.rfind("@tplbg", 0) == 0) {
        headerConsumed_ = true;
        out.push_back(Token{TokenKind::HeaderLine, std::move(content), SourceSpan{startLine, startCol, content.size()}});
        return;
    }

    out.push_back(Token{TokenKind::DeclLine, std::move(content), SourceSpan{startLine, startCol, content.size()}});
}

void Lexer::skipCodeWhitespaceAndComments() {
    while (!isAtEnd()) {
        char c = peek();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            advance();
            continue;
        }
        if (c == '/' && peek(1) == '/') {
            while (!isAtEnd() && peek() != '\n') {
                advance();
            }
            continue;
        }
        if (c == '/' && peek(1) == '*') {
            std::size_t startLine = line_;
            std::size_t startCol = col_;
            advance();
            advance();
            bool closed = false;
            while (!isAtEnd()) {
                if (peek() == '*' && peek(1) == '/') {
                    advance();
                    advance();
                    closed = true;
                    break;
                }
                advance();
            }
            if (!closed) {
                reportError({startLine, startCol, 2}, "Comentario de bloque '/*' sin cerrar.");
            }
            continue;
        }
        break;
    }
}

Token Lexer::readStringLiteral(std::size_t startLine, std::size_t startCol) {
    std::string value;
    bool closed = false;
    while (!isAtEnd()) {
        char c = advance();
        if (c == '"') {
            closed = true;
            break;
        }
        if (c == '\n') {
            reportError({startLine, startCol, 1}, "Cadena de texto sin cerrar antes del salto de línea.");
            break;
        }
        if (c == '\\' && !isAtEnd()) {
            char esc = advance();
            switch (esc) {
                case 'n':  value.push_back('\n'); break;
                case 't':  value.push_back('\t'); break;
                case 'r':  value.push_back('\r'); break;
                case '"':  value.push_back('"');  break;
                case '\\': value.push_back('\\'); break;
                default:
                    value.push_back('\\');
                    value.push_back(esc);
                    break;
            }
        } else {
            value.push_back(c);
        }
    }
    if (!closed) {
        reportError({startLine, startCol, 1}, "Cadena de texto sin cerrar al final del archivo.");
    }
    return Token{TokenKind::StringLiteral, std::move(value), {startLine, startCol, value.size() + 2}};
}

Token Lexer::readNumberLiteral(std::size_t startLine, std::size_t startCol) {
    std::size_t startPos = pos_ - 1;
    while (!isAtEnd() && std::isdigit(static_cast<unsigned char>(peek()))) {
        advance();
    }
    std::string text(source_.substr(startPos, pos_ - startPos));
    return Token{TokenKind::IntLiteral, text, {startLine, startCol, text.size()}};
}

Token Lexer::readIdentifierOrKeyword(std::size_t startLine, std::size_t startCol) {
    std::size_t startPos = pos_ - 1;
    while (!isAtEnd() && isIdentPart(peek())) {
        advance();
    }
    std::string text(source_.substr(startPos, pos_ - startPos));

    static const std::unordered_map<std::string, TokenKind> kKeywords = {
        {"if",     TokenKind::KwIf},
        {"else",   TokenKind::KwElse},
        {"for",    TokenKind::KwFor},
        {"int",    TokenKind::KwInt},
        {"string", TokenKind::KwString},
        {"bool",   TokenKind::KwBool},
        {"true",   TokenKind::KwTrue},
        {"false",  TokenKind::KwFalse}
    };

    auto it = kKeywords.find(text);
    TokenKind kind = (it != kKeywords.end()) ? it->second : TokenKind::Identifier;
    return Token{kind, text, {startLine, startCol, text.size()}};
}

void Lexer::lexCodeToken(std::vector<Token>& out) {
    skipCodeWhitespaceAndComments();
    if (isAtEnd()) {
        return;
    }

    // Permitimos volver a una sección declarativa si estamos fuera de llaves al inicio de línea
    if (braceDepth_ == 0 && atLineStart_ && tryReadSectionHeader(out)) {
        return;
    }

    std::size_t startLine = line_;
    std::size_t startCol = col_;
    char c = advance();

    if (c == '"') {
        out.push_back(readStringLiteral(startLine, startCol));
        return;
    }
    if (std::isdigit(static_cast<unsigned char>(c))) {
        out.push_back(readNumberLiteral(startLine, startCol));
        return;
    }
    if (isIdentStart(c)) {
        out.push_back(readIdentifierOrKeyword(startLine, startCol));
        return;
    }

    switch (c) {
        case '(': out.push_back({TokenKind::LParen, "(", {startLine, startCol, 1}}); return;
        case ')': out.push_back({TokenKind::RParen, ")", {startLine, startCol, 1}}); return;
        case '{':
            ++braceDepth_;
            out.push_back({TokenKind::LBrace, "{", {startLine, startCol, 1}});
            return;
        case '}':
            if (braceDepth_ > 0) --braceDepth_;
            out.push_back({TokenKind::RBrace, "}", {startLine, startCol, 1}});
            return;
        case ',': out.push_back({TokenKind::Comma, ",", {startLine, startCol, 1}}); return;
        case ';': out.push_back({TokenKind::Semicolon, ";", {startLine, startCol, 1}}); return;
        case '*': out.push_back({TokenKind::Star, "*", {startLine, startCol, 1}}); return;
        case '/': out.push_back({TokenKind::Slash, "/", {startLine, startCol, 1}}); return;
        case '%': out.push_back({TokenKind::Percent, "%", {startLine, startCol, 1}}); return;

        case '+':
            if (match('+')) { out.push_back({TokenKind::PlusPlus, "++", {startLine, startCol, 2}}); }
            else if (match('=')) { out.push_back({TokenKind::PlusEqual, "+=", {startLine, startCol, 2}}); }
            else { out.push_back({TokenKind::Plus, "+", {startLine, startCol, 1}}); }
            return;
        case '-':
            if (match('-')) { out.push_back({TokenKind::MinusMinus, "--", {startLine, startCol, 2}}); }
            else if (match('=')) { out.push_back({TokenKind::MinusEqual, "-=", {startLine, startCol, 2}}); }
            else { out.push_back({TokenKind::Minus, "-", {startLine, startCol, 1}}); }
            return;
        case '=':
            if (match('=')) { out.push_back({TokenKind::EqualEqual, "==", {startLine, startCol, 2}}); }
            else { out.push_back({TokenKind::Equal, "=", {startLine, startCol, 1}}); }
            return;
        case '!':
            if (match('=')) { out.push_back({TokenKind::BangEqual, "!=", {startLine, startCol, 2}}); }
            else { out.push_back({TokenKind::Bang, "!", {startLine, startCol, 1}}); }
            return;
        case '<':
            if (match('=')) { out.push_back({TokenKind::LessEqual, "<=", {startLine, startCol, 2}}); }
            else { out.push_back({TokenKind::Less, "<", {startLine, startCol, 1}}); }
            return;
        case '>':
            if (match('=')) { out.push_back({TokenKind::GreaterEqual, ">=", {startLine, startCol, 2}}); }
            else { out.push_back({TokenKind::Greater, ">", {startLine, startCol, 1}}); }
            return;
        case '&':
            if (match('&')) {
                out.push_back({TokenKind::AmpAmp, "&&", {startLine, startCol, 2}});
            } else {
                reportError({startLine, startCol, 1}, "Operador inesperado '&'; ¿quisiste escribir '&&'?");
            }
            return;
        case '|':
            if (match('|')) {
                out.push_back({TokenKind::PipePipe, "||", {startLine, startCol, 2}});
            } else {
                reportError({startLine, startCol, 1}, "Operador inesperado '|'; ¿quisiste escribir '||'?");
            }
            return;
        default:
            reportError({startLine, startCol, 1},
                        std::string("Carácter inesperado en [run]: '") + c + "'.");
            return;
    }
}

LexResult Lexer::tokenize() {
    LexResult result;

    while (!isAtEnd()) {
        if (mode_ == Mode::Declarative) {
            if (atLineStart_ && tryReadSectionHeader(result.tokens)) {
                continue;
            }
            lexDeclarativeLine(result.tokens);
        } else {
            lexCodeToken(result.tokens);
        }
    }

    result.tokens.push_back(Token{TokenKind::EndOfFile, "", {line_, col_, 0}});
    result.diagnostics = std::move(diagnostics_);
    return result;
}

} // namespace gen::engine
