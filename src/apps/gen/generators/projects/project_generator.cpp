#include "generators/projects/project_generator.hpp"

#include <functional>
#include <iostream>
#include <unordered_map>

#include "core/color.hpp"
#include "core/string_utils.hpp"
#include "generators/projects/c_project.hpp"
#include "generators/projects/cpp_project.hpp"
#include "generators/projects/java_project.hpp"
#include "generators/projects/python_project.hpp"
#include "generators/projects/web_project.hpp"

namespace fs = std::filesystem;

namespace gen::project_generator {

namespace {

using ScaffolderFn = std::function<bool(const fs::path&, std::string_view, const WriteOptions&)>;

const std::unordered_map<std::string, ScaffolderFn>& scaffolders() {
    static const std::unordered_map<std::string, ScaffolderFn> map = {
        {"cpp",    scaffoldCppProject},
        {"c",      scaffoldCProject},
        {"java",   scaffoldJavaProject},
        {"web",    scaffoldWebProject},
        {"python", scaffoldPythonProject}
    };
    return map;
}

std::string normalizeProjectType(std::string_view raw) {
    std::string lower = str::toLower(raw);
    if (lower == "c++") {
        return "cpp";
    }
    if (lower == "py") {
        return "python";
    }
    return lower;
}

} // namespace

const std::vector<ProjectTypeInfo>& availableProjectTypes() {
    static const std::vector<ProjectTypeInfo> types = {
        {"cpp",    "Proyecto C++17 (src, include, tests, lib, docs, scripts, build, Makefile)"},
        {"c",      "Proyecto C11 (src, include, tests, lib, docs, scripts, build, Makefile)"},
        {"java",   "Proyecto Java (src/main/java, src/test/java, lib, docs, build, Makefile)"},
        {"web",    "Proyecto Web estático (index.html, css, js, assets, docs)"},
        {"python", "Proyecto Python (src, tests, docs, requirements.txt)"}
    };
    return types;
}

bool generateProject(std::string_view type,
                     const fs::path& rootDir,
                     std::string_view explicitName,
                     const WriteOptions& opts) {
    std::string normalized = normalizeProjectType(type);
    const auto& registry = scaffolders();
    auto it = registry.find(normalized);
    if (it == registry.end()) {
        std::cerr << color::RED << "Error: " << color::RESET
                  << "Tipo de proyecto desconocido: '" << type << "'.\n"
                  << "Tipos disponibles: cpp, c, java, web, python.\n";
        return false;
    }

    fs::path targetRoot = rootDir.empty() ? fs::path(".") : rootDir;
    std::string projectName = fs_helper::resolveProjectName(targetRoot, explicitName);

    std::cout << color::CYAN << "\nGenerando proyecto '" << projectName
              << "' (tipo: " << normalized << ") en: "
              << targetRoot.string() << "\n" << color::RESET;

    bool ok = it->second(targetRoot, projectName, opts);

    std::cout << '\n';
    if (ok) {
        std::cout << color::GREEN << "Proyecto '" << projectName
                  << "' generado correctamente." << color::RESET << '\n';
    } else {
        std::cout << color::YELLOW
                  << "Proyecto generado con algunos elementos omitidos o con errores."
                  << color::RESET << '\n';
    }

    if (normalized == "cpp" || normalized == "c" || normalized == "java") {
        std::cout << color::GRAY << "Siguientes pasos:\n";
        if (targetRoot != ".") {
            std::cout << "  cd " << targetRoot.string() << '\n';
        }
        std::cout << "  make && make run\n"
                  << "  make test\n" << color::RESET;
    }

    return ok;
}

} // namespace gen::project_generator
