// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GEN_CORE_FS_HELPER_HPP
#define CBITA_GEN_CORE_FS_HELPER_HPP

#include <filesystem>
#include <string>
#include <string_view>

namespace gen {

struct WriteOptions {
    bool force = false;
    bool silent = false;
};

namespace fs_helper {

bool ensureDirectory(const std::filesystem::path& dir, bool silent = false);
bool writeFile(const std::filesystem::path& filePath,
               std::string_view content,
               const WriteOptions& opts = {});

std::filesystem::path ensureExtension(const std::filesystem::path& filePath,
                                      std::string_view expectedExt);
std::string resolveProjectName(const std::filesystem::path& rootDir,
                               std::string_view explicitName);

} // namespace fs_helper

} // namespace gen

#endif // CBITA_GEN_CORE_FS_HELPER_HPP
