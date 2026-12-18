// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include "config/completion_setup.hpp"
#include "config/config_tui.hpp"
#include "config/rc_manager.hpp"
#include "config/rc_scanner.hpp"
#include "pkg/pkg_cli.hpp"
#include "utils/cliCompletion.hpp"
#include "utils/exeInfo.hpp"
#include "utils/licenseInfo.hpp"
#include "version/v_checker.hpp"

namespace fs = std::filesystem;

namespace {

void printHelp(std::string_view programName) {
    std::cout << "Uso: " << programName << " <comando> [opciones]\n\n"
              << "Comandos disponibles:\n"
              << "  config                Abre el configurador interactivo (CbitUI) para RC, PATH y autocompletado\n"
              << "  config --status       Muestra los archivos RC detectados y el estado actual\n"
              << "  config --apply [opts] Aplica configuración en modo no interactivo:\n"
              << "                          --path / --no-path\n"
              << "                          --completion / --no-completion\n"
              << "                          --rc <archivo> (repetible; por defecto todos los detectados)\n"
              << "  config --remove       Elimina el bloque gestionado por Cbita de los RC detectados\n"
              << "  status                Alias de 'config --status'\n"
              << "  pkg local [status]    Detecta apps de bin/ duplicadas con el sistema\n"
              << "  pkg local clean       Elimina de bin/ las apps de Cbita ya instaladas en el sistema\n"
              << "  version               Muestra versión, autoría y licencia (usa '--get' para comprobar actualizaciones)\n"
              << "  help                  Muestra esta ayuda\n";
}

int printStatus(const fs::path& homeDir, const fs::path& binDir) {
    const auto rcFiles = cb::config::scanShellRcFiles(homeDir, binDir);
    const std::string shellBin = cb::config::formatPathForShell(binDir, homeDir);

    std::cout << "\n=== ESTADO DE CBITA ===\n"
              << "Directorio HOME : " << homeDir.string() << '\n'
              << "Directorio bin  : " << binDir.string() << " (" << shellBin << ")\n"
              << "CLI11.hpp       : "
              << (Utils::CliCompletion::isAvailable()
                      ? "Disponible (autocompletado activo)"
                      : "No disponible (coloca CLI11.hpp en include/CLI11.hpp y recompila)")
              << "\n\nArchivos RC detectados (" << rcFiles.size() << "):\n";

    for (const auto& rc : rcFiles) {
        std::cout << "  - " << rc.displayName
                  << " (" << Utils::CliCompletion::shellName(rc.shell) << ")"
                  << (rc.isCurrentShell ? " [shell actual]" : "")
                  << (rc.hasBinPath ? " [PATH OK]" : " [sin PATH]")
                  << (rc.hasCompletion ? " [COMP OK]" : " [sin COMP]")
                  << '\n';
    }
    std::cout << '\n';
    return 0;
}

int runApplyNonInteractive(const fs::path& homeDir,
                           const fs::path& binDir,
                           const std::vector<std::string_view>& args) {
    bool wantPath = true;
    bool wantCompletion = Utils::CliCompletion::isAvailable();
    std::vector<std::string> filterRcs;

    for (std::size_t i = 0; i < args.size(); ++i) {
        std::string_view a = args[i];
        if (a == "--path") {
            wantPath = true;
        } else if (a == "--no-path") {
            wantPath = false;
        } else if (a == "--completion") {
            wantCompletion = true;
        } else if (a == "--no-completion") {
            wantCompletion = false;
        } else if (a == "--rc" && i + 1 < args.size()) {
            filterRcs.emplace_back(args[++i]);
        }
    }

    if (wantCompletion && !Utils::CliCompletion::isAvailable()) {
        std::cerr << "Aviso: CLI11.hpp no está disponible; se omite el autocompletado.\n";
        wantCompletion = false;
    }

    auto rcFiles = cb::config::scanShellRcFiles(homeDir, binDir);
    bool allOk = true;
    int applied = 0;

    for (const auto& rc : rcFiles) {
        if (!filterRcs.empty()) {
            bool matched = false;
            for (const auto& f : filterRcs) {
                if (rc.displayName == f || rc.path.filename().string() == f || rc.path.string() == f) {
                    matched = true;
                    break;
                }
            }
            if (!matched) {
                continue;
            }
        }

        cb::config::RcApplyOptions opts;
        opts.addPath = wantPath;
        opts.addCompletion = wantCompletion;
        opts.binDir = binDir;
        opts.homeDir = homeDir;

        if (wantCompletion) {
            auto compRes = cb::config::generateCompletionFile(binDir, rc.shell);
            if (!compRes.ok) {
                std::cerr << "Error: " << compRes.message << '\n';
                allOk = false;
                continue;
            }
            opts.completionFile = compRes.filePath;
        }

        auto op = cb::config::applyToRcFile(rc, opts);
        std::cout << op.message << '\n';
        allOk &= op.ok;
        ++applied;
    }

    if (applied == 0) {
        std::cerr << "No se encontró ningún archivo RC coincidente.\n";
        return 1;
    }
    return allOk ? 0 : 1;
}

int runRemoveNonInteractive(const fs::path& homeDir, const fs::path& binDir) {
    auto rcFiles = cb::config::scanShellRcFiles(homeDir, binDir);
    bool allOk = true;
    for (const auto& rc : rcFiles) {
        auto op = cb::config::removeFromRcFile(rc);
        std::cout << op.message << '\n';
        allOk &= op.ok;
    }
    return allOk ? 0 : 1;
}

Utils::CliCompletion buildCompletion() {
    Utils::CliCompletion completion("cb", "Herramienta principal y configurador de entorno Cbita");

    Utils::CommandDef configDef;
    configDef.name = "config";
    configDef.description = "Configura PATH y autocompletado en ~/.bashrc, ~/.zshrc, etc.";
    configDef.valueSuggestions = {"--status", "--apply", "--remove"};
    completion.addCommand(std::move(configDef));

    completion.addCommand("status", "Muestra los archivos RC detectados y el estado actual");
    completion.addCommand(cb::pkg::buildPkgCompletion());
    completion.addCommand("version", "Muestra versión, autoría y licencia (o '--get' para comprobar actualizaciones)");
    completion.addCommand("help", "Muestra la ayuda");
    completion.addFlag("-h", "--help", "Muestra la ayuda");
    completion.addFlag("-v", "--version", "Muestra versión, autoría y licencia");
    return completion;
}

} // namespace

int main(int argc, char* argv[]) {
    const Utils::CliCompletion completion = buildCompletion();
    if (completion.handle(argc, argv)) {
        return 0;
    }

    if (argc < 2) {
        printHelp(argv[0]);
        return 0;
    }

    const std::string_view cmd = argv[1];
    const fs::path homeDir = cb::config::resolveHomeDir();
    const fs::path binDir = Utils::obtenerCarpetaMadre();

    if (cmd == "help" || cmd == "-h" || cmd == "--help") {
        printHelp(argv[0]);
        return 0;
    }

    if (cmd == "status") {
        return printStatus(homeDir, binDir);
    }

    if (cmd == "pkg") {
        std::vector<std::string_view> rest;
        for (int i = 2; i < argc; ++i) {
            rest.emplace_back(argv[i]);
        }
        return cb::pkg::handlePkgCommand(binDir, rest);
    }
    
    if (cmd == "config") {
        if (argc == 2) {
            return cb::config::runConfigTui(homeDir, binDir);
        }

        const std::string_view sub = argv[2];
        if (sub == "--status") {
            return printStatus(homeDir, binDir);
        }
        if (sub == "--remove") {
            return runRemoveNonInteractive(homeDir, binDir);
        }
        if (sub == "--apply") {
            std::vector<std::string_view> rest;
            for (int i = 3; i < argc; ++i) {
                rest.emplace_back(argv[i]);
            }
            return runApplyNonInteractive(homeDir, binDir, rest);
        }

        std::cerr << "Opción desconocida para 'cb config': " << sub << '\n';
        printHelp(argv[0]);
        return 1;
    }
    
    if (cmd == "-v" || cmd == "--version") {
        Utils::License::printVersionNotice("cb", "0.0.1");
        return 0;
    }

    if (cmd == "version") {
        if (argc >= 3 && std::string_view(argv[2]) == "--get") {
            cb_version_checker::Checker ckr;
            return 0;
        }
        Utils::License::printVersionNotice("cb", "0.0.1");
        return 0;
    }
    
    std::cerr << "Comando desconocido: '" << cmd << "'. Usa 'cb help' para ver las opciones.\n";
    return 1;
}
