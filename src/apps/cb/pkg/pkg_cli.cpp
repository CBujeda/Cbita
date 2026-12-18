// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "pkg/pkg_cli.hpp"

#include <cctype>
#include <iomanip>
#include <iostream>
#include <string>

#include "pkg/local_cleaner.hpp"

namespace fs = std::filesystem;

namespace cb::pkg {

namespace {

bool askConfirmation(const std::string& prompt) {
    std::cout << prompt << " [s/N]: " << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) {
        return false;
    }
    for (char& c : line) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return line == "s" || line == "si" || line == "sí" || line == "y" || line == "yes";
}

int runLocalStatus(const fs::path& binDir) {
    if (isSystemBinDir(binDir)) {
        std::cout << "Aviso: 'cb' se está ejecutando desde un directorio del sistema ("
                  << binDir.string() << ").\n";
    }

    const auto apps = inspectLocalApps(binDir);
    std::cout << "\n=== APPS LOCALES EN " << binDir.string() << " ===\n";
    if (apps.empty()) {
        std::cout << "No se encontraron ejecutables en el directorio local.\n\n";
        return 0;
    }

    std::cout << std::left
              << "  " << std::setw(14) << "APP"
              << std::setw(24) << "SISTEMA"
              << std::setw(18) << "ORIGEN"
              << "ESTADO\n";
    std::cout << "  " << std::string(74, '-') << '\n';

    for (const auto& app : apps) {
        std::string sysCol = app.hasSystemBinary ? app.systemPath.string() : "-";
        std::string originCol = app.hasSystemBinary ? app.packageName : "-";
        std::string stateCol = "solo local";

        if (app.hasSystemBinary) {
            if (app.isSelf) {
                stateCol = "en uso (cb actual)";
            } else if (app.isCbitaSystemApp) {
                stateCol = "duplicado (limpiable)";
            } else {
                stateCol = "colisión con binario externo";
            }
        }

        std::cout << "  " << std::left
                  << std::setw(14) << app.name
                  << std::setw(24) << sysCol
                  << std::setw(18) << originCol
                  << stateCol << '\n';
    }
    std::cout << '\n';
    return 0;
}

int runLocalClean(const fs::path& binDir, const std::vector<std::string_view>& args) {
    LocalCleanOptions opts;
    bool assumeYes = false;

    for (std::string_view arg : args) {
        if (arg == "--dry-run") {
            opts.dryRun = true;
        } else if (arg == "--yes" || arg == "-y") {
            assumeYes = true;
        } else if (arg == "--with-assets") {
            opts.withAssets = true;
        } else if (arg == "-h" || arg == "--help") {
            printPkgHelp();
            return 0;
        } else {
            std::cerr << "Opción desconocida para 'cb pkg local clean': " << arg << '\n';
            return 1;
        }
    }

    if (isSystemBinDir(binDir)) {
        std::cerr << "Abortado por seguridad: '" << binDir.string()
                  << "' es un directorio de binarios del sistema.\n";
        return 1;
    }

    const auto apps = inspectLocalApps(binDir);
    std::vector<LocalAppStatus> candidates;
    for (const auto& app : apps) {
        if (app.isCleanable()) {
            candidates.push_back(app);
        }
    }

    if (candidates.empty()) {
        std::cout << "No hay binarios locales de Cbita duplicados con el sistema.\n";
        for (const auto& app : apps) {
            if (app.hasSystemBinary && app.isSelf) {
                std::cout << "  - Omitido '" << app.name << "' (es el binario actual en ejecución).\n";
            } else if (app.hasSystemBinary && !app.isCbitaSystemApp) {
                std::cout << "  - Omitido '" << app.name << "' (" << app.systemPath.string()
                          << " no pertenece a Cbita).\n";
            }
        }
        return 0;
    }

    std::cout << (opts.dryRun ? "Vista previa (dry-run), se eliminarían:\n"
                              : "Se eliminarán los siguientes binarios locales (ya instalados en el sistema):\n");
    for (const auto& app : candidates) {
        std::cout << "  - " << app.localPath.string()
                  << "  ->  sistema: " << app.systemPath.string()
                  << " [" << app.packageName << "]\n";
        if (opts.withAssets) {
            const fs::path assetsDir = binDir / "assets" / app.name;
            std::error_code ec;
            if (fs::exists(assetsDir, ec) && !ec) {
                std::cout << "  - " << assetsDir.string() << " (assets)\n";
            }
        }
    }

    if (!opts.dryRun && !assumeYes) {
        if (!askConfirmation("¿Continuar?")) {
            std::cout << "Operación cancelada.\n";
            return 0;
        }
    }

    const LocalCleanResult res = cleanLocalDuplicates(binDir, apps, opts);
    if (!opts.dryRun) {
        for (const auto& p : res.removedBinaries) {
            std::cout << "Eliminado: " << p << '\n';
        }
        for (const auto& p : res.removedAssets) {
            std::cout << "Eliminado (assets): " << p << '\n';
        }
        for (const auto& p : res.refreshedCompletions) {
            std::cout << "Autocompletado actualizado: " << p << '\n';
        }
    }
    for (const auto& name : res.skippedSelf) {
        std::cout << "Omitido: '" << name << "' (en ejecución).\n";
    }
    for (const auto& name : res.skippedForeign) {
        std::cout << "Omitido: '" << name << "' (el binario del sistema no es de Cbita).\n";
    }

    if (!res.ok) {
        std::cerr << "Error: " << res.errorMessage << '\n';
        return 1;
    }
    return 0;
}

} // namespace

void printPkgHelp() {
    std::cout << "Uso: cb pkg <subcomando> [opciones]\n\n"
              << "Subcomandos disponibles:\n"
              << "  local [status]        Lista ejecutables de bin/ y detecta duplicados en el sistema\n"
              << "  local clean [opts]    Elimina de bin/ las apps de Cbita ya instaladas en el sistema\n"
              << "                          --dry-run      Muestra qué se eliminaría sin borrar nada\n"
              << "                          -y, --yes      No pedir confirmación\n"
              << "                          --with-assets  Elimina también bin/assets/<app>\n"
              << "  help                  Muestra esta ayuda\n";
}

Utils::CommandDef buildPkgCompletion() {
    Utils::CommandDef cleanDef;
    cleanDef.name = "clean";
    cleanDef.description = "Elimina de bin/ apps de Cbita ya instaladas en el sistema";
    cleanDef.valueSuggestions = {"--dry-run", "--yes", "--with-assets"};

    Utils::CommandDef statusDef;
    statusDef.name = "status";
    statusDef.description = "Muestra ejecutables locales y duplicados con el sistema";

    Utils::CommandDef localDef;
    localDef.name = "local";
    localDef.description = "Gestiona los binarios locales en bin/";
    localDef.subcommands = {std::move(statusDef), std::move(cleanDef)};

    Utils::CommandDef pkgDef;
    pkgDef.name = "pkg";
    pkgDef.description = "Gestiona paquetes y binarios locales de Cbita";
    pkgDef.subcommands = {std::move(localDef)};
    return pkgDef;
}

int handlePkgCommand(const fs::path& binDir, const std::vector<std::string_view>& args) {
    if (args.empty() || args[0] == "help" || args[0] == "-h" || args[0] == "--help") {
        printPkgHelp();
        return 0;
    }

    if (args[0] == "local") {
        if (args.size() == 1 || args[1] == "status") {
            return runLocalStatus(binDir);
        }
        if (args[1] == "clean") {
            std::vector<std::string_view> rest(args.begin() + 2, args.end());
            return runLocalClean(binDir, rest);
        }
        std::cerr << "Subcomando desconocido para 'cb pkg local': " << args[1] << '\n';
        printPkgHelp();
        return 1;
    }

    std::cerr << "Subcomando desconocido para 'cb pkg': " << args[0] << '\n';
    printPkgHelp();
    return 1;
}

} // namespace cb::pkg
