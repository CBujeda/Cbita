// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_CB_CONFIG_CONFIG_TUI_HPP
#define CBITA_CB_CONFIG_CONFIG_TUI_HPP

#include <filesystem>

namespace cb::config {

int runConfigTui(const std::filesystem::path& homeDir,
                 const std::filesystem::path& binDir);

} // namespace cb::config

#endif // CBITA_CB_CONFIG_CONFIG_TUI_HPP
