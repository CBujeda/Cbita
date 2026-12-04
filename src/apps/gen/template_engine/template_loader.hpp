#ifndef CBITA_GEN_TEMPLATE_ENGINE_TEMPLATE_LOADER_HPP
#define CBITA_GEN_TEMPLATE_ENGINE_TEMPLATE_LOADER_HPP

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "template_engine/tplb_document.hpp"

namespace gen::tplb {

std::filesystem::path templatesRootDir();

std::optional<TemplateDocument> loadTemplate(std::string_view templateId);

std::optional<std::string> renderTemplate(std::string_view templateId,
                                          const TemplateVars& vars = {});

std::vector<TemplateDocument> listAllTemplates();

} // namespace gen::tplb

#endif // CBITA_GEN_TEMPLATE_ENGINE_TEMPLATE_LOADER_HPP
