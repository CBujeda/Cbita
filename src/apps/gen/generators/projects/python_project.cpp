#include "generators/projects/python_project.hpp"

#include <string>

#include "generators/files/file_generator.hpp"

namespace fs = std::filesystem;

namespace gen::project_generator {

bool scaffoldPythonProject(const fs::path& root,
                           std::string_view projectName,
                           const WriteOptions& opts) {
    bool ok = true;
    ok &= fs_helper::ensureDirectory(root);
    ok &= fs_helper::ensureDirectory(root / "docs");
    ok &= fs_helper::ensureDirectory(root / "src");
    ok &= fs_helper::ensureDirectory(root / "tests");

    ok &= file_generator::generateGitignore(root, "python", opts);
    ok &= fs_helper::writeFile(root / "src" / "__init__.py", "", opts);
    ok &= file_generator::writeFromTemplate("python/main_project", root / "src" / "main.py",
                                            {}, opts);
    ok &= file_generator::writeFromTemplate("python/starter_app", root / "src" / "app.py",
                                            {}, opts);
    ok &= file_generator::writeFromTemplate("python/starter_test", root / "tests" / "test_app.py",
                                            {}, opts);
    ok &= file_generator::writeFromTemplate("python/requirements", root / "requirements.txt",
                                            {}, opts);
    ok &= file_generator::writeFromTemplate("docs/docs_readme", root / "docs" / "README.md",
                                            {{"PROJECT_NAME", std::string(projectName)}}, opts);
    ok &= file_generator::writeFromTemplate("docs/readme_python", root / "README.md",
                                            {{"PROJECT_NAME", std::string(projectName)}}, opts);

    return ok;
}

} // namespace gen::project_generator
