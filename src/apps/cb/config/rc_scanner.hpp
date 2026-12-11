// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_CB_CONFIG_RC_SCANNER_HPP
#define CBITA_CB_CONFIG_RC_SCANNER_HPP

#include <filesystem>
#include <string>
#include <vector>

#include "utils/cliCompletion.hpp"

namespace cb::config {

constexpr std::string_view kCbitaBlockStart = "# >>> Cbita >>>";
constexpr std::string_view kCbitaBlockEnd   = "# <<< Cbita <<<";

struct RcFileInfo {
    std::filesystem::path path;
    std::string displayName;
    Utils::ShellType shell = Utils::ShellType::Bash;
    bool exists = false;
    bool hasManagedBlock = false;
    bool hasBinPath = false;
    bool hasCompletion = false;
    bool isCurrentShell = false;
};

std::filesystem::path resolveHomeDir();
std::string formatPathForShell(const std::filesystem::path& targetPath,
                               const std::filesystem::path& homeDir);

std::vector<RcFileInfo> scanShellRcFiles(const std::filesystem::path& homeDir,
                                         const std::filesystem::path& binDir);

void refreshRcFileStatus(RcFileInfo& info,
                         const std::filesystem::path& homeDir,
                         const std::filesystem::path& binDir);

} // namespace cb::config

#endif // CBITA_CB_CONFIG_RC_SCANNER_HPP
