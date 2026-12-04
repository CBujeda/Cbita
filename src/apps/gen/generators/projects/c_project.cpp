#include "generators/projects/c_project.hpp"

#include <string>

#include "core/string_utils.hpp"
#include "generators/files/file_generator.hpp"

namespace fs = std::filesystem;

namespace gen::project_generator {

bool scaffoldCProject(const fs::path& root,
                      std::string_view projectName,
                      const WriteOptions& opts) {
    bool ok = true;
    ok &= fs_helper::ensureDirectory(root);
    ok &= fs_helper::ensureDirectory(root / "build");
    ok &= fs_helper::ensureDirectory(root / "docs");
    ok &= fs_helper::ensureDirectory(root / "include");
    ok &= fs_helper::ensureDirectory(root / "lib");
    ok &= fs_helper::ensureDirectory(root / "scripts");
    ok &= fs_helper::ensureDirectory(root / "src");
    ok &= fs_helper::ensureDirectory(root / "tests");

    ok &= file_generator::generateMakefile(root, "c", projectName, opts);
    ok &= file_generator::generateGitignore(root, "c", opts);
    ok &= file_generator::generateC(root / "src" / "main.c", opts, "app.h", projectName);

    std::string appGuard = str::makeIncludeGuard(fs::path("include/app.h"));
    ok &= file_generator::writeFromTemplate("c/starter_app_h", root / "include" / "app.h",
                                            {{"INCLUDE_GUARD", appGuard}}, opts);
    ok &= file_generator::writeFromTemplate("c/starter_app_c", root / "src" / "app.c",
                                            {}, opts);
    ok &= file_generator::writeFromTemplate("c/starter_test", root / "tests" / "test_main.c",
                                            {}, opts);
    ok &= file_generator::writeFromTemplate("docs/docs_readme", root / "docs" / "README.md",
                                            {{"PROJECT_NAME", std::string(projectName)}}, opts);
    ok &= file_generator::writeFromTemplate("docs/readme_c", root / "README.md",
                                            {{"PROJECT_NAME", std::string(projectName)}}, opts);
    ok &= fs_helper::writeFile(root / "lib" / ".gitkeep", "", opts);
    ok &= fs_helper::writeFile(root / "scripts" / ".gitkeep", "", opts);

    return ok;
}

} // namespace gen::project_generator
