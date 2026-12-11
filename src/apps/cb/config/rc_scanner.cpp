// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "config/rc_scanner.hpp"

#include <cstdlib>
#include <fstream>
#include <sstream>
#include <system_error>

namespace fs = std::filesystem;

namespace cb::config {

namespace {

struct RcCandidate {
    std::string relativePath;
    Utils::ShellType shell;
};

std::string readFileText(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) {
        return "";
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

} // namespace

fs::path resolveHomeDir() {
    if (const char* overrideHome = std::getenv("CBITA_HOME")) {
        if (*overrideHome != '\0') {
            return fs::path(overrideHome);
        }
    }
    if (const char* home = std::getenv("HOME")) {
        if (*home != '\0') {
            return fs::path(home);
        }
    }
    return fs::current_path();
}

std::string formatPathForShell(const fs::path& targetPath, const fs::path& homeDir) {
    std::error_code ec;
    fs::path normTarget = fs::weakly_canonical(targetPath, ec);
    if (ec) {
        normTarget = targetPath.lexically_normal();
    }
    ec.clear();
    fs::path normHome = fs::weakly_canonical(homeDir, ec);
    if (ec) {
        normHome = homeDir.lexically_normal();
    }

    const std::string targetStr = normTarget.generic_string();
    const std::string homeStr = normHome.generic_string();

    if (!homeStr.empty() && targetStr.rfind(homeStr + "/", 0) == 0) {
        return "$HOME/" + targetStr.substr(homeStr.size() + 1);
    }
    if (targetStr == homeStr) {
        return "$HOME";
    }
    return targetStr;
}

void refreshRcFileStatus(RcFileInfo& info,
                         const fs::path& homeDir,
                         const fs::path& binDir) {
    std::error_code ec;
    info.exists = fs::exists(info.path, ec) && fs::is_regular_file(info.path, ec);
    info.hasManagedBlock = false;
    info.hasBinPath = false;
    info.hasCompletion = false;

    if (!info.exists) {
        return;
    }

    const std::string content = readFileText(info.path);
    info.hasManagedBlock = (content.find(kCbitaBlockStart) != std::string::npos) &&
                           (content.find(kCbitaBlockEnd) != std::string::npos);

    const std::string shellBinPath = formatPathForShell(binDir, homeDir);
    const std::string absBinPath = binDir.generic_string();
    info.hasBinPath = (content.find(shellBinPath) != std::string::npos) ||
                      (content.find(absBinPath) != std::string::npos);

    info.hasCompletion = (content.find("cbita_completion.") != std::string::npos);
}

std::vector<RcFileInfo> scanShellRcFiles(const fs::path& homeDir,
                                         const fs::path& binDir) {
    const std::vector<RcCandidate> candidates = {
        {".bashrc",                Utils::ShellType::Bash},
        {".zshrc",                 Utils::ShellType::Zsh},
        {".bash_profile",          Utils::ShellType::Bash},
        {".kshrc",                 Utils::ShellType::Bash},
        {".mkshrc",                Utils::ShellType::Bash},
        {".ashrc",                 Utils::ShellType::Bash},
        {".profile",               Utils::ShellType::Bash},
        {".config/fish/config.fish", Utils::ShellType::Fish}
    };

    const Utils::ShellType activeShell = Utils::CliCompletion::detectCurrentShell();
    std::vector<RcFileInfo> found;

    for (const auto& candidate : candidates) {
        fs::path fullPath = homeDir / candidate.relativePath;
        std::error_code ec;
        if (!fs::exists(fullPath, ec) || !fs::is_regular_file(fullPath, ec)) {
            continue;
        }

        RcFileInfo info;
        info.path = fullPath;
        info.displayName = "~/" + candidate.relativePath;
        info.shell = candidate.shell;
        info.isCurrentShell = (candidate.shell == activeShell);
        refreshRcFileStatus(info, homeDir, binDir);
        found.push_back(std::move(info));
    }

    // Si no existiera ningún RC en $HOME, ofrecemos el correspondiente a la shell actual
    if (found.empty()) {
        RcFileInfo fallback;
        if (activeShell == Utils::ShellType::Zsh) {
            fallback.path = homeDir / ".zshrc";
            fallback.displayName = "~/.zshrc";
            fallback.shell = Utils::ShellType::Zsh;
        } else if (activeShell == Utils::ShellType::Fish) {
            fallback.path = homeDir / ".config" / "fish" / "config.fish";
            fallback.displayName = "~/.config/fish/config.fish";
            fallback.shell = Utils::ShellType::Fish;
        } else {
            fallback.path = homeDir / ".bashrc";
            fallback.displayName = "~/.bashrc";
            fallback.shell = Utils::ShellType::Bash;
        }
        fallback.isCurrentShell = true;
        refreshRcFileStatus(fallback, homeDir, binDir);
        found.push_back(std::move(fallback));
    }

    return found;
}

} // namespace cb::config
