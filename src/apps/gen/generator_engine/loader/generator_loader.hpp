// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GEN_ENGINE_LOADER_GENERATOR_LOADER_HPP
#define CBITA_GEN_ENGINE_LOADER_GENERATOR_LOADER_HPP

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "generator_engine/ast/ast.hpp"

namespace gen::engine {

struct GeneratorEntry {
    std::filesystem::path sourcePath;
    GeneratorMetadata meta;
};

std::filesystem::path generatorsRootDir();

std::unique_ptr<GeneratorProgram> loadGeneratorById(std::string_view generatorId);
std::unique_ptr<GeneratorProgram> loadGeneratorFromFile(const std::filesystem::path& filePath);

std::vector<GeneratorEntry> listAllGenerators();
std::vector<GeneratorEntry> listProjectGenerators();
std::vector<GeneratorEntry> listFileGenerators();

std::optional<GeneratorEntry> findProjectGenerator(std::string_view projectSpec);
std::optional<GeneratorEntry> findFileGeneratorByFilename(std::string_view fileName);

} // namespace gen::engine

#endif // CBITA_GEN_ENGINE_LOADER_GENERATOR_LOADER_HPP
