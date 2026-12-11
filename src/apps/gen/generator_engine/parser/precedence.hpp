// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GEN_ENGINE_PARSER_PRECEDENCE_HPP
#define CBITA_GEN_ENGINE_PARSER_PRECEDENCE_HPP

#include "generator_engine/lexer/token.hpp"

namespace gen::engine {

/**
 * @brief Niveles de precedencia (binding power) para el Parser de Pratt.
 *
 * Cuanto mayor es el valor numérico, mayor es la precedencia del operador.
 */
enum class Precedence : int {
    None       = 0,
    Assignment = 1,  // =  +=  -=  (asociatividad derecha)
    LogicalOr  = 2,  // ||
    LogicalAnd = 3,  // &&
    Equality   = 4,  // ==  !=
    Comparison = 5,  // <  <=  >  >=
    Term       = 6,  // +  -
    Factor     = 7,  // *  /  %
    Unary      = 8,  // -x  !x
    Postfix    = 9   // x++  x--  fn(...)
};

inline Precedence infixPrecedence(TokenKind kind) {
    switch (kind) {
        case TokenKind::Equal:
        case TokenKind::PlusEqual:
        case TokenKind::MinusEqual:
            return Precedence::Assignment;

        case TokenKind::PipePipe:
            return Precedence::LogicalOr;

        case TokenKind::AmpAmp:
            return Precedence::LogicalAnd;

        case TokenKind::EqualEqual:
        case TokenKind::BangEqual:
            return Precedence::Equality;

        case TokenKind::Less:
        case TokenKind::LessEqual:
        case TokenKind::Greater:
        case TokenKind::GreaterEqual:
            return Precedence::Comparison;

        case TokenKind::Plus:
        case TokenKind::Minus:
            return Precedence::Term;

        case TokenKind::Star:
        case TokenKind::Slash:
        case TokenKind::Percent:
            return Precedence::Factor;

        case TokenKind::PlusPlus:
        case TokenKind::MinusMinus:
        case TokenKind::LParen:
            return Precedence::Postfix;

        default:
            return Precedence::None;
    }
}

inline bool isRightAssociative(TokenKind kind) {
    return kind == TokenKind::Equal ||
           kind == TokenKind::PlusEqual ||
           kind == TokenKind::MinusEqual;
}

} // namespace gen::engine

#endif // CBITA_GEN_ENGINE_PARSER_PRECEDENCE_HPP
