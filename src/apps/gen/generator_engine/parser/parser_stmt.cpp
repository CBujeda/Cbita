// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "generator_engine/parser/parser.hpp"

namespace gen::engine {

void Parser::parseRunSection(GeneratorProgram& program) {
    while (!isAtEnd() && !check(TokenKind::SectionHeader)) {
        StmtPtr stmt = parseStatement();
        if (stmt) {
            program.statements.push_back(std::move(stmt));
        } else {
            synchronizeStmt();
        }
    }
}

StmtPtr Parser::parseStatement() {
    if (check(TokenKind::LBrace)) {
        return parseBlock();
    }
    if (check(TokenKind::KwIf)) {
        return parseIfStatement();
    }
    if (check(TokenKind::KwFor)) {
        return parseForStatement();
    }
    if (check(TokenKind::KwInt) || check(TokenKind::KwString) || check(TokenKind::KwBool)) {
        return parseVarDecl(true);
    }
    return parseActionOrExprStatement();
}

StmtPtr Parser::parseBlock() {
    SourceSpan span = peek().span;
    if (!expect(TokenKind::LBrace, "Se esperaba '{' para abrir el bloque")) {
        return nullptr;
    }

    std::vector<StmtPtr> stmts;
    while (!isAtEnd() && !check(TokenKind::RBrace) && !check(TokenKind::SectionHeader)) {
        StmtPtr s = parseStatement();
        if (s) {
            stmts.push_back(std::move(s));
        } else {
            synchronizeStmt();
        }
    }

    expect(TokenKind::RBrace, "Se esperaba '}' para cerrar el bloque");
    return std::make_unique<BlockStmt>(std::move(stmts), span);
}

StmtPtr Parser::parseIfStatement() {
    SourceSpan span = advance().span; // consume 'if'
    expect(TokenKind::LParen, "Se esperaba '(' después de 'if'");
    ExprPtr condition = parseExpression();
    expect(TokenKind::RParen, "Se esperaba ')' tras la condición del 'if'");

    StmtPtr thenBranch = parseStatement();
    StmtPtr elseBranch = nullptr;

    if (match(TokenKind::KwElse)) {
        if (check(TokenKind::KwIf)) {
            elseBranch = parseIfStatement(); // else if (...)
        } else {
            elseBranch = parseStatement();   // else { ... }
        }
    }

    if (!condition || !thenBranch) {
        return nullptr;
    }
    return std::make_unique<IfStmt>(
        std::move(condition), std::move(thenBranch), std::move(elseBranch), span);
}

StmtPtr Parser::parseForStatement() {
    SourceSpan span = advance().span; // consume 'for'
    expect(TokenKind::LParen, "Se esperaba '(' después de 'for'");

    // 1. Inicialización: opcional, puede ser `int i = 0;` o `i = 0;` o `;`
    StmtPtr init = nullptr;
    if (match(TokenKind::Semicolon)) {
        // Sin inicialización
    } else if (check(TokenKind::KwInt) || check(TokenKind::KwString) || check(TokenKind::KwBool)) {
        init = parseVarDecl(true);
    } else {
        SourceSpan initSpan = peek().span;
        ExprPtr initExpr = parseExpression();
        expect(TokenKind::Semicolon, "Se esperaba ';' tras la inicialización del 'for'");
        if (initExpr) {
            init = std::make_unique<ExprStmt>(std::move(initExpr), initSpan);
        }
    }

    // 2. Condición: opcional
    ExprPtr condition = nullptr;
    if (!check(TokenKind::Semicolon)) {
        condition = parseExpression();
    }
    expect(TokenKind::Semicolon, "Se esperaba ';' tras la condición del 'for'");

    // 3. Paso (incremento): opcional (p. ej. `i++` o `i += 2`)
    ExprPtr step = nullptr;
    if (!check(TokenKind::RParen)) {
        step = parseExpression();
    }
    expect(TokenKind::RParen, "Se esperaba ')' para cerrar la cabecera del 'for'");

    StmtPtr body = parseStatement();
    if (!body) {
        return nullptr;
    }

    return std::make_unique<ForStmt>(
        std::move(init), std::move(condition), std::move(step), std::move(body), span);
}

StmtPtr Parser::parseVarDecl(bool consumeSemicolon) {
    const Token& typeTok = advance();
    VarType type = VarType::Int;
    if (typeTok.kind == TokenKind::KwString) {
        type = VarType::String;
    } else if (typeTok.kind == TokenKind::KwBool) {
        type = VarType::Bool;
    }

    if (!check(TokenKind::Identifier)) {
        reportError(peek().span, "Se esperaba un nombre de variable tras '" + typeTok.lexeme + "'.");
        return nullptr;
    }
    std::string varName = advance().lexeme;

    ExprPtr initializer = nullptr;
    if (match(TokenKind::Equal)) {
        initializer = parseExpression();
    }

    if (consumeSemicolon) {
        expect(TokenKind::Semicolon, "Se esperaba ';' al final de la declaración de variable");
    }

    return std::make_unique<VarDeclStmt>(type, std::move(varName), std::move(initializer), typeTok.span);
}

bool Parser::parseNamedArgsList(std::vector<NamedArg>& outArgs) {
    while (match(TokenKind::Comma)) {
        if (!check(TokenKind::Identifier)) {
            reportError(peek().span, "Se esperaba un nombre de variable (KEY = valor).");
            return false;
        }
        const Token& keyTok = advance();
        if (!expect(TokenKind::Equal, "Se esperaba '=' tras el parámetro '" + keyTok.lexeme + "'")) {
            return false;
        }
        ExprPtr val = parseExpression();
        if (!val) {
            return false;
        }
        outArgs.push_back(NamedArg{keyTok.lexeme, std::move(val), keyTok.span});
    }
    return true;
}

StmtPtr Parser::parseDirAction(SourceSpan span) {
    advance(); // consume 'dir'
    expect(TokenKind::LParen, "Se esperaba '(' tras 'dir'");
    ExprPtr path = parseExpression();
    expect(TokenKind::RParen, "Se esperaba ')' tras el argumento de 'dir'");
    expect(TokenKind::Semicolon, "Se esperaba ';' al final de 'dir(...)'");
    if (!path) {
        return nullptr;
    }
    return std::make_unique<DirStmt>(std::move(path), span);
}

StmtPtr Parser::parseEmptyAction(SourceSpan span) {
    advance(); // consume 'empty'
    expect(TokenKind::LParen, "Se esperaba '(' tras 'empty'");
    ExprPtr path = parseExpression();
    expect(TokenKind::RParen, "Se esperaba ')' tras el argumento de 'empty'");
    expect(TokenKind::Semicolon, "Se esperaba ';' al final de 'empty(...)'");
    if (!path) {
        return nullptr;
    }
    return std::make_unique<EmptyFileStmt>(std::move(path), span);
}

StmtPtr Parser::parseFileAction(SourceSpan span) {
    advance(); // consume 'file'
    expect(TokenKind::LParen, "Se esperaba '(' tras 'file'");
    ExprPtr target = parseExpression();
    expect(TokenKind::Comma, "Se esperaba ',' entre la ruta destino y la plantilla .tplb en 'file(...)'");
    ExprPtr tplId = parseExpression();

    std::vector<NamedArg> vars;
    parseNamedArgsList(vars);

    expect(TokenKind::RParen, "Se esperaba ')' para cerrar 'file(...)'");
    expect(TokenKind::Semicolon, "Se esperaba ';' al final de 'file(...)'");
    if (!target || !tplId) {
        return nullptr;
    }
    return std::make_unique<FileStmt>(std::move(target), std::move(tplId), std::move(vars), span);
}

StmtPtr Parser::parseUseAction(SourceSpan span, bool withSubDir) {
    advance(); // consume 'use' o 'use_in'
    expect(TokenKind::LParen, "Se esperaba '(' tras 'use'");

    ExprPtr subDir = nullptr;
    if (withSubDir) {
        subDir = parseExpression();
        expect(TokenKind::Comma, "Se esperaba ',' entre la subcarpeta y el id del .tplbg en 'use_in(...)'");
    }

    ExprPtr genId = parseExpression();
    std::vector<NamedArg> vars;
    parseNamedArgsList(vars);

    expect(TokenKind::RParen, "Se esperaba ')' para cerrar 'use(...)'");
    expect(TokenKind::Semicolon, "Se esperaba ';' al final de 'use(...)'");
    if (!genId || (withSubDir && !subDir)) {
        return nullptr;
    }
    return std::make_unique<UseStmt>(std::move(genId), std::move(subDir), std::move(vars), span);
}

StmtPtr Parser::parseNextStepAction(SourceSpan span) {
    advance(); // consume 'next_step'
    expect(TokenKind::LParen, "Se esperaba '(' tras 'next_step'");
    ExprPtr text = parseExpression();
    expect(TokenKind::RParen, "Se esperaba ')' tras el argumento de 'next_step'");
    expect(TokenKind::Semicolon, "Se esperaba ';' al final de 'next_step(...)'");
    if (!text) {
        return nullptr;
    }
    return std::make_unique<NextStepStmt>(std::move(text), span);
}

StmtPtr Parser::parseActionOrExprStatement() {
    SourceSpan span = peek().span;

    // Acciones integradas del generador: dir(...), empty(...), file(...), use(...), use_in(...), next_step(...)
    if (check(TokenKind::Identifier) && peek(1).kind == TokenKind::LParen) {
        const std::string& name = peek().lexeme;
        if (name == "dir")       return parseDirAction(span);
        if (name == "empty")     return parseEmptyAction(span);
        if (name == "file")      return parseFileAction(span);
        if (name == "use")       return parseUseAction(span, false);
        if (name == "use_in")    return parseUseAction(span, true);
        if (name == "next_step") return parseNextStepAction(span);
    }

    ExprPtr expr = parseExpression();
    expect(TokenKind::Semicolon, "Se esperaba ';' al final de la sentencia");
    if (!expr) {
        return nullptr;
    }
    return std::make_unique<ExprStmt>(std::move(expr), span);
}

} // namespace gen::engine
