// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GEN_TEMPLATE_ENGINE_TPLB_DOCUMENT_HPP
#define CBITA_GEN_TEMPLATE_ENGINE_TPLB_DOCUMENT_HPP

#include <filesystem>
#include <string>
#include <unordered_map>

namespace gen::tplb {

using TemplateVars = std::unordered_map<std::string, std::string>;

struct TemplateMetadata {
    std::string id;
    std::string lang;
    std::string ext;
    std::string role;
    std::string description;
    std::unordered_map<std::string, std::string> fields;
};

struct TemplateDocument {
    std::filesystem::path sourcePath;
    TemplateMetadata meta;
    std::string body;
};

} // namespace gen::tplb

#endif // CBITA_GEN_TEMPLATE_ENGINE_TPLB_DOCUMENT_HPP
