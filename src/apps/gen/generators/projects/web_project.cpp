#include "generators/projects/web_project.hpp"

#include <string>

#include "generators/files/file_generator.hpp"

namespace fs = std::filesystem;

namespace gen::project_generator {

bool scaffoldWebProject(const fs::path& root,
                        std::string_view projectName,
                        const WriteOptions& opts) {
    bool ok = true;
    ok &= fs_helper::ensureDirectory(root);
    ok &= fs_helper::ensureDirectory(root / "assets");
    ok &= fs_helper::ensureDirectory(root / "css");
    ok &= fs_helper::ensureDirectory(root / "docs");
    ok &= fs_helper::ensureDirectory(root / "js");

    ok &= file_generator::generateHtml(root / "index.html", opts, projectName, true);
    ok &= file_generator::generateCss(root / "css" / "styles.css", opts);
    ok &= file_generator::generateJs(root / "js" / "main.js", opts);
    ok &= file_generator::generateGitignore(root, "web", opts);

    ok &= file_generator::writeFromTemplate("docs/docs_readme", root / "docs" / "README.md",
                                            {{"PROJECT_NAME", std::string(projectName)}}, opts);
    ok &= file_generator::writeFromTemplate("docs/readme_web", root / "README.md",
                                            {{"PROJECT_NAME", std::string(projectName)}}, opts);
    ok &= fs_helper::writeFile(root / "assets" / ".gitkeep", "", opts);

    return ok;
}

} // namespace gen::project_generator
