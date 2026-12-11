// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "commands/gen_commands.hpp"
#include "core/color.hpp"
#include "core/command.hpp"
#include "core/fs_helper.hpp"
#include "generator_engine/loader/generator_loader.hpp"
#include "generator_engine/runner.hpp"
#include "utils/cliCompletion.hpp"
#include "utils/licenseInfo.hpp"

namespace {

Utils::CliCompletion buildCompletion(const gen::CommandRegistry& registry) {
    Utils::CliCompletion completion("gen", "Motor de plantillas .tplb y generadores .tplbg");

    // Recopilamos tipos y variantes de proyecto dinámicamente desde los .tplbg
    std::vector<std::string> projectSpecs;
    for (const auto& proj : gen::engine::listProjectGenerators()) {
        if (proj.meta.variant == "main" && !proj.meta.lang.empty()) {
            projectSpecs.push_back(proj.meta.lang);
        } else {
            projectSpecs.push_back(proj.meta.id);
        }
    }

    // Recopilamos sugerencias declaradas en los generadores `kind=file`
    std::unordered_map<std::string, std::vector<std::string>> fileSuggestions;
    for (const auto& entry : gen::engine::listFileGenerators()) {
        if (!entry.meta.cmd.empty() && !entry.meta.suggestions.empty()) {
            fileSuggestions[entry.meta.cmd] = entry.meta.suggestions;
        }
    }

    for (const auto& cmd : registry.commands()) {
        Utils::CommandDef def;
        def.name = cmd.name;
        def.description = cmd.description;
        def.aliases = cmd.aliases;

        if (cmd.name == "project") {
            def.valueSuggestions = projectSpecs;
        } else {
            auto sugIt = fileSuggestions.find(cmd.name);
            if (sugIt != fileSuggestions.end()) {
                def.valueSuggestions = sugIt->second;
            } else if (cmd.category == "Archivos base") {
                def.completeFiles = true;
            }
        }

        completion.addCommand(std::move(def));
    }

    completion.addFlag("-f", "--force", "Sobrescribe archivos existentes");
    completion.addFlag("-h", "--help", "Muestra la ayuda");
    completion.addFlag("-v", "--version", "Muestra versión, autoría y licencia");
    return completion;
}

} // namespace

int main(int argc, char* argv[]) {
    gen::CommandRegistry registry;
    gen::commands::registerAll(registry);

    const Utils::CliCompletion completion = buildCompletion(registry);
    if (completion.handle(argc, argv)) {
        return 0;
    }

    if (argc < 2) {
        std::cerr << "Falta el comando. Usa '" << argv[0] << " help' para ver las opciones.\n";
        return 1;
    }

    std::string_view requested = argv[1];
    if (requested == "-v" || requested == "--version") {
        Utils::License::printVersionNotice("gen", "1.2.0");
        return 0;
    }
    std::vector<std::string_view> remainingArgs;
    remainingArgs.reserve(static_cast<std::size_t>(argc - 2));
    for (int i = 2; i < argc; ++i) {
        remainingArgs.emplace_back(argv[i]);
    }

    if (registry.hasCommand(requested)) {
        return registry.dispatch(requested, remainingArgs);
    }

    // Atajo directo: `gen main.cpp`, `gen Persona.hpp`, `gen Main.java`, etc.
    if (gen::engine::findFileGeneratorByFilename(requested).has_value()) {
        std::vector<std::string_view> allFiles;
        allFiles.push_back(requested);
        allFiles.insert(allFiles.end(), remainingArgs.begin(), remainingArgs.end());

        gen::ParsedArgs parsed = gen::parseArgs(allFiles);
        gen::WriteOptions opts{parsed.force, false};
        bool allOk = true;
        for (std::string_view target : parsed.positional) {
            allOk &= gen::engine::runFileGeneratorByFilename(std::filesystem::path(target), opts);
        }
        return allOk ? 0 : 1;
    }

    std::cerr << gen::color::RED << "Comando desconocido: " << gen::color::RESET
              << "'" << requested << "'. Usa '" << argv[0] << " help' para ver las opciones.\n";
    return 1;
}
