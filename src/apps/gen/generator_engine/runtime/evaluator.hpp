// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GEN_ENGINE_RUNTIME_EVALUATOR_HPP
#define CBITA_GEN_ENGINE_RUNTIME_EVALUATOR_HPP

#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "core/fs_helper.hpp"
#include "generator_engine/ast/ast.hpp"
#include "generator_engine/diagnostics/diagnostic.hpp"
#include "generator_engine/runtime/environment.hpp"
#include "generator_engine/runtime/value.hpp"

namespace gen::engine {

using GeneratorResolver = std::function<std::unique_ptr<GeneratorProgram>(std::string_view)>;

struct ExecutionOptions {
    std::filesystem::path rootDir = ".";
    WriteOptions writeOpts{};
    GeneratorResolver resolveGenerator;
    int maxLoopIterations = 10000;
    int maxUseDepth = 16;
};

struct ExecutionResult {
    bool ok = true;
    bool allWritesSucceeded = true;
    std::vector<std::string> nextSteps;
    std::vector<Diagnostic> diagnostics;
};

/**
 * @brief Intérprete / Evaluador del AST de programas .tplbg.
 */
class Evaluator {
public:
    explicit Evaluator(ExecutionOptions opts);

    ExecutionResult execute(const GeneratorProgram& program, Environment& env);

    static void populateFileContext(Environment& env,
                                    const std::filesystem::path& rootDir,
                                    const std::filesystem::path& rawTarget,
                                    std::string_view defaultExt,
                                    const std::vector<std::string>& extraArgs = {});

    static void populateProjectContext(Environment& env,
                                       const std::filesystem::path& rootDir,
                                       std::string_view projectName,
                                       const std::vector<std::string>& extraArgs = {});

private:
    void reportError(SourceSpan span, std::string message);

    void execProgram(const GeneratorProgram& program, Environment& env, const std::filesystem::path& currentRoot);
    void execStmt(const Stmt& stmt, Environment& env, const std::filesystem::path& currentRoot);

    Value evalExpr(const Expr& expr, Environment& env, const std::filesystem::path& currentRoot);
    Value evalUnary(const UnaryExpr& expr, Environment& env, const std::filesystem::path& currentRoot);
    Value evalPostfix(const PostfixExpr& expr, Environment& env);
    Value evalBinary(const BinaryExpr& expr, Environment& env, const std::filesystem::path& currentRoot);
    Value evalAssign(const AssignExpr& expr, Environment& env, const std::filesystem::path& currentRoot);
    Value evalCall(const CallExpr& expr, Environment& env, const std::filesystem::path& currentRoot);

    ExecutionOptions opts_;
    std::string currentFile_;
    std::vector<std::string> activeStack_;
    std::vector<std::string> nextSteps_;
    std::vector<Diagnostic> diagnostics_;
    bool allWritesSucceeded_ = true;
    bool aborted_ = false;
};

} // namespace gen::engine

#endif // CBITA_GEN_ENGINE_RUNTIME_EVALUATOR_HPP
