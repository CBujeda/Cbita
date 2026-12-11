// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "generator_engine/runtime/evaluator.hpp"

#include <cstdlib>
#include <system_error>

#include "core/string_utils.hpp"
#include "template_engine/template_loader.hpp"
#include "template_engine/template_renderer.hpp"

namespace fs = std::filesystem;

namespace gen::engine {

Evaluator::Evaluator(ExecutionOptions opts) : opts_(std::move(opts)) {}

void Evaluator::reportError(SourceSpan span, std::string message) {
    diagnostics_.push_back(Diagnostic{"runtime", currentFile_, span, std::move(message)});
    aborted_ = true;
}

void Evaluator::populateFileContext(Environment& env,
                                    const fs::path& rootDir,
                                    const fs::path& rawTarget,
                                    std::string_view defaultExt,
                                    const std::vector<std::string>& extraArgs) {
    fs::path resolved = fs_helper::ensureExtension(rawTarget, defaultExt);
    fs::path basePath = resolved;
    if (basePath.has_extension()) {
        basePath.replace_extension("");
    }

    std::string stem = resolved.stem().string();
    std::string lowerStem = str::toLower(stem);
    std::string ext = str::toLower(resolved.extension().string());

    fs::path hppPath = basePath;
    hppPath += ".hpp";

    env.define("TARGET",            Value(resolved.generic_string()));
    env.define("BASE_PATH",         Value(basePath.generic_string()));
    env.define("FILENAME",          Value(resolved.filename().string()));
    env.define("STEM",              Value(stem));
    env.define("STEM_LOWER",        Value(lowerStem));
    env.define("EXT",               Value(ext));
    env.define("CLASS_NAME",        Value(str::sanitizeIdentifier(stem)));
    env.define("NAMESPACE",         Value(str::sanitizeIdentifier(lowerStem)));
    env.define("FN_PREFIX",         Value(str::sanitizeIdentifier(lowerStem)));
    env.define("INCLUDE_GUARD",     Value(str::makeIncludeGuard(resolved)));
    env.define("INCLUDE_GUARD_HPP", Value(str::makeIncludeGuard(hppPath)));
    env.define("IS_CLASS",          Value(str::looksLikeClassName(stem)));
    env.define("PROJECT_NAME",      Value(fs_helper::resolveProjectName(rootDir, "")));

    env.define("ARG_COUNT", Value(static_cast<std::int64_t>(extraArgs.size())));
    for (std::size_t i = 0; i < extraArgs.size(); ++i) {
        env.define("ARG_" + std::to_string(i), Value(extraArgs[i]));
    }
}

void Evaluator::populateProjectContext(Environment& env,
                                       const fs::path& rootDir,
                                       std::string_view projectName,
                                       const std::vector<std::string>& extraArgs) {
    std::string resolved = fs_helper::resolveProjectName(rootDir, projectName);
    env.define("PROJECT_NAME", Value(resolved));
    env.define("ROOT_DIR",     Value(rootDir.generic_string()));
    env.define("ARG_COUNT",    Value(static_cast<std::int64_t>(extraArgs.size())));
    for (std::size_t i = 0; i < extraArgs.size(); ++i) {
        env.define("ARG_" + std::to_string(i), Value(extraArgs[i]));
    }
}

ExecutionResult Evaluator::execute(const GeneratorProgram& program, Environment& env) {
    activeStack_.clear();
    nextSteps_.clear();
    diagnostics_.clear();
    allWritesSucceeded_ = true;
    aborted_ = false;

    fs::path root = opts_.rootDir.empty() ? fs::path(".") : opts_.rootDir;
    execProgram(program, env, root);

    ExecutionResult res;
    res.ok = diagnostics_.empty();
    res.allWritesSucceeded = allWritesSucceeded_;
    res.nextSteps = std::move(nextSteps_);
    res.diagnostics = std::move(diagnostics_);
    return res;
}

void Evaluator::execProgram(const GeneratorProgram& program,
                            Environment& env,
                            const fs::path& currentRoot) {
    const std::string id = program.meta.id.empty()
        ? program.sourcePath.string()
        : program.meta.id;

    for (const auto& active : activeStack_) {
        if (active == id) {
            reportError({1, 1, 1}, "Ciclo detectado al invocar generador '" + id + "' mediante 'use'.");
            return;
        }
    }
    if (static_cast<int>(activeStack_.size()) >= opts_.maxUseDepth) {
        reportError({1, 1, 1}, "Se excedió la profundidad máxima de composición 'use' (" +
                               std::to_string(opts_.maxUseDepth) + ").");
        return;
    }

    std::string prevFile = currentFile_;
    currentFile_ = program.sourcePath.string();
    activeStack_.push_back(id);

    for (const auto& stmt : program.statements) {
        if (aborted_) {
            break;
        }
        if (stmt) {
            execStmt(*stmt, env, currentRoot);
        }
    }

    activeStack_.pop_back();
    currentFile_ = std::move(prevFile);
}

void Evaluator::execStmt(const Stmt& stmt,
                         Environment& env,
                         const fs::path& currentRoot) {
    if (aborted_) {
        return;
    }

    if (const auto* s = dynamic_cast<const DirStmt*>(&stmt)) {
        std::string rel = evalExpr(*s->path, env, currentRoot).asString();
        if (aborted_) return;
        fs::path full = (rel == "." || rel.empty()) ? currentRoot : (currentRoot / rel);
        allWritesSucceeded_ &= fs_helper::ensureDirectory(full, opts_.writeOpts.silent);
        return;
    }

    if (const auto* s = dynamic_cast<const EmptyFileStmt*>(&stmt)) {
        std::string rel = evalExpr(*s->targetPath, env, currentRoot).asString();
        if (aborted_) return;
        fs::path full = currentRoot / rel;
        allWritesSucceeded_ &= fs_helper::writeFile(full, "", opts_.writeOpts);
        return;
    }

    if (const auto* s = dynamic_cast<const FileStmt*>(&stmt)) {
        std::string target = evalExpr(*s->targetPath, env, currentRoot).asString();
        std::string tplId  = evalExpr(*s->templateId, env, currentRoot).asString();
        if (aborted_) return;

        tplb::TemplateVars vars = env.flattenToTemplateVars();
        for (const auto& arg : s->vars) {
            Value v = evalExpr(*arg.value, env, currentRoot);
            if (aborted_) return;
            vars[arg.name] = v.asString();
        }

        auto rendered = tplb::renderTemplate(tplId, vars);
        if (!rendered) {
            allWritesSucceeded_ = false;
            return;
        }

        fs::path full = (currentRoot == ".") ? fs::path(target) : (currentRoot / target);
        allWritesSucceeded_ &= fs_helper::writeFile(full, *rendered, opts_.writeOpts);
        return;
    }

    if (const auto* s = dynamic_cast<const UseStmt*>(&stmt)) {
        std::string genId = evalExpr(*s->generatorId, env, currentRoot).asString();
        if (aborted_) return;

        fs::path nextRoot = currentRoot;
        if (s->subDir) {
            std::string sub = evalExpr(*s->subDir, env, currentRoot).asString();
            if (aborted_) return;
            if (!sub.empty() && sub != ".") {
                nextRoot = (currentRoot == ".") ? fs::path(sub) : (currentRoot / sub);
            }
        }

        if (!opts_.resolveGenerator) {
            reportError(s->span, "No hay un resolvedor de generadores configurado para 'use(" + genId + ")'.");
            return;
        }

        auto subProgram = opts_.resolveGenerator(genId);
        if (!subProgram) {
            reportError(s->span, "No se encontró el generador .tplbg '" + genId + "' referenciado en 'use'.");
            return;
        }

        Environment childEnv(&env);
        for (const auto& arg : s->vars) {
            Value v = evalExpr(*arg.value, env, currentRoot);
            if (aborted_) return;
            childEnv.define(arg.name, std::move(v));
        }

        // Si el sub-generador recibe un TARGET nuevo, recalculamos variables derivadas de fichero
        if (auto targetVal = childEnv.get("TARGET")) {
            if (targetVal->asString() != (env.get("TARGET") ? env.get("TARGET")->asString() : "")) {
                populateFileContext(childEnv, nextRoot, fs::path(targetVal->asString()), subProgram->meta.defaultExt);
                // Reaplicamos explícitamente los overrides del llamador
                for (const auto& arg : s->vars) {
                    Value v = evalExpr(*arg.value, env, currentRoot);
                    childEnv.define(arg.name, std::move(v));
                }
            }
        }

        execProgram(*subProgram, childEnv, nextRoot);
        return;
    }

    if (const auto* s = dynamic_cast<const NextStepStmt*>(&stmt)) {
        std::string step = evalExpr(*s->text, env, currentRoot).asString();
        if (!aborted_ && !step.empty()) {
            nextSteps_.push_back(std::move(step));
        }
        return;
    }

    if (const auto* s = dynamic_cast<const VarDeclStmt*>(&stmt)) {
        Value val = Value::defaultFor(s->type);
        if (s->initializer) {
            val = evalExpr(*s->initializer, env, currentRoot).coercedTo(s->type);
            if (aborted_) return;
        }
        env.define(s->name, std::move(val));
        return;
    }

    if (const auto* s = dynamic_cast<const ExprStmt*>(&stmt)) {
        evalExpr(*s->expr, env, currentRoot);
        return;
    }

    if (const auto* s = dynamic_cast<const BlockStmt*>(&stmt)) {
        Environment blockEnv(&env);
        for (const auto& inner : s->statements) {
            if (aborted_) break;
            if (inner) {
                execStmt(*inner, blockEnv, currentRoot);
            }
        }
        return;
    }

    if (const auto* s = dynamic_cast<const IfStmt*>(&stmt)) {
        Value cond = evalExpr(*s->condition, env, currentRoot);
        if (aborted_) return;
        if (cond.asBool()) {
            execStmt(*s->thenBranch, env, currentRoot);
        } else if (s->elseBranch) {
            execStmt(*s->elseBranch, env, currentRoot);
        }
        return;
    }

    if (const auto* s = dynamic_cast<const ForStmt*>(&stmt)) {
        Environment loopEnv(&env);
        if (s->init) {
            execStmt(*s->init, loopEnv, currentRoot);
            if (aborted_) return;
        }

        int iterations = 0;
        while (!aborted_) {
            if (s->condition) {
                Value cond = evalExpr(*s->condition, loopEnv, currentRoot);
                if (aborted_ || !cond.asBool()) {
                    break;
                }
            }
            if (++iterations > opts_.maxLoopIterations) {
                reportError(s->span, "El bucle 'for' excedió el límite de seguridad (" +
                                     std::to_string(opts_.maxLoopIterations) + " iteraciones).");
                return;
            }

            execStmt(*s->body, loopEnv, currentRoot);
            if (aborted_) return;

            if (s->step) {
                evalExpr(*s->step, loopEnv, currentRoot);
            }
        }
        return;
    }
}

Value Evaluator::evalExpr(const Expr& expr,
                          Environment& env,
                          const fs::path& currentRoot) {
    if (aborted_) {
        return Value();
    }

    if (const auto* e = dynamic_cast<const LiteralExpr*>(&expr)) {
        Value val = Value::fromLiteral(e->value);
        if (e->interpolate && val.isString()) {
            std::string rendered = tplb::renderText(val.asString(), env.flattenToTemplateVars());
            return Value(std::move(rendered));
        }
        return val;
    }

    if (const auto* e = dynamic_cast<const VarExpr*>(&expr)) {
        auto found = env.get(e->name);
        if (!found) {
            reportError(e->span, "Variable no definida: '" + e->name + "'.");
            return Value();
        }
        return *found;
    }

    if (const auto* e = dynamic_cast<const UnaryExpr*>(&expr)) {
        return evalUnary(*e, env, currentRoot);
    }

    if (const auto* e = dynamic_cast<const PostfixExpr*>(&expr)) {
        return evalPostfix(*e, env);
    }

    if (const auto* e = dynamic_cast<const BinaryExpr*>(&expr)) {
        return evalBinary(*e, env, currentRoot);
    }

    if (const auto* e = dynamic_cast<const AssignExpr*>(&expr)) {
        return evalAssign(*e, env, currentRoot);
    }

    if (const auto* e = dynamic_cast<const CallExpr*>(&expr)) {
        return evalCall(*e, env, currentRoot);
    }

    return Value();
}

Value Evaluator::evalUnary(const UnaryExpr& expr,
                           Environment& env,
                           const fs::path& currentRoot) {
    if (expr.op == TokenKind::PlusPlus || expr.op == TokenKind::MinusMinus) {
        const auto* var = dynamic_cast<const VarExpr*>(expr.operand.get());
        if (!var) {
            reportError(expr.span, "El operador prefijo '++'/'--' requiere una variable.");
            return Value();
        }
        auto existing = env.get(var->name);
        if (!existing) {
            reportError(expr.span, "Variable no definida: '" + var->name + "'.");
            return Value();
        }
        std::int64_t nextVal = existing->asInt() + (expr.op == TokenKind::PlusPlus ? 1 : -1);
        env.assign(var->name, Value(nextVal));
        return Value(nextVal);
    }

    Value v = evalExpr(*expr.operand, env, currentRoot);
    if (aborted_) return Value();

    if (expr.op == TokenKind::Minus) {
        return Value(-v.asInt());
    }
    if (expr.op == TokenKind::Bang) {
        return Value(!v.asBool());
    }
    return v;
}

Value Evaluator::evalPostfix(const PostfixExpr& expr, Environment& env) {
    auto existing = env.get(expr.varName);
    if (!existing) {
        reportError(expr.span, "Variable no definida: '" + expr.varName + "'.");
        return Value();
    }
    std::int64_t oldVal = existing->asInt();
    std::int64_t newVal = oldVal + (expr.op == TokenKind::PlusPlus ? 1 : -1);
    env.assign(expr.varName, Value(newVal));
    return Value(oldVal);
}

Value Evaluator::evalBinary(const BinaryExpr& expr,
                            Environment& env,
                            const fs::path& currentRoot) {
    // Cortocircuito para && y ||
    if (expr.op == TokenKind::AmpAmp) {
        Value lhs = evalExpr(*expr.left, env, currentRoot);
        if (aborted_ || !lhs.asBool()) return Value(false);
        return Value(evalExpr(*expr.right, env, currentRoot).asBool());
    }
    if (expr.op == TokenKind::PipePipe) {
        Value lhs = evalExpr(*expr.left, env, currentRoot);
        if (aborted_ || lhs.asBool()) return Value(true);
        return Value(evalExpr(*expr.right, env, currentRoot).asBool());
    }

    Value lhs = evalExpr(*expr.left, env, currentRoot);
    if (aborted_) return Value();
    Value rhs = evalExpr(*expr.right, env, currentRoot);
    if (aborted_) return Value();

    switch (expr.op) {
        case TokenKind::Plus:
            if (lhs.isString() || rhs.isString()) {
                return Value(lhs.asString() + rhs.asString());
            }
            return Value(lhs.asInt() + rhs.asInt());

        case TokenKind::Minus:
            return Value(lhs.asInt() - rhs.asInt());

        case TokenKind::Star:
            return Value(lhs.asInt() * rhs.asInt());

        case TokenKind::Slash: {
            std::int64_t denom = rhs.asInt();
            if (denom == 0) {
                reportError(expr.span, "División por cero en expresión.");
                return Value(std::int64_t{0});
            }
            return Value(lhs.asInt() / denom);
        }

        case TokenKind::Percent: {
            std::int64_t denom = rhs.asInt();
            if (denom == 0) {
                reportError(expr.span, "Módulo por cero en expresión.");
                return Value(std::int64_t{0});
            }
            return Value(lhs.asInt() % denom);
        }

        case TokenKind::EqualEqual:   return Value(lhs.equals(rhs));
        case TokenKind::BangEqual:    return Value(!lhs.equals(rhs));
        case TokenKind::Less:
            if (lhs.isString() && rhs.isString()) return Value(lhs.asString() < rhs.asString());
            return Value(lhs.asInt() < rhs.asInt());
        case TokenKind::LessEqual:
            if (lhs.isString() && rhs.isString()) return Value(lhs.asString() <= rhs.asString());
            return Value(lhs.asInt() <= rhs.asInt());
        case TokenKind::Greater:
            if (lhs.isString() && rhs.isString()) return Value(lhs.asString() > rhs.asString());
            return Value(lhs.asInt() > rhs.asInt());
        case TokenKind::GreaterEqual:
            if (lhs.isString() && rhs.isString()) return Value(lhs.asString() >= rhs.asString());
            return Value(lhs.asInt() >= rhs.asInt());

        default:
            reportError(expr.span, "Operador binario no soportado.");
            return Value();
    }
}

Value Evaluator::evalAssign(const AssignExpr& expr,
                            Environment& env,
                            const fs::path& currentRoot) {
    Value rhs = evalExpr(*expr.value, env, currentRoot);
    if (aborted_) return Value();

    auto existing = env.get(expr.varName);
    if (!existing) {
        reportError(expr.span, "No se puede asignar a la variable no declarada '" + expr.varName + "'.");
        return Value();
    }

    Value result = rhs;
    if (expr.op == TokenKind::PlusEqual) {
        if (existing->isString() || rhs.isString()) {
            result = Value(existing->asString() + rhs.asString());
        } else {
            result = Value(existing->asInt() + rhs.asInt());
        }
    } else if (expr.op == TokenKind::MinusEqual) {
        result = Value(existing->asInt() - rhs.asInt());
    }

    env.assign(expr.varName, result);
    return result;
}

Value Evaluator::evalCall(const CallExpr& expr,
                          Environment& env,
                          const fs::path& currentRoot) {
    std::vector<Value> args;
    args.reserve(expr.args.size());
    for (const auto& argExpr : expr.args) {
        args.push_back(evalExpr(*argExpr, env, currentRoot));
        if (aborted_) return Value();
    }

    const std::string& fn = expr.callee;

    if (fn == "defined" && args.size() == 1) {
        return Value(env.contains(args[0].asString()));
    }
    if (fn == "lower" && args.size() == 1) {
        return Value(str::toLower(args[0].asString()));
    }
    if (fn == "upper" && args.size() == 1) {
        return Value(str::toUpper(args[0].asString()));
    }
    if (fn == "to_string" && args.size() == 1) {
        return Value(args[0].asString());
    }
    if (fn == "to_int" && (args.size() == 1 || args.size() == 2)) {
        if (args[0].isInt() || args[0].isBool()) {
            return Value(args[0].asInt());
        }
        const std::string s = str::trim(args[0].asString());
        if (s.empty() && args.size() == 2) {
            return Value(args[1].asInt());
        }
        char* endPtr = nullptr;
        long long parsed = std::strtoll(s.c_str(), &endPtr, 10);
        if (endPtr == s.c_str() || *endPtr != '\0') {
            if (args.size() == 2) {
                return Value(args[1].asInt());
            }
            return Value(std::int64_t{0});
        }
        return Value(static_cast<std::int64_t>(parsed));
    }
    if (fn == "guard" && args.size() == 1) {
        return Value(str::makeIncludeGuard(fs::path(args[0].asString())));
    }
    if (fn == "sanitize" && args.size() == 1) {
        return Value(str::sanitizeIdentifier(args[0].asString()));
    }
    if (fn == "is_class" && args.size() == 1) {
        return Value(str::looksLikeClassName(args[0].asString()));
    }
    if (fn == "stem" && args.size() == 1) {
        return Value(fs::path(args[0].asString()).stem().string());
    }
    if (fn == "ext" && args.size() == 1) {
        return Value(str::toLower(fs::path(args[0].asString()).extension().string()));
    }
    if (fn == "exists" && args.size() == 1) {
        std::error_code ec;
        fs::path full = (currentRoot == ".")
            ? fs::path(args[0].asString())
            : (currentRoot / args[0].asString());
        return Value(fs::exists(full, ec));
    }

    reportError(expr.span, "Función desconocida o número incorrecto de argumentos: '" + fn + "'.");
    return Value();
}

} // namespace gen::engine
