// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "config/completion_setup.hpp"

#include <algorithm>
#include <system_error>

#include "utils/fileUtils.hpp"

namespace fs = std::filesystem;

namespace cb::config {

std::vector<std::string> discoverCbitaExecutables(const fs::path& binDir) {
    std::vector<std::string> apps;
    std::error_code ec;
    if (!fs::exists(binDir, ec) || !fs::is_directory(binDir, ec)) {
        return apps;
    }

    for (const auto& entry : fs::directory_iterator(binDir, ec)) {
        if (!entry.is_regular_file(ec)) {
            continue;
        }
        auto perms = fs::status(entry.path(), ec).permissions();
        if (!ec && (perms & fs::perms::owner_exec) != fs::perms::none) {
            apps.push_back(entry.path().filename().string());
        }
    }

    std::sort(apps.begin(), apps.end());
    return apps;
}

fs::path completionFilePath(const fs::path& binDir, Utils::ShellType shell) {
    std::string ext = "bash";
    if (shell == Utils::ShellType::Zsh) {
        ext = "zsh";
    } else if (shell == Utils::ShellType::Fish) {
        ext = "fish";
    }
    return binDir / "assets" / "completion" / ("cbita_completion." + ext);
}

CompletionSetupResult generateCompletionFile(const fs::path& binDir,
                                             Utils::ShellType shell) {
    CompletionSetupResult res;
    if (!Utils::CliCompletion::isAvailable()) {
        res.ok = false;
        res.message = "Autocompletado no disponible (CLI11.hpp no detectado al compilar).";
        return res;
    }

    std::vector<std::string> apps = discoverCbitaExecutables(binDir);
    if (apps.empty()) {
        apps = {"cb", "gen", "game", "ayuda"};
    }

    const std::string script = Utils::CliCompletion::generateMultiAppScript(shell, binDir, apps);
    if (script.empty()) {
        res.ok = false;
        res.message = "No se pudo generar el script de autocompletado.";
        return res;
    }

    res.filePath = completionFilePath(binDir, shell);
    std::error_code ec;
    fs::create_directories(res.filePath.parent_path(), ec);
    if (ec) {
        res.ok = false;
        res.message = "No se pudo crear el directorio de autocompletado: " + ec.message();
        return res;
    }

    if (!Utils::savefile(res.filePath.parent_path(), res.filePath.filename().string(), script)) {
        res.ok = false;
        res.message = "No se pudo guardar el archivo de autocompletado en " + res.filePath.string();
        return res;
    }

    res.ok = true;
    res.message = "Archivo de autocompletado generado en " + res.filePath.string();
    return res;
}

} // namespace cb::config
