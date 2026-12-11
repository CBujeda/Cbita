// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "generator_engine/parser/parser.hpp"

#include <sstream>

#include "core/string_utils.hpp"

namespace gen::engine {

namespace {

std::vector<std::string> splitCommaList(std::string_view raw) {
    std::vector<std::string> out;
    std::size_t start = 0;
    while (start < raw.size()) {
        std::size_t comma = raw.find(',', start);
        if (comma == std::string_view::npos) {
            comma = raw.size();
        }
        std::string item = str::trim(raw.substr(start, comma - start));
        if (!item.empty()) {
            out.push_back(std::move(item));
        }
        start = comma + 1;
    }
    return out;
}

// Divide una línea declarativa respetando comillas dobles ("...")
std::vector<std::string> splitShellLikeTokens(std::string_view line) {
    std::vector<std::string> parts;
    std::size_t i = 0;
    while (i < line.size()) {
        while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) {
            ++i;
        }
        if (i >= line.size()) {
            break;
        }
        std::string current;
        bool inQuotes = false;
        while (i < line.size()) {
            char c = line[i++];
            if (c == '"') {
                inQuotes = !inQuotes;
            } else if (!inQuotes && (c == ' ' || c == '\t')) {
                break;
            } else {
                current.push_back(c);
            }
        }
        if (!current.empty()) {
            parts.push_back(std::move(current));
        }
    }
    return parts;
}

} // namespace

Parser::Parser(std::vector<Token> tokens, std::string fileName)
    : tokens_(std::move(tokens)), fileName_(std::move(fileName)) {}

bool Parser::isAtEnd() const {
    return current_ >= tokens_.size() || tokens_[current_].kind == TokenKind::EndOfFile;
}

const Token& Parser::peek(std::size_t offset) const {
    if (tokens_.empty()) {
        static const Token kEof{TokenKind::EndOfFile, "", {1, 1, 0}};
        return kEof;
    }
    std::size_t idx = current_ + offset;
    if (idx >= tokens_.size()) {
        return tokens_.back();
    }
    return tokens_[idx];
}

const Token& Parser::previous() const {
    if (current_ == 0) {
        return peek(0);
    }
    return tokens_[current_ - 1];
}

const Token& Parser::advance() {
    if (!isAtEnd()) {
        ++current_;
    }
    return previous();
}

bool Parser::check(TokenKind kind) const {
    return peek().kind == kind;
}

bool Parser::match(TokenKind kind) {
    if (check(kind)) {
        advance();
        return true;
    }
    return false;
}

bool Parser::expect(TokenKind kind, std::string_view message) {
    if (check(kind)) {
        advance();
        return true;
    }
    reportError(peek().span,
                std::string(message) + " (se encontró '" + peek().lexeme + "').");
    return false;
}

void Parser::reportError(SourceSpan span, std::string message) {
    diagnostics_.push_back(Diagnostic{"parser", fileName_, span, std::move(message)});
}

void Parser::synchronizeStmt() {
    while (!isAtEnd()) {
        if (previous().kind == TokenKind::Semicolon) {
            return;
        }
        switch (peek().kind) {
            case TokenKind::SectionHeader:
            case TokenKind::KwIf:
            case TokenKind::KwFor:
            case TokenKind::KwInt:
            case TokenKind::KwString:
            case TokenKind::KwBool:
            case TokenKind::RBrace:
                return;
            default:
                advance();
                break;
        }
    }
}

GeneratorMetadata Parser::parseMetadataHeader(std::string_view headerLine) {
    GeneratorMetadata meta;
    std::string clean = str::trim(headerLine);
    constexpr std::string_view kPrefix = "@tplbg";
    if (clean.rfind(kPrefix, 0) == 0) {
        clean = str::trim(std::string_view(clean).substr(kPrefix.size()));
    }

    std::size_t start = 0;
    while (start < clean.size()) {
        std::size_t sep = clean.find(';', start);
        if (sep == std::string::npos) {
            sep = clean.size();
        }
        std::string pair = str::trim(std::string_view(clean).substr(start, sep - start));
        std::size_t eq = pair.find('=');
        if (eq != std::string::npos) {
            std::string key = str::toLower(str::trim(std::string_view(pair).substr(0, eq)));
            std::string val = str::trim(std::string_view(pair).substr(eq + 1));
            if (!key.empty()) {
                meta.fields[key] = val;
            }
        }
        start = sep + 1;
    }

    auto get = [&](const std::string& key) -> std::string {
        auto it = meta.fields.find(key);
        return (it != meta.fields.end()) ? it->second : "";
    };

    meta.id          = get("id");
    meta.kind        = str::toLower(get("kind"));
    meta.lang        = str::toLower(get("lang"));
    meta.variant     = str::toLower(get("variant"));
    meta.cmd         = get("cmd");
    meta.defaultExt  = get("default_ext");
    meta.description = get("desc");
    if (meta.description.empty()) {
        meta.description = get("description");
    }
    meta.aliases     = splitCommaList(get("aliases"));
    meta.extensions  = splitCommaList(get("ext"));
    meta.suggestions = splitCommaList(get("suggestions"));

    return meta;
}

ParseResult Parser::parse() {
    auto program = std::make_unique<GeneratorProgram>();
    program->sourcePath = fileName_;

    if (check(TokenKind::HeaderLine)) {
        const Token& header = advance();
        program->meta = parseMetadataHeader(header.lexeme);
    } else {
        reportError(peek().span, "Falta la línea de cabecera '@tplbg ...' al inicio del archivo.");
    }

    while (!isAtEnd()) {
        if (check(TokenKind::SectionHeader)) {
            parseSection(*program);
        } else {
            reportError(peek().span,
                        "Se esperaba un encabezado de sección ([dirs], [files], [use], [run], [next_steps]).");
            advance();
        }
    }

    ParseResult result;
    result.program = std::move(program);
    result.diagnostics = std::move(diagnostics_);
    return result;
}

void Parser::parseSection(GeneratorProgram& program) {
    const Token& section = advance();
    if (section.lexeme == "dirs") {
        parseDirsSection(program);
    } else if (section.lexeme == "files") {
        parseFilesSection(program);
    } else if (section.lexeme == "use") {
        parseUseSection(program);
    } else if (section.lexeme == "next_steps") {
        parseNextStepsSection(program);
    } else if (section.lexeme == "run") {
        parseRunSection(program);
    } else {
        reportError(section.span, "Sección desconocida: [" + section.lexeme + "].");
    }
}

void Parser::parseDirsSection(GeneratorProgram& program) {
    while (check(TokenKind::DeclLine)) {
        const Token& tok = advance();
        auto pathExpr = std::make_unique<LiteralExpr>(tok.lexeme, tok.span, true);
        program.statements.push_back(std::make_unique<DirStmt>(std::move(pathExpr), tok.span));
    }
}

void Parser::parseFilesSection(GeneratorProgram& program) {
    while (check(TokenKind::DeclLine)) {
        const Token& tok = advance();
        parseDeclarativeFileLine(tok, program);
    }
}

void Parser::parseUseSection(GeneratorProgram& program) {
    while (check(TokenKind::DeclLine)) {
        const Token& tok = advance();
        parseDeclarativeUseLine(tok, program);
    }
}

void Parser::parseNextStepsSection(GeneratorProgram& program) {
    while (check(TokenKind::DeclLine)) {
        const Token& tok = advance();
        auto textExpr = std::make_unique<LiteralExpr>(tok.lexeme, tok.span, true);
        program.statements.push_back(std::make_unique<NextStepStmt>(std::move(textExpr), tok.span));
    }
}

std::vector<NamedArg> Parser::parseDeclarativeKeyValues(std::string_view text, SourceSpan span) {
    std::vector<NamedArg> out;
    auto tokens = splitShellLikeTokens(text);
    for (const auto& item : tokens) {
        std::size_t eq = item.find('=');
        if (eq == std::string::npos || eq == 0) {
            continue;
        }
        std::string key = item.substr(0, eq);
        std::string val = item.substr(eq + 1);
        out.push_back(NamedArg{
            std::move(key),
            std::make_unique<LiteralExpr>(std::move(val), span, true),
            span
        });
    }
    return out;
}

void Parser::parseDeclarativeFileLine(const Token& tok, GeneratorProgram& program) {
    std::size_t arrow = tok.lexeme.find("<-");
    if (arrow == std::string::npos) {
        reportError(tok.span, "Sintaxis inválida en [files]: falta el operador '<-' (destino <- plantilla).");
        return;
    }

    std::string dest = str::trim(std::string_view(tok.lexeme).substr(0, arrow));
    std::string rhs  = str::trim(std::string_view(tok.lexeme).substr(arrow + 2));
    if (dest.empty() || rhs.empty()) {
        reportError(tok.span, "Sintaxis inválida en [files]: destino o plantilla vacíos.");
        return;
    }

    auto destExpr = std::make_unique<LiteralExpr>(std::move(dest), tok.span, true);

    if (rhs == "@empty") {
        program.statements.push_back(std::make_unique<EmptyFileStmt>(std::move(destExpr), tok.span));
        return;
    }

    // Primer token del lado derecho = id de plantilla .tplb; resto = pares KEY=VAL
    std::size_t ws = rhs.find_first_of(" \t");
    std::string tplId = (ws == std::string::npos) ? rhs : rhs.substr(0, ws);
    std::string argsText = (ws == std::string::npos) ? "" : str::trim(std::string_view(rhs).substr(ws + 1));

    auto tplExpr = std::make_unique<LiteralExpr>(std::move(tplId), tok.span, true);
    auto vars = parseDeclarativeKeyValues(argsText, tok.span);
    program.statements.push_back(std::make_unique<FileStmt>(
        std::move(destExpr), std::move(tplExpr), std::move(vars), tok.span));
}

void Parser::parseDeclarativeUseLine(const Token& tok, GeneratorProgram& program) {
    std::size_t ws = tok.lexeme.find_first_of(" \t");
    std::string genId = (ws == std::string::npos) ? tok.lexeme : tok.lexeme.substr(0, ws);
    std::string rest  = (ws == std::string::npos) ? "" : str::trim(std::string_view(tok.lexeme).substr(ws + 1));

    if (genId.empty()) {
        reportError(tok.span, "Se esperaba un identificador de generador .tplbg en [use].");
        return;
    }

    auto genExpr = std::make_unique<LiteralExpr>(std::move(genId), tok.span, true);
    auto vars = parseDeclarativeKeyValues(rest, tok.span);
    program.statements.push_back(std::make_unique<UseStmt>(
        std::move(genExpr), nullptr, std::move(vars), tok.span));
}

} // namespace gen::engine
