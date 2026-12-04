#include "generators/files/file_generator.hpp"

#include <iostream>
#include <string>

#include "core/color.hpp"
#include "core/string_utils.hpp"

namespace fs = std::filesystem;

namespace gen::file_generator {

bool canGenerateByFilename(std::string_view fileName) {
    fs::path p(fileName);
    std::string base = str::toLower(p.filename().string());
    if (base == "makefile" || base == ".gitignore") {
        return true;
    }
    std::string ext = str::toLower(p.extension().string());
    return ext == ".html" || ext == ".htm" || ext == ".css" || ext == ".js" ||
           ext == ".cpp"  || ext == ".cc"  || ext == ".cxx" ||
           ext == ".hpp"  || ext == ".hh"  || ext == ".hxx" ||
           ext == ".c"    || ext == ".h"   || ext == ".java" ||
           ext == ".py"   || ext == ".sh"  || ext == ".md";
}

bool generateByFilename(const fs::path& targetPath, const WriteOptions& opts) {
    std::string base = str::toLower(targetPath.filename().string());
    if (base == "makefile") {
        return generateMakefile(targetPath.parent_path(), "cpp", "", opts);
    }
    if (base == ".gitignore") {
        return generateGitignore(targetPath.parent_path(), "cpp", opts);
    }

    std::string ext = str::toLower(targetPath.extension().string());
    if (ext == ".html" || ext == ".htm") {
        return generateHtml(targetPath, opts);
    }
    if (ext == ".css") {
        return generateCss(targetPath, opts);
    }
    if (ext == ".js") {
        return generateJs(targetPath, opts);
    }
    if (ext == ".cpp" || ext == ".cc" || ext == ".cxx") {
        return generateCpp(targetPath, opts);
    }
    if (ext == ".hpp" || ext == ".hh" || ext == ".hxx") {
        return generateHpp(targetPath, opts);
    }
    if (ext == ".c") {
        return generateC(targetPath, opts);
    }
    if (ext == ".h") {
        return generateH(targetPath, opts);
    }
    if (ext == ".java") {
        return generateJava(targetPath, opts);
    }
    if (ext == ".py") {
        return generatePython(targetPath, opts);
    }
    if (ext == ".sh") {
        return generateShell(targetPath, opts);
    }
    if (ext == ".md") {
        return generateMarkdown(targetPath, opts);
    }

    std::cerr << color::RED << "Error: " << color::RESET
              << "Extensión no soportada para '" << targetPath.string() << "'.\n";
    return false;
}

} // namespace gen::file_generator
