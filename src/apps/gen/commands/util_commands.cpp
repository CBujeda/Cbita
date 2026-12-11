// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "commands/util_commands.hpp"

#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "core/color.hpp"
#include "generator_engine/loader/generator_loader.hpp"
#include "generators/password_generator.hpp"

namespace gen::commands {

void printHelp(const CommandRegistry& registry) {
    std::cout << color::CYAN
              << "\n==================== GEN - MOTOR DE PLANTILLAS (.tplb / .tplbg) ====================\n"
              << color::RESET;

    std::cout << color::GRAY
              << "Uso: gen <comando> [argumentos...] [-f|--force]\n"
              << "     gen <archivo.ext> [-f|--force]   (atajo automático por extensión)\n\n"
              << color::RESET;

    const std::vector<std::string> categories = {
        "Archivos base",
        "Proyectos y Build",
        "Utilidades"
    };

    for (const auto& category : categories) {
        std::cout << color::BLUE << "[" << category << "]\n" << color::RESET;
        for (const auto& cmd : registry.commands()) {
            if (cmd.category != category) {
                continue;
            }
            std::cout << "  " << color::GREEN << std::left << std::setw(36) << cmd.usage
                      << color::RESET << cmd.description << '\n';
        }
        std::cout << '\n';
    }

    std::cout << color::BLUE << "[Proyectos .tplbg detectados]\n" << color::RESET;
    for (const auto& p : engine::listProjectGenerators()) {
        std::string label = (p.meta.variant == "main") ? p.meta.lang : p.meta.id;
        std::cout << "  " << color::YELLOW << std::left << std::setw(18) << label
                  << color::RESET << p.meta.description << '\n';
    }

    std::cout << color::BLUE << "\n[Ejemplos]\n" << color::RESET
              << "  gen cpp main.cpp                  # Ejecuta generators/cpp/file.tplbg\n"
              << "  gen class Motor                   # Ejecuta generators/cpp/class.tplbg\n"
              << "  gen java Main.java                # Ejecuta generators/java/file.tplbg\n"
              << "  gen Makefile                      # Ejecuta generators/build/makefile.tplbg\n"
              << "  gen proyect cpp mi_app            # Ejecuta generators/cpp/main.tplbg\n"
              << "  gen generators                    # Lista todos los .tplbg detectados\n"
              << "  gen templates                     # Lista todos los .tplb detectados\n"
              << "  gen main.cpp                      # Atajo automático por extensión\n\n";
}

void registerUtilCommands(CommandRegistry& registry) {
    registry.registerCommand({
        "pass", {"password"}, "pass [longitud]",
        "Genera una contraseña aleatoria segura (por defecto 16 caracteres)",
        "Utilidades",
        [](const ParsedArgs& args) {
            std::size_t length = 16;
            if (!args.positional.empty()) {
                try {
                    long parsed = std::stol(std::string(args.positional[0]));
                    if (parsed < 4 || parsed > 128) {
                        std::cerr << color::YELLOW
                                  << "Aviso: longitud ajustada al rango [4, 128].\n"
                                  << color::RESET;
                    }
                    length = static_cast<std::size_t>(
                        parsed < 4 ? 4 : (parsed > 128 ? 128 : parsed));
                } catch (...) {
                    std::cerr << color::RED << "Error: " << color::RESET
                              << "La longitud debe ser un número entero.\n";
                    return 1;
                }
            }
            std::cout << "Tu nueva contraseña es: " << color::GREEN
                      << password_generator::generate(length) << color::RESET << '\n';
            return 0;
        }
    });

    registry.registerCommand({
        "help", {"-h", "--help"}, "help",
        "Muestra esta ayuda detallada",
        "Utilidades",
        [&registry](const ParsedArgs&) {
            printHelp(registry);
            return 0;
        }
    });
}

} // namespace gen::commands
