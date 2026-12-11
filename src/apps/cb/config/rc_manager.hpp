// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_CB_CONFIG_RC_MANAGER_HPP
#define CBITA_CB_CONFIG_RC_MANAGER_HPP

#include <filesystem>
#include <string>

#include "config/rc_scanner.hpp"

namespace cb::config {

struct RcApplyOptions {
    bool addPath = true;
    bool addCompletion = false;
    std::filesystem::path binDir;
    std::filesystem::path homeDir;
    std::filesystem::path completionFile;
};

struct RcOperationResult {
    bool ok = false;
    bool modified = false;
    std::filesystem::path backupPath;
    std::string message;
};

RcOperationResult applyToRcFile(const RcFileInfo& rc, const RcApplyOptions& opts);
RcOperationResult removeFromRcFile(const RcFileInfo& rc);

} // namespace cb::config

#endif // CBITA_CB_CONFIG_RC_MANAGER_HPP
