// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "generator_engine/ast/ast.hpp"
#include "generator_engine/lexer/lexer.hpp"
#include "generator_engine/parser/parser.hpp"
#include "generator_engine/runtime/environment.hpp"
#include "generator_engine/runtime/evaluator.hpp"

#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <unordered_map>

namespace fs = std::filesystem;
using namespace gen::engine;

namespace {

std::unique_ptr<GeneratorProgram> parseOrFail(std::string_view src, const std::string& name = "test.tplbg") {
    Lexer lexer(src, name);
    LexResult lex = lexer.tokenize();
    assert(lex.ok());
    Parser parser(std::move(lex.tokens), name);
    ParseResult parsed = parser.parse();
    assert(parsed.ok());
    return std::move(parsed.program);
}

void testLexerModesAndErrors() {
    const std::string src = R"(
@tplbg id=demo/test; kind=project; lang=cpp; desc=Prueba léxica

[dirs]
# comentario declarativo
src
include

[run]
// comentario C++
/* comentario
   multilínea */
int x = 10;
if (x >= 5 && x != 0) {
    x++;
}
)";

    Lexer lexer(src, "demo.tplbg");
    LexResult res = lexer.tokenize();
    assert(res.ok());
    assert(!res.tokens.empty());
    assert(res.tokens[0].kind == TokenKind::HeaderLine);
    assert(res.tokens[1].kind == TokenKind::SectionHeader && res.tokens[1].lexeme == "dirs");
    assert(res.tokens[2].kind == TokenKind::DeclLine && res.tokens[2].lexeme == "src");
    assert(res.tokens[3].kind == TokenKind::DeclLine && res.tokens[3].lexeme == "include");
    assert(res.tokens[4].kind == TokenKind::SectionHeader && res.tokens[4].lexeme == "run");

    // Error léxico: operador '&' aislado
    Lexer bad("@tplbg id=bad; kind=file\n[run]\nif (a & b) {}\n", "bad.tplbg");
    LexResult badRes = bad.tokenize();
    assert(!badRes.ok());
    assert(!badRes.diagnostics.empty());
}

void testPrattPrecedenceAndExpressions() {
    const std::string src = R"(
@tplbg id=test/pratt; kind=file; desc=Test precedencia Pratt

[run]
int a = 2 + 3 * 4;
int b = (2 + 3) * 4;
int c = 20 - 12 / 3 + 7 % 4;
int d = -3 + 5;
bool cond = !false && (a == 14) && (b == 20) && (c == 19) && (d == 2);
int x = 0;
int y = 0;
x = y = 5;
x += 3;
y -= 1;
int post = x++;
int pre = ++y;
string label = "res_" + to_string(a) + "_" + lower("OK");
)";

    auto prog = parseOrFail(src, "pratt.tplbg");

    ExecutionOptions opts;
    opts.writeOpts.silent = true;
    Evaluator eval(opts);
    Environment env;
    ExecutionResult res = eval.execute(*prog, env);
    assert(res.ok);

    assert(env.get("a")->asInt() == 14);
    assert(env.get("b")->asInt() == 20);
    assert(env.get("c")->asInt() == 19);
    assert(env.get("d")->asInt() == 2);
    assert(env.get("cond")->asBool() == true);
    assert(env.get("post")->asInt() == 8);
    assert(env.get("x")->asInt() == 9);
    assert(env.get("pre")->asInt() == 5);
    assert(env.get("y")->asInt() == 5);
    assert(env.get("label")->asString() == "res_14_ok");
}

void testControlFlowIfElseAndFor() {
    const fs::path tmpDir = fs::temp_directory_path() / "cbita_test_gen_engine_cf";
    std::error_code ec;
    fs::remove_all(tmpDir, ec);
    fs::create_directories(tmpDir, ec);

    const std::string src = R"(
@tplbg id=test/cf; kind=project; desc=Test if/else y for

[run]
string branch = "";
if (MODE == "a") {
    branch = "first";
} else if (MODE == "b") {
    branch = "second";
} else {
    branch = "other";
}

int sum = 0;
for (int i = 0; i < 4; i++) {
    sum += i;
    dir("mod_" + to_string(i + 1));
    empty("mod_" + to_string(i + 1) + "/.gitkeep");
}
)";

    auto prog = parseOrFail(src, "cf.tplbg");

    ExecutionOptions opts;
    opts.rootDir = tmpDir;
    opts.writeOpts.force = true;
    opts.writeOpts.silent = true;

    Evaluator eval(opts);
    Environment env;
    env.define("MODE", Value(std::string("b")));
    ExecutionResult res = eval.execute(*prog, env);
    assert(res.ok);
    assert(res.allWritesSucceeded);
    assert(env.get("branch")->asString() == "second");
    assert(env.get("sum")->asInt() == 6); // 0 + 1 + 2 + 3

    for (int i = 1; i <= 4; ++i) {
        assert(fs::exists(tmpDir / ("mod_" + std::to_string(i)) / ".gitkeep"));
    }

    fs::remove_all(tmpDir, ec);
}

void testCompositionUseAndCycleDetection() {
    const fs::path tmpDir = fs::temp_directory_path() / "cbita_test_gen_engine_use";
    std::error_code ec;
    fs::remove_all(tmpDir, ec);
    fs::create_directories(tmpDir, ec);

    std::unordered_map<std::string, std::string> virtualGens = {
        {"child/dirs", "@tplbg id=child/dirs; kind=project\n[dirs]\n{{FOLDER}}\n[files]\n{{FOLDER}}/.gitkeep <- @empty\n"},
        {"parent/main", "@tplbg id=parent/main; kind=project\n[use]\nchild/dirs FOLDER=sub_a\n[run]\nuse(\"child/dirs\", FOLDER = \"sub_b\");\n"},
        {"cycle/a", "@tplbg id=cycle/a; kind=project\n[use]\ncycle/b\n"},
        {"cycle/b", "@tplbg id=cycle/b; kind=project\n[use]\ncycle/a\n"}
    };

    auto resolver = [&](std::string_view id) -> std::unique_ptr<GeneratorProgram> {
        auto it = virtualGens.find(std::string(id));
        if (it == virtualGens.end()) return nullptr;
        return parseOrFail(it->second, std::string(id) + ".tplbg");
    };

    // 1. Composición válida
    {
        ExecutionOptions opts;
        opts.rootDir = tmpDir;
        opts.writeOpts.force = true;
        opts.writeOpts.silent = true;
        opts.resolveGenerator = resolver;

        Evaluator eval(opts);
        Environment env;
        auto parent = resolver("parent/main");
        ExecutionResult res = eval.execute(*parent, env);
        assert(res.ok);
        assert(fs::exists(tmpDir / "sub_a" / ".gitkeep"));
        assert(fs::exists(tmpDir / "sub_b" / ".gitkeep"));
    }

    // 2. Detección de ciclos A -> B -> A
    {
        ExecutionOptions opts;
        opts.rootDir = tmpDir;
        opts.writeOpts.silent = true;
        opts.resolveGenerator = resolver;

        Evaluator eval(opts);
        Environment env;
        auto cyc = resolver("cycle/a");
        ExecutionResult res = eval.execute(*cyc, env);
        assert(!res.ok);
        assert(!res.diagnostics.empty());
    }

    // 3. Límite de seguridad en bucle infinito
    {
        auto infProg = parseOrFail("@tplbg id=test/inf; kind=file\n[run]\nfor (int i = 0; true; i++) {}\n");
        ExecutionOptions opts;
        opts.maxLoopIterations = 50;
        opts.writeOpts.silent = true;

        Evaluator eval(opts);
        Environment env;
        ExecutionResult res = eval.execute(*infProg, env);
        assert(!res.ok);
        assert(!res.diagnostics.empty());
    }

    fs::remove_all(tmpDir, ec);
}

void testParserSyntaxDiagnostics() {
    // Falta paréntesis en if y punto y coma
    const std::string bad = "@tplbg id=bad; kind=file\n[run]\nif (true {\n    int x = 1\n}\n";
    Lexer lexer(bad, "bad.tplbg");
    LexResult lex = lexer.tokenize();
    assert(lex.ok());
    Parser parser(std::move(lex.tokens), "bad.tplbg");
    ParseResult parsed = parser.parse();
    assert(!parsed.ok());
    assert(!parsed.diagnostics.empty());
}

} // namespace

int main() {
    testLexerModesAndErrors();
    testPrattPrecedenceAndExpressions();
    testControlFlowIfElseAndFor();
    testCompositionUseAndCycleDetection();
    testParserSyntaxDiagnostics();
    std::cout << "Todos los tests de gen::engine (Lexer, Descenso Recursivo + Pratt, Evaluador) han pasado correctamente.\n";
    return 0;
}
