// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GEN_TEMPLATE_ENGINE_TPLB_PARSER_HPP
#define CBITA_GEN_TEMPLATE_ENGINE_TPLB_PARSER_HPP

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

#include "template_engine/tplb_document.hpp"

namespace gen::tplb {

TemplateMetadata parseMetadataLine(std::string_view headerLine);

std::optional<TemplateDocument> parseContent(std::string_view rawContent,
                                             const std::filesystem::path& sourcePath = {});

std::optional<TemplateDocument> parseFile(const std::filesystem::path& filePath);

} // namespace gen::tplb

#endif // CBITA_GEN_TEMPLATE_ENGINE_TPLB_PARSER_HPP
