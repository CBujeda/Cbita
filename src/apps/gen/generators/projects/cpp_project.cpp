#include "generators/projects/cpp_project.hpp"

#include <string>

#include "core/string_utils.hpp"
#include "generators/files/file_generator.hpp"

namespace fs = std::filesystem;

namespace gen::project_generator {

bool scaffoldCppProject(const fs::path& root,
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

    // Reutilizamos generadores de archivos base y plantillas .tplb
    ok &= file_generator::generateMakefile(root, "cpp", projectName, opts);
    ok &= file_generator::generateGitignore(root, "cpp", opts);
    ok &= file_generator::generateCpp(root / "src" / "main.cpp", opts, "app.hpp", projectName);

    std::string appGuard = str::makeIncludeGuard(fs::path("include/app.hpp"));
    ok &= file_generator::writeFromTemplate("cpp/starter_app_hpp", root / "include" / "app.hpp",
                                            {{"INCLUDE_GUARD", appGuard}}, opts);
    ok &= file_generator::writeFromTemplate("cpp/starter_app_cpp", root / "src" / "app.cpp",
                                            {}, opts);
    ok &= file_generator::writeFromTemplate("cpp/starter_test", root / "tests" / "test_main.cpp",
                                            {}, opts);
    ok &= file_generator::writeFromTemplate("docs/docs_readme", root / "docs" / "README.md",
                                            {{"PROJECT_NAME", std::string(projectName)}}, opts);
    ok &= file_generator::writeFromTemplate("docs/readme_cpp", root / "README.md",
                                            {{"PROJECT_NAME", std::string(projectName)}}, opts);
    ok &= fs_helper::writeFile(root / "lib" / ".gitkeep", "", opts);
    ok &= fs_helper::writeFile(root / "scripts" / ".gitkeep", "", opts);

    return ok;
}

} // namespace gen::project_generator
