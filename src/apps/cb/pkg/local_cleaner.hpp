// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_CB_PKG_LOCAL_CLEANER_HPP
#define CBITA_CB_PKG_LOCAL_CLEANER_HPP

#include <filesystem>
#include <string>
#include <vector>

namespace cb::pkg {

struct LocalAppStatus {
    std::string name;
    std::filesystem::path localPath;
    std::filesystem::path systemPath;
    std::string packageName;
    bool hasSystemBinary = false;
    bool isCbitaSystemApp = false;
    bool isSelf = false;

    bool isCleanable() const {
        return hasSystemBinary && isCbitaSystemApp && !isSelf;
    }
};

struct LocalCleanOptions {
    bool dryRun = false;
    bool withAssets = false;
};

struct LocalCleanResult {
    bool ok = true;
    std::string errorMessage;
    std::vector<std::string> removedBinaries;
    std::vector<std::string> removedAssets;
    std::vector<std::string> refreshedCompletions;
    std::vector<std::string> skippedSelf;
    std::vector<std::string> skippedForeign;
};

bool isSystemBinDir(const std::filesystem::path& binDir);

std::filesystem::path currentExecutablePath();

std::vector<LocalAppStatus> inspectLocalApps(
    const std::filesystem::path& localBinDir,
    const std::filesystem::path& selfExe = currentExecutablePath());

LocalCleanResult cleanLocalDuplicates(
    const std::filesystem::path& localBinDir,
    const std::vector<LocalAppStatus>& apps,
    const LocalCleanOptions& opts);

} // namespace cb::pkg

#endif // CBITA_CB_PKG_LOCAL_CLEANER_HPP
