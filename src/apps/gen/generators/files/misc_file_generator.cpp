#include "generators/files/misc_file_generator.hpp"

#include <iostream>
#include <string>

#include "core/color.hpp"
#include "core/string_utils.hpp"
#include "generators/files/template_writer.hpp"

namespace fs = std::filesystem;

namespace gen::file_generator {

bool generatePython(const fs::path& targetPath, const WriteOptions& opts) {
    fs::path path = fs_helper::ensureExtension(targetPath, ".py");
    std::string stem = path.stem().string();
    std::string lowerStem = str::toLower(stem);
    bool isMain = (lowerStem == "main" || lowerStem == "cli" || lowerStem == "run");
    std::string_view tplId = isMain ? "python/main" : "python/module";

    return writeFromTemplate(tplId, path, {{"MODULE_NAME", stem}}, opts);
}

bool generateShell(const fs::path& targetPath, const WriteOptions& opts) {
    fs::path path = fs_helper::ensureExtension(targetPath, ".sh");
    return writeFromTemplate("scripts/bash", path, {
        {"SCRIPT_NAME", path.filename().string()}
    }, opts);
}

bool generateMarkdown(const fs::path& targetPath,
                      const WriteOptions& opts,
                      std::string_view title) {
    fs::path path = fs_helper::ensureExtension(targetPath, ".md");
    std::string heading = title.empty() ? path.stem().string() : std::string(title);
    return writeFromTemplate("docs/markdown", path, {{"TITLE", heading}}, opts);
}

bool generateGitignore(const fs::path& dirPath,
                       std::string_view projectType,
                       const WriteOptions& opts) {
    std::string lang = str::toLower(projectType);
    if (lang.empty() || lang == "c" || lang == "c++") {
        lang = "cpp";
    } else if (lang == "py") {
        lang = "python";
    }
    if (lang != "cpp" && lang != "java" && lang != "python" && lang != "web") {
        lang = "web";
    }

    fs::path path = dirPath.empty() ? fs::path(".gitignore") : (dirPath / ".gitignore");
    return writeFromTemplate("gitignore/" + lang, path, {}, opts);
}

bool generateMakefile(const fs::path& dirPath,
                      std::string_view projectType,
                      std::string_view projectName,
                      const WriteOptions& opts) {
    std::string lang = str::toLower(projectType);
    if (lang.empty() || lang == "c++") {
        lang = "cpp";
    }
    if (lang != "cpp" && lang != "c" && lang != "java") {
        std::cerr << color::RED << "Error: " << color::RESET
                  << "Tipo de Makefile no soportado: '" << projectType
                  << "'. Tipos válidos: cpp, c, java.\n";
        return false;
    }

    std::string resolvedName = fs_helper::resolveProjectName(dirPath, projectName);
    fs::path target = dirPath.empty() ? fs::path("Makefile") : (dirPath / "Makefile");

    return writeFromTemplate("makefiles/" + lang, target, {
        {"PROJECT_NAME", resolvedName}
    }, opts);
}

} // namespace gen::file_generator
