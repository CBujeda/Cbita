#ifndef CBITA_GEN_GENERATORS_FILES_TEMPLATE_WRITER_HPP
#define CBITA_GEN_GENERATORS_FILES_TEMPLATE_WRITER_HPP

#include <filesystem>
#include <string_view>

#include "core/fs_helper.hpp"
#include "template_engine/tplb_document.hpp"

namespace gen::file_generator {

bool writeFromTemplate(std::string_view templateId,
                       const std::filesystem::path& targetPath,
                       const tplb::TemplateVars& vars = {},
                       const WriteOptions& opts = {});

} // namespace gen::file_generator

#endif // CBITA_GEN_GENERATORS_FILES_TEMPLATE_WRITER_HPP
