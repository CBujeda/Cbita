// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "generator_engine/parser/parser.hpp"

#include <cstdlib>

namespace gen::engine {

// ============================================================================
// Parser de Pratt (Top-Down Operator Precedence)
//
// Algoritmo central:
//   1. `parsePrefix()` (nud - null denotation) construye la subexpresión inicial.
//   2. Mientras el siguiente token tenga precedencia infija/postfija > minPrec,
//      `parseInfix()` (led - left denotation) combina `left` con la subexpresión
//      derecha usando la precedencia adecuada (y asociatividad izquierda/derecha).
// ============================================================================

ExprPtr Parser::parseExpression(Precedence minPrec) {
    ExprPtr left = parsePrefix();
    if (!left) {
        return nullptr;
    }

    while (!isAtEnd()) {
        Precedence nextPrec = infixPrecedence(peek().kind);
        if (static_cast<int>(nextPrec) <= static_cast<int>(minPrec)) {
            break;
        }
        const Token opTok = advance();
        left = parseInfix(std::move(left), opTok);
        if (!left) {
            return nullptr;
        }
    }

    return left;
}

ExprPtr Parser::parsePrefix() {
    const Token tok = advance();

    switch (tok.kind) {
        case TokenKind::IntLiteral: {
            std::int64_t val = std::strtoll(tok.lexeme.c_str(), nullptr, 10);
            return std::make_unique<LiteralExpr>(val, tok.span, false);
        }

        case TokenKind::StringLiteral:
            return std::make_unique<LiteralExpr>(tok.lexeme, tok.span, false);

        case TokenKind::KwTrue:
            return std::make_unique<LiteralExpr>(true, tok.span, false);

        case TokenKind::KwFalse:
            return std::make_unique<LiteralExpr>(false, tok.span, false);

        case TokenKind::Identifier:
            return std::make_unique<VarExpr>(tok.lexeme, tok.span);

        case TokenKind::Minus:
        case TokenKind::Bang:
        case TokenKind::PlusPlus:
        case TokenKind::MinusMinus: {
            ExprPtr operand = parseExpression(Precedence::Unary);
            if (!operand) {
                return nullptr;
            }
            return std::make_unique<UnaryExpr>(tok.kind, std::move(operand), tok.span);
        }

        case TokenKind::LParen: {
            ExprPtr inner = parseExpression(Precedence::None);
            expect(TokenKind::RParen, "Se esperaba ')' para cerrar la expresión agrupada");
            return inner;
        }

        default:
            reportError(tok.span,
                        "Se esperaba una expresión, pero se encontró '" + tok.lexeme + "'.");
            return nullptr;
    }
}

ExprPtr Parser::parseInfix(ExprPtr left, const Token& opTok) {
    // Llamadas a funciones helper: lower(x), to_string(i + 1), exists(p)...
    if (opTok.kind == TokenKind::LParen) {
        return parseCallArguments(std::move(left));
    }

    // Operadores postfijos: i++, i--
    if (opTok.kind == TokenKind::PlusPlus || opTok.kind == TokenKind::MinusMinus) {
        auto* var = dynamic_cast<VarExpr*>(left.get());
        if (!var) {
            reportError(opTok.span,
                        "El operador '" + opTok.lexeme + "' solo puede aplicarse a una variable.");
            return nullptr;
        }
        return std::make_unique<PostfixExpr>(var->name, opTok.kind, opTok.span);
    }

    // Operadores de asignación: x = expr, x += expr, x -= expr (asociatividad derecha)
    if (opTok.kind == TokenKind::Equal ||
        opTok.kind == TokenKind::PlusEqual ||
        opTok.kind == TokenKind::MinusEqual) {
        auto* var = dynamic_cast<VarExpr*>(left.get());
        if (!var) {
            reportError(opTok.span,
                        "El lado izquierdo de '" + opTok.lexeme + "' debe ser una variable.");
            return nullptr;
        }
        Precedence prec = infixPrecedence(opTok.kind);
        // Asociatividad derecha: pasamos prec - 1 para permitir a = b = c
        Precedence rhsMin = static_cast<Precedence>(static_cast<int>(prec) - 1);
        ExprPtr rhs = parseExpression(rhsMin);
        if (!rhs) {
            return nullptr;
        }
        return std::make_unique<AssignExpr>(var->name, opTok.kind, std::move(rhs), opTok.span);
    }

    // Operadores binarios (aritméticos, comparación y lógicos)
    Precedence prec = infixPrecedence(opTok.kind);
    Precedence rhsMin = isRightAssociative(opTok.kind)
        ? static_cast<Precedence>(static_cast<int>(prec) - 1)
        : prec;

    ExprPtr right = parseExpression(rhsMin);
    if (!right) {
        return nullptr;
    }
    return std::make_unique<BinaryExpr>(opTok.kind, std::move(left), std::move(right), opTok.span);
}

ExprPtr Parser::parseCallArguments(ExprPtr calleeExpr) {
    auto* var = dynamic_cast<VarExpr*>(calleeExpr.get());
    if (!var) {
        reportError(calleeExpr->span, "Solo se pueden invocar funciones por nombre.");
        return nullptr;
    }

    std::string fnName = var->name;
    SourceSpan span = calleeExpr->span;
    std::vector<ExprPtr> args;

    if (!check(TokenKind::RParen)) {
        do {
            ExprPtr arg = parseExpression(Precedence::None);
            if (!arg) {
                return nullptr;
            }
            args.push_back(std::move(arg));
        } while (match(TokenKind::Comma));
    }

    expect(TokenKind::RParen, "Se esperaba ')' al cerrar la llamada a '" + fnName + "'");
    return std::make_unique<CallExpr>(std::move(fnName), std::move(args), span);
}

} // namespace gen::engine
