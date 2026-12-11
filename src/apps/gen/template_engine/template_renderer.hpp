// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GEN_TEMPLATE_ENGINE_TEMPLATE_RENDERER_HPP
#define CBITA_GEN_TEMPLATE_ENGINE_TEMPLATE_RENDERER_HPP

#include <string>
#include <string_view>

#include "template_engine/tplb_document.hpp"

namespace gen::tplb {

std::string renderText(std::string_view body, const TemplateVars& vars);
std::string renderDocument(const TemplateDocument& doc, const TemplateVars& vars);

} // namespace gen::tplb

#endif // CBITA_GEN_TEMPLATE_ENGINE_TEMPLATE_RENDERER_HPP
