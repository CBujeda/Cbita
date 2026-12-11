// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "generator_engine/runner.hpp"

#include <iostream>

#include "core/color.hpp"
#include "core/string_utils.hpp"
#include "generator_engine/runtime/evaluator.hpp"

namespace fs = std::filesystem;

namespace gen::engine {

namespace {

bool isOptionalArgsMode(const GeneratorMetadata& meta) {
    auto it = meta.fields.find("args");
    return it != meta.fields.end() && str::toLower(it->second) == "optional";
}

void printDiagnostics(const std::vector<Diagnostic>& diags) {
    for (const auto& d : diags) {
        std::cerr << color::RED << d.format() << color::RESET << '\n';
    }
}

ExecutionOptions makeExecOpts(const fs::path& rootDir, const WriteOptions& opts) {
    ExecutionOptions execOpts;
    execOpts.rootDir = rootDir;
    execOpts.writeOpts = opts;
    execOpts.resolveGenerator = [](std::string_view id) {
        return loadGeneratorById(id);
    };
    return execOpts;
}

} // namespace

bool runFileGenerator(const GeneratorEntry& entry,
                      const std::vector<std::string_view>& positionalArgs,
                      const WriteOptions& opts) {
    auto program = loadGeneratorFromFile(entry.sourcePath);
    if (!program) {
        return false;
    }

    Evaluator evaluator(makeExecOpts(".", opts));

    // Generadores como Makefile o gitignore aceptan argumentos opcionales en una única ejecución
    if (isOptionalArgsMode(entry.meta)) {
        std::vector<std::string> extra;
        extra.reserve(positionalArgs.size());
        for (std::string_view a : positionalArgs) {
            extra.emplace_back(a);
        }
        Environment env;
        Evaluator::populateFileContext(env, ".", fs::path(entry.meta.cmd), entry.meta.defaultExt, extra);
        ExecutionResult res = evaluator.execute(*program, env);
        printDiagnostics(res.diagnostics);
        return res.ok && res.allWritesSucceeded;
    }

    if (positionalArgs.empty()) {
        std::cerr << color::RED << "Error: " << color::RESET
                  << "'" << entry.meta.cmd << "' necesita al menos un nombre de archivo.\n";
        return false;
    }

    bool allOk = true;
    for (std::string_view target : positionalArgs) {
        Environment env;
        Evaluator::populateFileContext(env, ".", fs::path(target), entry.meta.defaultExt);
        ExecutionResult res = evaluator.execute(*program, env);
        printDiagnostics(res.diagnostics);
        allOk &= (res.ok && res.allWritesSucceeded);
    }
    return allOk;
}

bool runFileGeneratorByFilename(const fs::path& targetPath, const WriteOptions& opts) {
    auto entry = findFileGeneratorByFilename(targetPath.string());
    if (!entry) {
        std::cerr << color::RED << "Error: " << color::RESET
                  << "Ningún generador .tplbg soporta la extensión o nombre de '"
                  << targetPath.string() << "'.\n";
        return false;
    }

    auto program = loadGeneratorFromFile(entry->sourcePath);
    if (!program) {
        return false;
    }

    fs::path parentDir = targetPath.parent_path().empty() ? fs::path(".") : targetPath.parent_path();
    Evaluator evaluator(makeExecOpts(
        isOptionalArgsMode(entry->meta) ? parentDir : fs::path("."),
        opts));

    Environment env;
    Evaluator::populateFileContext(env, parentDir, targetPath, entry->meta.defaultExt);
    ExecutionResult res = evaluator.execute(*program, env);
    printDiagnostics(res.diagnostics);
    return res.ok && res.allWritesSucceeded;
}

bool runProjectGenerator(const GeneratorEntry& entry,
                         const fs::path& rootDir,
                         std::string_view explicitName,
                         const std::vector<std::string>& extraArgs,
                         const WriteOptions& opts) {
    auto program = loadGeneratorFromFile(entry.sourcePath);
    if (!program) {
        return false;
    }

    fs::path targetRoot = rootDir.empty() ? fs::path(".") : rootDir;
    std::string projectName = fs_helper::resolveProjectName(targetRoot, explicitName);

    std::cout << color::CYAN << "\nGenerando proyecto '" << projectName
              << "' (generador: " << entry.meta.id << ") en: "
              << targetRoot.string() << "\n" << color::RESET;

    bool ok = fs_helper::ensureDirectory(targetRoot, opts.silent);

    Environment env;
    Evaluator::populateProjectContext(env, targetRoot, projectName, extraArgs);

    Evaluator evaluator(makeExecOpts(targetRoot, opts));
    ExecutionResult res = evaluator.execute(*program, env);
    printDiagnostics(res.diagnostics);

    ok = ok && res.ok && res.allWritesSucceeded;

    std::cout << '\n';
    if (ok) {
        std::cout << color::GREEN << "Proyecto '" << projectName
                  << "' generado correctamente." << color::RESET << '\n';
    } else {
        std::cout << color::YELLOW
                  << "Proyecto generado con algunos elementos omitidos o con errores."
                  << color::RESET << '\n';
    }

    if (!res.nextSteps.empty()) {
        std::cout << color::GRAY << "Siguientes pasos:\n";
        if (targetRoot != ".") {
            std::cout << "  cd " << targetRoot.string() << '\n';
        }
        for (const auto& step : res.nextSteps) {
            std::cout << "  " << step << '\n';
        }
        std::cout << color::RESET;
    }

    return ok;
}

} // namespace gen::engine
