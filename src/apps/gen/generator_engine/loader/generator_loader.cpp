// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "generator_engine/loader/generator_loader.hpp"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <system_error>

#include "core/color.hpp"
#include "core/string_utils.hpp"
#include "generator_engine/lexer/lexer.hpp"
#include "generator_engine/parser/parser.hpp"
#include "utils/exeInfo.hpp"

namespace fs = std::filesystem;

namespace gen::engine {

namespace {

constexpr std::string_view kGeneratorExt = ".tplbg";

bool isValidDir(const fs::path& dir) {
    std::error_code ec;
    return !dir.empty() && fs::exists(dir, ec) && fs::is_directory(dir, ec);
}

std::string deriveIdFromPath(const fs::path& root, const fs::path& filePath) {
    std::error_code ec;
    fs::path rel = fs::relative(filePath, root, ec);
    if (ec) {
        rel = filePath.filename();
    }
    rel.replace_extension("");
    return rel.generic_string();
}

void fillDerivedMetadata(GeneratorMetadata& meta,
                         const fs::path& root,
                         const fs::path& filePath) {
    if (meta.id.empty()) {
        meta.id = deriveIdFromPath(root, filePath);
    }
    if (meta.kind.empty()) {
        meta.kind = "project";
    }
    std::size_t slash = meta.id.find('/');
    if (meta.lang.empty() && slash != std::string::npos) {
        meta.lang = str::toLower(meta.id.substr(0, slash));
    }
    if (meta.variant.empty()) {
        meta.variant = (slash != std::string::npos)
            ? str::toLower(meta.id.substr(slash + 1))
            : "main";
    }
}

std::optional<GeneratorMetadata> readMetadataQuick(const fs::path& root,
                                                   const fs::path& filePath) {
    std::ifstream in(filePath, std::ios::binary);
    if (!in.is_open()) {
        return std::nullopt;
    }

    std::string line;
    while (std::getline(in, line)) {
        std::string trimmed = str::trim(line);
        if (trimmed.empty() || trimmed[0] == '#') {
            continue;
        }
        if (trimmed.rfind("@tplbg", 0) != 0) {
            return std::nullopt;
        }
        GeneratorMetadata meta = Parser::parseMetadataHeader(trimmed);
        fillDerivedMetadata(meta, root, filePath);
        return meta;
    }
    return std::nullopt;
}

} // namespace

fs::path generatorsRootDir() {
    if (const char* envPath = std::getenv("CBITA_GEN_GENERATORS")) {
        fs::path custom(envPath);
        if (isValidDir(custom)) {
            return custom;
        }
    }

    const fs::path exeDir = Utils::obtenerCarpetaMadre();
    const fs::path binAssets = exeDir / "assets" / "gen" / "generators";
    if (isValidDir(binAssets)) {
        return binAssets;
    }

    const fs::path srcFallback = exeDir.parent_path() / "src" / "apps" / "gen" / "assets" / "generators";
    if (isValidDir(srcFallback)) {
        return srcFallback;
    }

#ifdef CBITA_GEN_DATADIR
    const fs::path configuredDataDir = fs::path(CBITA_GEN_DATADIR) / "generators";
    if (isValidDir(configuredDataDir)) {
        return configuredDataDir;
    }
#endif

    const fs::path shareFallback = exeDir.parent_path() / "share" / "cbita-gen" / "generators";
    if (isValidDir(shareFallback)) {
        return shareFallback;
    }

    return binAssets;
}

std::unique_ptr<GeneratorProgram> loadGeneratorFromFile(const fs::path& filePath) {
    std::ifstream in(filePath, std::ios::binary);
    if (!in.is_open()) {
        std::cerr << color::RED << "Error: " << color::RESET
                  << "No se pudo abrir el generador: " << filePath.string() << '\n';
        return nullptr;
    }

    std::ostringstream buffer;
    buffer << in.rdbuf();
    std::string source = buffer.str();

    Lexer lexer(source, filePath.string());
    LexResult lexRes = lexer.tokenize();
    if (!lexRes.ok()) {
        for (const auto& d : lexRes.diagnostics) {
            std::cerr << color::RED << d.format() << color::RESET << '\n';
        }
        return nullptr;
    }

    Parser parser(std::move(lexRes.tokens), filePath.string());
    ParseResult parseRes = parser.parse();
    if (!parseRes.ok()) {
        for (const auto& d : parseRes.diagnostics) {
            std::cerr << color::RED << d.format() << color::RESET << '\n';
        }
        return nullptr;
    }

    fillDerivedMetadata(parseRes.program->meta, generatorsRootDir(), filePath);
    return std::move(parseRes.program);
}

std::unique_ptr<GeneratorProgram> loadGeneratorById(std::string_view generatorId) {
    const fs::path root = generatorsRootDir();
    fs::path filePath = root / std::string(generatorId);
    if (filePath.extension() != kGeneratorExt) {
        filePath += kGeneratorExt;
    }

    std::error_code ec;
    if (fs::exists(filePath, ec) && fs::is_regular_file(filePath, ec)) {
        return loadGeneratorFromFile(filePath);
    }

    // Respaldo: buscar por metadata `id=` en caso de alias o ruta distinta
    for (const auto& entry : listAllGenerators()) {
        if (entry.meta.id == generatorId) {
            return loadGeneratorFromFile(entry.sourcePath);
        }
    }

    return nullptr;
}

std::vector<GeneratorEntry> listAllGenerators() {
    std::vector<GeneratorEntry> entries;
    const fs::path root = generatorsRootDir();
    std::error_code ec;
    if (!isValidDir(root)) {
        return entries;
    }

    for (const auto& entry : fs::recursive_directory_iterator(root, ec)) {
        if (!entry.is_regular_file(ec)) {
            continue;
        }
        if (entry.path().extension() != kGeneratorExt) {
            continue;
        }
        auto meta = readMetadataQuick(root, entry.path());
        if (!meta) {
            continue;
        }
        entries.push_back(GeneratorEntry{entry.path(), std::move(*meta)});
    }

    std::sort(entries.begin(), entries.end(),
              [](const GeneratorEntry& a, const GeneratorEntry& b) {
                  return a.meta.id < b.meta.id;
              });
    return entries;
}

std::vector<GeneratorEntry> listProjectGenerators() {
    std::vector<GeneratorEntry> out;
    for (auto& e : listAllGenerators()) {
        if (e.meta.kind == "project") {
            out.push_back(std::move(e));
        }
    }
    return out;
}

std::vector<GeneratorEntry> listFileGenerators() {
    std::vector<GeneratorEntry> out;
    for (auto& e : listAllGenerators()) {
        if (e.meta.kind == "file") {
            out.push_back(std::move(e));
        }
    }
    return out;
}

std::optional<GeneratorEntry> findProjectGenerator(std::string_view projectSpec) {
    std::string spec = str::toLower(projectSpec);
    // Soportamos tanto `cpp/variante` como `cpp:variante`
    std::replace(spec.begin(), spec.end(), ':', '/');

    const auto projects = listProjectGenerators();

    // 1. Coincidencia exacta por id (`cpp/main`, `cpp/ejercicios`)
    for (const auto& p : projects) {
        if (str::toLower(p.meta.id) == spec) {
            return p;
        }
    }

    // 2. Coincidencia por lenguaje -> variante `main` (`cpp` -> `cpp/main`)
    for (const auto& p : projects) {
        if (p.meta.variant == "main" && p.meta.lang == spec) {
            return p;
        }
    }

    // 3. Coincidencia por alias (`c++` -> `cpp/main`, `py` -> `python/main`)
    for (const auto& p : projects) {
        for (const auto& alias : p.meta.aliases) {
            if (str::toLower(alias) == spec) {
                return p;
            }
        }
    }

    return std::nullopt;
}

std::optional<GeneratorEntry> findFileGeneratorByFilename(std::string_view fileName) {
    fs::path p(fileName);
    std::string baseLower = str::toLower(p.filename().string());
    std::string extLower  = str::toLower(p.extension().string());

    for (const auto& entry : listFileGenerators()) {
        for (const auto& ext : entry.meta.extensions) {
            std::string lowerExt = str::toLower(ext);
            if (!lowerExt.empty() && (lowerExt == baseLower || (!extLower.empty() && lowerExt == extLower))) {
                return entry;
            }
        }
    }
    return std::nullopt;
}

} // namespace gen::engine
