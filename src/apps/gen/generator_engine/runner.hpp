// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GEN_ENGINE_RUNNER_HPP
#define CBITA_GEN_ENGINE_RUNNER_HPP

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "core/fs_helper.hpp"
#include "generator_engine/loader/generator_loader.hpp"

namespace gen::engine {

bool runFileGenerator(const GeneratorEntry& entry,
                      const std::vector<std::string_view>& positionalArgs,
                      const WriteOptions& opts);

bool runFileGeneratorByFilename(const std::filesystem::path& targetPath,
                                const WriteOptions& opts);

bool runProjectGenerator(const GeneratorEntry& entry,
                         const std::filesystem::path& rootDir,
                         std::string_view explicitName,
                         const std::vector<std::string>& extraArgs,
                         const WriteOptions& opts);

} // namespace gen::engine

#endif // CBITA_GEN_ENGINE_RUNNER_HPP
