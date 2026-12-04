#include "generators/projects/java_project.hpp"

#include <string>

#include "generators/files/file_generator.hpp"

namespace fs = std::filesystem;

namespace gen::project_generator {

bool scaffoldJavaProject(const fs::path& root,
                         std::string_view projectName,
                         const WriteOptions& opts) {
    bool ok = true;
    ok &= fs_helper::ensureDirectory(root);
    ok &= fs_helper::ensureDirectory(root / "build");
    ok &= fs_helper::ensureDirectory(root / "docs");
    ok &= fs_helper::ensureDirectory(root / "lib");
    ok &= fs_helper::ensureDirectory(root / "src" / "main" / "java");
    ok &= fs_helper::ensureDirectory(root / "src" / "test" / "java");

    ok &= file_generator::generateMakefile(root, "java", projectName, opts);
    ok &= file_generator::generateGitignore(root, "java", opts);
    ok &= file_generator::generateJava(root / "src" / "main" / "java" / "Main.java", opts, true);

    ok &= file_generator::writeFromTemplate("java/starter_app",
                                            root / "src" / "main" / "java" / "App.java",
                                            {}, opts);
    ok &= file_generator::writeFromTemplate("java/starter_test",
                                            root / "src" / "test" / "java" / "AppTest.java",
                                            {}, opts);
    ok &= file_generator::writeFromTemplate("docs/docs_readme", root / "docs" / "README.md",
                                            {{"PROJECT_NAME", std::string(projectName)}}, opts);
    ok &= file_generator::writeFromTemplate("docs/readme_java", root / "README.md",
                                            {{"PROJECT_NAME", std::string(projectName)}}, opts);
    ok &= fs_helper::writeFile(root / "lib" / ".gitkeep", "", opts);

    return ok;
}

} // namespace gen::project_generator
