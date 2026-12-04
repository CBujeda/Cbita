#include "generators/files/cpp_file_generator.hpp"

#include <string>

#include "core/string_utils.hpp"
#include "generators/files/template_writer.hpp"

namespace fs = std::filesystem;

namespace gen::file_generator {

bool generateCpp(const fs::path& targetPath,
                 const WriteOptions& opts,
                 std::string_view headerInclude,
                 std::string_view projectName) {
    fs::path path = fs_helper::ensureExtension(targetPath, ".cpp");
    std::string stem = path.stem().string();
    std::string lowerStem = str::toLower(stem);

    if (lowerStem == "main") {
        if (!headerInclude.empty()) {
            return writeFromTemplate("cpp/main_project", path, {
                {"HEADER_INCLUDE", std::string(headerInclude)}
            }, opts);
        }
        std::string greeting = projectName.empty()
            ? "Hola desde C++!"
            : ("Hola desde " + std::string(projectName) + "!");
        return writeFromTemplate("cpp/main", path, {
            {"GREETING", greeting}
        }, opts);
    }

    std::string header = headerInclude.empty()
        ? (stem + ".hpp")
        : std::string(headerInclude);

    if (str::looksLikeClassName(stem)) {
        return writeFromTemplate("cpp/class", path, {
            {"HEADER_INCLUDE", header},
            {"CLASS_NAME", str::sanitizeIdentifier(stem)}
        }, opts);
    }

    return writeFromTemplate("cpp/module", path, {
        {"HEADER_INCLUDE", header},
        {"NAMESPACE", str::sanitizeIdentifier(lowerStem)},
        {"STEM", stem}
    }, opts);
}

bool generateHpp(const fs::path& targetPath, const WriteOptions& opts) {
    fs::path path = fs_helper::ensureExtension(targetPath, ".hpp");
    std::string stem = path.stem().string();
    std::string guard = str::makeIncludeGuard(path);

    if (str::looksLikeClassName(stem)) {
        return writeFromTemplate("cpp/header_class", path, {
            {"INCLUDE_GUARD", guard},
            {"CLASS_NAME", str::sanitizeIdentifier(stem)}
        }, opts);
    }

    return writeFromTemplate("cpp/header_module", path, {
        {"INCLUDE_GUARD", guard},
        {"NAMESPACE", str::sanitizeIdentifier(str::toLower(stem))},
        {"STEM", stem}
    }, opts);
}

bool generateCppClass(const fs::path& basePath, const WriteOptions& opts) {
    fs::path stemPath = basePath;
    if (stemPath.has_extension()) {
        stemPath.replace_extension("");
    }
    fs::path hppPath = stemPath;
    hppPath += ".hpp";
    fs::path cppPath = stemPath;
    cppPath += ".cpp";

    bool okHpp = generateHpp(hppPath, opts);
    bool okCpp = generateCpp(cppPath, opts, hppPath.filename().string());
    return okHpp && okCpp;
}

bool generateC(const fs::path& targetPath,
               const WriteOptions& opts,
               std::string_view headerInclude,
               std::string_view projectName) {
    fs::path path = fs_helper::ensureExtension(targetPath, ".c");
    std::string stem = path.stem().string();
    std::string lowerStem = str::toLower(stem);

    if (lowerStem == "main") {
        if (!headerInclude.empty()) {
            return writeFromTemplate("c/main_project", path, {
                {"HEADER_INCLUDE", std::string(headerInclude)}
            }, opts);
        }
        std::string greeting = projectName.empty()
            ? "Hola desde C!"
            : ("Hola desde " + std::string(projectName) + "!");
        return writeFromTemplate("c/main", path, {
            {"GREETING", greeting}
        }, opts);
    }

    std::string header = headerInclude.empty()
        ? (stem + ".h")
        : std::string(headerInclude);

    return writeFromTemplate("c/module", path, {
        {"HEADER_INCLUDE", header},
        {"FN_PREFIX", str::sanitizeIdentifier(lowerStem)},
        {"STEM", stem}
    }, opts);
}

bool generateH(const fs::path& targetPath, const WriteOptions& opts) {
    fs::path path = fs_helper::ensureExtension(targetPath, ".h");
    std::string stem = path.stem().string();
    std::string guard = str::makeIncludeGuard(path);

    return writeFromTemplate("c/header", path, {
        {"INCLUDE_GUARD", guard},
        {"FN_PREFIX", str::sanitizeIdentifier(str::toLower(stem))}
    }, opts);
}

} // namespace gen::file_generator
