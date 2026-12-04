#include "generators/files/template_writer.hpp"

#include "template_engine/template_loader.hpp"

namespace gen::file_generator {

bool writeFromTemplate(std::string_view templateId,
                       const std::filesystem::path& targetPath,
                       const tplb::TemplateVars& vars,
                       const WriteOptions& opts) {
    auto rendered = tplb::renderTemplate(templateId, vars);
    if (!rendered) {
        return false;
    }
    return fs_helper::writeFile(targetPath, *rendered, opts);
}

} // namespace gen::file_generator
