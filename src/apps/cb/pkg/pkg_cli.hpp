// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_CB_PKG_CLI_HPP
#define CBITA_CB_PKG_CLI_HPP

#include <filesystem>
#include <string_view>
#include <vector>

#include "utils/cliCompletion.hpp"

namespace cb::pkg {

void printPkgHelp();

Utils::CommandDef buildPkgCompletion();

int handlePkgCommand(const std::filesystem::path& binDir,
                     const std::vector<std::string_view>& args);

} // namespace cb::pkg

#endif // CBITA_CB_PKG_CLI_HPP
