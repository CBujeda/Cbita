// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "template_engine/template_loader.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <system_error>

#include "core/color.hpp"
#include "template_engine/template_renderer.hpp"
#include "template_engine/tplb_parser.hpp"
#include "utils/exeInfo.hpp"

namespace fs = std::filesystem;

namespace gen::tplb {

namespace {

constexpr std::string_view kTemplateExtension = ".tplb";

bool isValidTemplatesDir(const fs::path& dir) {
    std::error_code ec;
    return !dir.empty() && fs::exists(dir, ec) && fs::is_directory(dir, ec);
}

} // namespace

fs::path templatesRootDir() {
    if (const char* envPath = std::getenv("CBITA_GEN_TEMPLATES")) {
        fs::path custom(envPath);
        if (isValidTemplatesDir(custom)) {
            return custom;
        }
    }

    const fs::path exeDir = Utils::obtenerCarpetaMadre();
    const fs::path binAssets = exeDir / "assets" / "gen" / "templates";
    if (isValidTemplatesDir(binAssets)) {
        return binAssets;
    }

    const fs::path srcFallback = exeDir.parent_path() / "src" / "apps" / "gen" / "assets" / "templates";
    if (isValidTemplatesDir(srcFallback)) {
        return srcFallback;
    }

#ifdef CBITA_GEN_DATADIR
    const fs::path configuredDataDir = fs::path(CBITA_GEN_DATADIR) / "templates";
    if (isValidTemplatesDir(configuredDataDir)) {
        return configuredDataDir;
    }
#endif

    const fs::path shareFallback = exeDir.parent_path() / "share" / "cbita-gen" / "templates";
    if (isValidTemplatesDir(shareFallback)) {
        return shareFallback;
    }

    return binAssets;
}

std::optional<TemplateDocument> loadTemplate(std::string_view templateId) {
    fs::path root = templatesRootDir();
    fs::path filePath = root / std::string(templateId);
    if (filePath.extension() != kTemplateExtension) {
        filePath += kTemplateExtension;
    }

    std::error_code ec;
    if (!fs::exists(filePath, ec)) {
        std::cerr << color::RED << "Error: " << color::RESET
                  << "No se encontró la plantilla '" << templateId
                  << "' en: " << filePath.string() << '\n';
        return std::nullopt;
    }

    auto doc = parseFile(filePath);
    if (!doc) {
        std::cerr << color::RED << "Error: " << color::RESET
                  << "Plantilla .tplb inválida (falta cabecera @tplb en la primera línea): "
                  << filePath.string() << '\n';
        return std::nullopt;
    }

    if (doc->meta.id.empty()) {
        doc->meta.id = std::string(templateId);
    }
    return doc;
}

std::optional<std::string> renderTemplate(std::string_view templateId,
                                          const TemplateVars& vars) {
    auto doc = loadTemplate(templateId);
    if (!doc) {
        return std::nullopt;
    }
    return renderDocument(*doc, vars);
}

std::vector<TemplateDocument> listAllTemplates() {
    std::vector<TemplateDocument> result;
    const fs::path root = templatesRootDir();

    std::error_code ec;
    if (!isValidTemplatesDir(root)) {
        return result;
    }

    for (const auto& entry : fs::recursive_directory_iterator(root, ec)) {
        if (!entry.is_regular_file(ec)) {
            continue;
        }
        if (entry.path().extension() != kTemplateExtension) {
            continue;
        }
        auto doc = parseFile(entry.path());
        if (!doc) {
            continue;
        }
        if (doc->meta.id.empty()) {
            fs::path rel = fs::relative(entry.path(), root, ec);
            rel.replace_extension("");
            doc->meta.id = rel.generic_string();
        }
        result.push_back(std::move(*doc));
    }

    std::sort(result.begin(), result.end(),
              [](const TemplateDocument& a, const TemplateDocument& b) {
                  return a.meta.id < b.meta.id;
              });

    return result;
}

} // namespace gen::tplb
