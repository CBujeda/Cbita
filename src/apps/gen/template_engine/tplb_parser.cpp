// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "template_engine/tplb_parser.hpp"

#include <fstream>
#include <sstream>

#include "core/string_utils.hpp"

namespace gen::tplb {

namespace {

constexpr std::string_view kHeaderPrefix = "@tplb";

std::string stripCr(std::string_view line) {
    if (!line.empty() && line.back() == '\r') {
        line.remove_suffix(1);
    }
    return std::string(line);
}

} // namespace

TemplateMetadata parseMetadataLine(std::string_view headerLine) {
    TemplateMetadata meta;
    std::string clean = str::trim(stripCr(headerLine));

    if (clean.rfind(kHeaderPrefix, 0) == 0) {
        clean = str::trim(std::string_view(clean).substr(kHeaderPrefix.size()));
    }

    std::size_t start = 0;
    while (start < clean.size()) {
        std::size_t sep = clean.find(';', start);
        if (sep == std::string::npos) {
            sep = clean.size();
        }

        std::string pair = str::trim(std::string_view(clean).substr(start, sep - start));
        std::size_t eq = pair.find('=');
        if (eq != std::string::npos) {
            std::string key = str::toLower(str::trim(std::string_view(pair).substr(0, eq)));
            std::string val = str::trim(std::string_view(pair).substr(eq + 1));
            if (!key.empty()) {
                meta.fields[key] = val;
            }
        }
        start = sep + 1;
    }

    auto getField = [&](const std::string& key) -> std::string {
        auto it = meta.fields.find(key);
        return (it != meta.fields.end()) ? it->second : "";
    };

    meta.id          = getField("id");
    meta.lang        = getField("lang");
    meta.ext         = getField("ext");
    meta.role        = getField("role");
    meta.description = getField("desc");
    if (meta.description.empty()) {
        meta.description = getField("description");
    }

    return meta;
}

std::optional<TemplateDocument> parseContent(std::string_view rawContent,
                                             const std::filesystem::path& sourcePath) {
    if (rawContent.empty()) {
        return std::nullopt;
    }

    std::size_t newlinePos = rawContent.find('\n');
    std::string_view firstLine = (newlinePos == std::string_view::npos)
        ? rawContent
        : rawContent.substr(0, newlinePos);
    std::string_view rest = (newlinePos == std::string_view::npos)
        ? std::string_view{}
        : rawContent.substr(newlinePos + 1);

    std::string trimmedFirst = str::trim(stripCr(firstLine));
    if (trimmedFirst.rfind(kHeaderPrefix, 0) != 0) {
        return std::nullopt;
    }

    TemplateDocument doc;
    doc.sourcePath = sourcePath;
    doc.meta = parseMetadataLine(firstLine);
    doc.body = std::string(rest);
    return doc;
}

std::optional<TemplateDocument> parseFile(const std::filesystem::path& filePath) {
    std::ifstream input(filePath, std::ios::binary);
    if (!input.is_open()) {
        return std::nullopt;
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return parseContent(buffer.str(), filePath);
}

} // namespace gen::tplb
