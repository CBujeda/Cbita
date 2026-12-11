// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_CB_CONFIG_COMPLETION_SETUP_HPP
#define CBITA_CB_CONFIG_COMPLETION_SETUP_HPP

#include <filesystem>
#include <string>
#include <vector>

#include "utils/cliCompletion.hpp"

namespace cb::config {

struct CompletionSetupResult {
    bool ok = false;
    std::filesystem::path filePath;
    std::string message;
};

std::vector<std::string> discoverCbitaExecutables(const std::filesystem::path& binDir);

std::filesystem::path completionFilePath(const std::filesystem::path& binDir,
                                         Utils::ShellType shell);

CompletionSetupResult generateCompletionFile(const std::filesystem::path& binDir,
                                             Utils::ShellType shell);

} // namespace cb::config

#endif // CBITA_CB_CONFIG_COMPLETION_SETUP_HPP
