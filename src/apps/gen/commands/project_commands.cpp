// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "commands/project_commands.hpp"

#include <filesystem>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "core/color.hpp"
#include "core/fs_helper.hpp"
#include "generator_engine/loader/generator_loader.hpp"
#include "generator_engine/runner.hpp"
#include "template_engine/template_loader.hpp"

namespace gen::commands {

void registerProjectCommands(CommandRegistry& registry) {
    registry.registerCommand({
        "project", {"proyect", "proyecto"}, "project <tipo[/variante]> [nombre]",
        "Genera un proyecto completo usando archivos .tplbg (alias: proyect, proyecto)",
        "Proyectos y Build",
        [](const ParsedArgs& args) {
            if (args.positional.empty()) {
                std::cerr << color::RED << "Error: " << color::RESET
                          << "Debes indicar el tipo de proyecto.\n"
                          << "Uso: gen project <tipo[/variante]> [nombre] [args...]\n"
                          << "Proyectos disponibles:\n";
                for (const auto& p : engine::listProjectGenerators()) {
                    std::string display = (p.meta.variant == "main") ? p.meta.lang : p.meta.id;
                    std::cerr << "  - " << display << " (" << p.meta.id << "): "
                              << p.meta.description << '\n';
                }
                return 1;
            }

            const std::string_view spec = args.positional[0];
            auto entry = engine::findProjectGenerator(spec);
            if (!entry) {
                std::cerr << color::RED << "Error: " << color::RESET
                          << "No se encontró ningún generador de proyecto para '" << spec << "'.\n"
                          << "Usa 'gen generators' para ver todos los .tplbg disponibles.\n";
                return 1;
            }

            std::filesystem::path rootDir = ".";
            std::string_view explicitName;
            std::vector<std::string> extraArgs;

            if (args.positional.size() >= 2) {
                explicitName = args.positional[1];
                rootDir = std::filesystem::path(explicitName);
            }
            for (std::size_t i = 2; i < args.positional.size(); ++i) {
                extraArgs.emplace_back(args.positional[i]);
            }

            WriteOptions opts{args.force, false};
            return engine::runProjectGenerator(*entry, rootDir, explicitName, extraArgs, opts) ? 0 : 1;
        }
    });

    registry.registerCommand({
        "generators", {"list"}, "generators",
        "Lista todos los generadores .tplbg detectados y su metadata",
        "Proyectos y Build",
        [](const ParsedArgs&) {
            const auto root = engine::generatorsRootDir();
            const auto entries = engine::listAllGenerators();

            std::cout << color::CYAN << "\n=== GENERADORES .tplbg DETECTADOS ===\n" << color::RESET;
            std::cout << color::GRAY << "Directorio: " << root.string() << "\n\n" << color::RESET;

            if (entries.empty()) {
                std::cout << color::YELLOW << "No se encontraron archivos .tplbg.\n\n" << color::RESET;
                return 1;
            }

            std::cout << color::BLUE << std::left
                      << std::setw(22) << "ID"
                      << std::setw(10) << "KIND"
                      << std::setw(14) << "CMD"
                      << "DESCRIPCIÓN" << color::RESET << '\n';
            std::cout << color::GRAY << std::string(86, '-') << color::RESET << '\n';

            for (const auto& e : entries) {
                std::string cmdLabel = (e.meta.kind == "project")
                    ? ("project " + (e.meta.variant == "main" ? e.meta.lang : e.meta.id))
                    : e.meta.cmd;
                std::cout << color::GREEN << std::left << std::setw(22) << e.meta.id
                          << color::YELLOW << std::setw(10) << e.meta.kind
                          << color::CYAN << std::setw(14) << (e.meta.cmd.empty() ? "-" : e.meta.cmd)
                          << color::RESET << e.meta.description << '\n';
                (void)cmdLabel;
            }

            std::cout << color::GRAY << "\nTotal: " << entries.size()
                      << " generadores .tplbg cargados.\n\n" << color::RESET;
            return 0;
        }
    });

    registry.registerCommand({
        "templates", {}, "templates",
        "Lista todas las plantillas .tplb disponibles y su metadata",
        "Proyectos y Build",
        [](const ParsedArgs&) {
            const auto root = tplb::templatesRootDir();
            const auto docs = tplb::listAllTemplates();

            std::cout << color::CYAN << "\n=== PLANTILLAS .tplb DETECTADAS ===\n" << color::RESET;
            std::cout << color::GRAY << "Directorio: " << root.string() << "\n\n" << color::RESET;

            if (docs.empty()) {
                std::cout << color::YELLOW << "No se encontraron archivos .tplb.\n\n" << color::RESET;
                return 1;
            }

            std::cout << color::BLUE << std::left
                      << std::setw(26) << "ID"
                      << std::setw(10) << "LANG"
                      << std::setw(17) << "ROLE"
                      << "DESCRIPCIÓN" << color::RESET << '\n';
            std::cout << color::GRAY << std::string(86, '-') << color::RESET << '\n';

            for (const auto& doc : docs) {
                std::cout << color::GREEN << std::left << std::setw(26) << doc.meta.id
                          << color::YELLOW << std::setw(10) << doc.meta.lang
                          << color::CYAN << std::setw(17) << doc.meta.role
                          << color::RESET << doc.meta.description << '\n';
            }

            std::cout << color::GRAY << "\nTotal: " << docs.size()
                      << " plantillas cargadas.\n\n" << color::RESET;
            return 0;
        }
    });
}

} // namespace gen::commands
