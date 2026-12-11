// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "template_engine/template_renderer.hpp"

#include "core/string_utils.hpp"

namespace gen::tplb {

std::string renderText(std::string_view body, const TemplateVars& vars) {
    std::string output;
    output.reserve(body.size() + 64);

    std::size_t pos = 0;
    while (pos < body.size()) {
        std::size_t open = body.find("{{", pos);
        if (open == std::string_view::npos) {
            output.append(body.substr(pos));
            break;
        }

        output.append(body.substr(pos, open - pos));

        std::size_t close = body.find("}}", open + 2);
        if (close == std::string_view::npos) {
            output.append(body.substr(open));
            break;
        }

        std::string key = str::trim(body.substr(open + 2, close - (open + 2)));
        auto it = vars.find(key);
        if (it != vars.end()) {
            output.append(it->second);
        } else {
            output.append(body.substr(open, (close + 2) - open));
        }

        pos = close + 2;
    }

    return output;
}

std::string renderDocument(const TemplateDocument& doc, const TemplateVars& vars) {
    return renderText(doc.body, vars);
}

} // namespace gen::tplb
