#include "generators/files/java_file_generator.hpp"

#include <string>

#include "core/string_utils.hpp"
#include "generators/files/template_writer.hpp"

namespace fs = std::filesystem;

namespace gen::file_generator {

bool generateJava(const fs::path& targetPath,
                  const WriteOptions& opts,
                  bool callStarterApp) {
    fs::path path = fs_helper::ensureExtension(targetPath, ".java");
    std::string stem = path.stem().string();
    std::string className = str::sanitizeIdentifier(stem);
    std::string lowerStem = str::toLower(stem);

    if (lowerStem == "main") {
        std::string_view tplId = callStarterApp ? "java/main_project" : "java/main";
        return writeFromTemplate(tplId, path, {{"CLASS_NAME", className}}, opts);
    }

    return writeFromTemplate("java/class", path, {{"CLASS_NAME", className}}, opts);
}

} // namespace gen::file_generator
