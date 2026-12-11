// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GEN_ENGINE_LEXER_TOKEN_HPP
#define CBITA_GEN_ENGINE_LEXER_TOKEN_HPP

#include <string>
#include <string_view>

#include "generator_engine/diagnostics/diagnostic.hpp"

namespace gen::engine {

enum class TokenKind {
    // Estructura del archivo .tplbg
    HeaderLine,      // Línea 1: @tplbg ...
    SectionHeader,   // [dirs], [files], [use], [next_steps], [run]
    DeclLine,        // Línea declarativa dentro de [dirs]/[files]/[use]/[next_steps]

    // Literales e identificadores (modo [run])
    Identifier,
    IntLiteral,
    StringLiteral,

    // Palabras clave estilo C++
    KwIf,
    KwElse,
    KwFor,
    KwInt,
    KwString,
    KwBool,
    KwTrue,
    KwFalse,

    // Operadores
    Plus,            // +
    Minus,           // -
    Star,            // *
    Slash,           // /
    Percent,         // %
    Bang,            // !
    Equal,           // =
    EqualEqual,      // ==
    BangEqual,       // !=
    Less,            // <
    LessEqual,       // <=
    Greater,         // >
    GreaterEqual,    // >=
    AmpAmp,          // &&
    PipePipe,        // ||
    PlusPlus,        // ++
    MinusMinus,      // --
    PlusEqual,       // +=
    MinusEqual,      // -=

    // Delimitadores
    LParen,          // (
    RParen,          // )
    LBrace,          // {
    RBrace,          // }
    Comma,           // ,
    Semicolon,       // ;

    EndOfFile
};

struct Token {
    TokenKind kind = TokenKind::EndOfFile;
    std::string lexeme;
    SourceSpan span;
};

inline std::string_view tokenKindName(TokenKind kind) {
    switch (kind) {
        case TokenKind::HeaderLine:    return "@tplbg";
        case TokenKind::SectionHeader: return "[section]";
        case TokenKind::DeclLine:      return "línea declarativa";
        case TokenKind::Identifier:    return "identificador";
        case TokenKind::IntLiteral:    return "entero";
        case TokenKind::StringLiteral: return "cadena";
        case TokenKind::KwIf:          return "if";
        case TokenKind::KwElse:        return "else";
        case TokenKind::KwFor:         return "for";
        case TokenKind::KwInt:         return "int";
        case TokenKind::KwString:      return "string";
        case TokenKind::KwBool:        return "bool";
        case TokenKind::KwTrue:        return "true";
        case TokenKind::KwFalse:       return "false";
        case TokenKind::Plus:          return "+";
        case TokenKind::Minus:         return "-";
        case TokenKind::Star:          return "*";
        case TokenKind::Slash:         return "/";
        case TokenKind::Percent:       return "%";
        case TokenKind::Bang:          return "!";
        case TokenKind::Equal:         return "=";
        case TokenKind::EqualEqual:    return "==";
        case TokenKind::BangEqual:     return "!=";
        case TokenKind::Less:          return "<";
        case TokenKind::LessEqual:     return "<=";
        case TokenKind::Greater:       return ">";
        case TokenKind::GreaterEqual:  return ">=";
        case TokenKind::AmpAmp:        return "&&";
        case TokenKind::PipePipe:      return "||";
        case TokenKind::PlusPlus:      return "++";
        case TokenKind::MinusMinus:    return "--";
        case TokenKind::PlusEqual:     return "+=";
        case TokenKind::MinusEqual:    return "-=";
        case TokenKind::LParen:        return "(";
        case TokenKind::RParen:        return ")";
        case TokenKind::LBrace:        return "{";
        case TokenKind::RBrace:        return "}";
        case TokenKind::Comma:         return ",";
        case TokenKind::Semicolon:     return ";";
        case TokenKind::EndOfFile:     return "EOF";
    }
    return "?";
}

} // namespace gen::engine

#endif // CBITA_GEN_ENGINE_LEXER_TOKEN_HPP
