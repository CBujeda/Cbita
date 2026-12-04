#include "generators/files/web_file_generator.hpp"

#include <string>

#include "core/string_utils.hpp"
#include "generators/files/template_writer.hpp"

namespace fs = std::filesystem;

namespace gen::file_generator {

bool generateHtml(const fs::path& targetPath,
                  const WriteOptions& opts,
                  std::string_view title,
                  bool linkProjectAssets) {
    fs::path path = fs_helper::ensureExtension(targetPath, ".html");
    std::string pageTitle = title.empty() ? path.stem().string() : std::string(title);
    if (str::toLower(pageTitle) == "index") {
        pageTitle = "Mi Página Web";
    }

    std::string_view tplId = linkProjectAssets ? "web/html_project" : "web/html";
    return writeFromTemplate(tplId, path, {{"TITLE", pageTitle}}, opts);
}

bool generateCss(const fs::path& targetPath, const WriteOptions& opts) {
    fs::path path = fs_helper::ensureExtension(targetPath, ".css");
    return writeFromTemplate("web/css", path, {}, opts);
}

bool generateJs(const fs::path& targetPath, const WriteOptions& opts) {
    fs::path path = fs_helper::ensureExtension(targetPath, ".js");
    return writeFromTemplate("web/js", path, {}, opts);
}

} // namespace gen::file_generator
