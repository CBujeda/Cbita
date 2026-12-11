// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "commands/file_commands.hpp"

#include <filesystem>
#include <iostream>
#include <string>

#include "core/color.hpp"
#include "core/fs_helper.hpp"
#include "core/string_utils.hpp"
#include "generator_engine/loader/generator_loader.hpp"
#include "generator_engine/runner.hpp"

namespace gen::commands {

namespace {

std::string buildUsageForFileGenerator(const engine::GeneratorMetadata& meta) {
    auto it = meta.fields.find("args");
    if (it != meta.fields.end() && str::toLower(it->second) == "optional") {
        if (!meta.suggestions.empty()) {
            std::string opts;
            for (std::size_t i = 0; i < meta.suggestions.size(); ++i) {
                if (i > 0) opts += "|";
                opts += meta.suggestions[i];
            }
            return meta.cmd + " [" + opts + "] [...]";
        }
        return meta.cmd + " [opciones...]";
    }
    return meta.cmd + " <archivo...>";
}

std::string categoryForFileGenerator(const engine::GeneratorMetadata& meta) {
    auto it = meta.fields.find("args");
    if (it != meta.fields.end() && str::toLower(it->second) == "optional") {
        return "Proyectos y Build";
    }
    return "Archivos base";
}

} // namespace

void registerFileCommands(CommandRegistry& registry) {
    // Registro 100% dinámico de todos los generadores `kind=file` desde bin/assets/gen/generators/
    for (const auto& entry : engine::listFileGenerators()) {
        if (entry.meta.cmd.empty()) {
            continue;
        }
        registry.registerCommand({
            entry.meta.cmd,
            entry.meta.aliases,
            buildUsageForFileGenerator(entry.meta),
            entry.meta.description,
            categoryForFileGenerator(entry.meta),
            [entry](const ParsedArgs& args) {
                WriteOptions opts{args.force, false};
                return engine::runFileGenerator(entry, args.positional, opts) ? 0 : 1;
            }
        });
    }

    registry.registerCommand({
        "file", {}, "file <archivo.ext...>",
        "Detecta el generador .tplbg automáticamente por nombre o extensión",
        "Archivos base",
        [](const ParsedArgs& args) {
            if (args.positional.empty()) {
                std::cerr << color::RED << "Error: " << color::RESET
                          << "'file' necesita al menos un nombre de archivo.\n";
                return 1;
            }
            WriteOptions opts{args.force, false};
            bool allOk = true;
            for (std::string_view target : args.positional) {
                allOk &= engine::runFileGeneratorByFilename(std::filesystem::path(target), opts);
            }
            return allOk ? 0 : 1;
        }
    });
}

} // namespace gen::commands
