#include "commands/project_commands.hpp"

#include <filesystem>
#include <iomanip>
#include <iostream>
#include <string>

#include "core/color.hpp"
#include "core/fs_helper.hpp"
#include "core/string_utils.hpp"
#include "generators/files/file_generator.hpp"
#include "generators/projects/project_generator.hpp"
#include "template_engine/template_loader.hpp"

namespace gen::commands {

namespace {

bool isMakefileLang(std::string_view token) {
    std::string lower = str::toLower(token);
    return lower == "cpp" || lower == "c++" || lower == "c" || lower == "java";
}

} // namespace

void registerProjectCommands(CommandRegistry& registry) {
    registry.registerCommand({
        "Makefile", {"makefile"}, "Makefile [cpp|c|java] [nombre]",
        "Genera un Makefile listo para compilar, depurar y ejecutar tests",
        "Proyectos y Build",
        [](const ParsedArgs& args) {
            std::string lang = "cpp";
            std::string name;

            if (args.positional.size() == 1) {
                if (isMakefileLang(args.positional[0])) {
                    lang = std::string(args.positional[0]);
                } else {
                    name = std::string(args.positional[0]);
                }
            } else if (args.positional.size() >= 2) {
                lang = std::string(args.positional[0]);
                name = std::string(args.positional[1]);
            }

            WriteOptions opts{args.force, false};
            return file_generator::generateMakefile(".", lang, name, opts) ? 0 : 1;
        }
    });

    registry.registerCommand({
        "gitignore", {}, "gitignore [cpp|c|java|python|web]",
        "Genera archivo .gitignore adaptado al lenguaje",
        "Proyectos y Build",
        [](const ParsedArgs& args) {
            std::string lang = args.positional.empty() ? "cpp" : std::string(args.positional[0]);
            WriteOptions opts{args.force, false};
            return file_generator::generateGitignore(".", lang, opts) ? 0 : 1;
        }
    });

    registry.registerCommand({
        "project", {"proyect", "proyecto"}, "project <tipo> [nombre]",
        "Genera la estructura completa de un proyecto (alias: proyect, proyecto)",
        "Proyectos y Build",
        [](const ParsedArgs& args) {
            if (args.positional.empty()) {
                std::cerr << color::RED << "Error: " << color::RESET
                          << "Debes indicar el tipo de proyecto.\n"
                          << "Uso: gen project <tipo> [nombre]\n"
                          << "Tipos disponibles:\n";
                for (const auto& p : project_generator::availableProjectTypes()) {
                    std::cerr << "  - " << p.id << ": " << p.description << '\n';
                }
                return 1;
            }

            std::string_view type = args.positional[0];
            std::filesystem::path rootDir = ".";
            std::string_view explicitName;
            if (args.positional.size() >= 2) {
                explicitName = args.positional[1];
                rootDir = std::filesystem::path(explicitName);
            }

            WriteOptions opts{args.force, false};
            return project_generator::generateProject(type, rootDir, explicitName, opts) ? 0 : 1;
        }
    });

    registry.registerCommand({
        "templates", {"list"}, "templates",
        "Lista todas las plantillas .tplb disponibles y su metadata",
        "Proyectos y Build",
        [](const ParsedArgs&) {
            const auto root = tplb::templatesRootDir();
            const auto docs = tplb::listAllTemplates();

            std::cout << color::CYAN << "\n=== PLANTILLAS .tplb DETECTADAS ===\n" << color::RESET;
            std::cout << color::GRAY << "Directorio: " << root.string() << "\n\n" << color::RESET;

            if (docs.empty()) {
                std::cout << color::YELLOW << "No se encontraron archivos .tplb.\n\n" << color::RESET;
                return 1;
            }

            std::cout << color::BLUE << std::left
                      << std::setw(26) << "ID"
                      << std::setw(10) << "LANG"
                      << std::setw(17) << "ROLE"
                      << "DESCRIPCIÓN" << color::RESET << '\n';
            std::cout << color::GRAY << std::string(86, '-') << color::RESET << '\n';

            for (const auto& doc : docs) {
                std::cout << color::GREEN << std::left << std::setw(26) << doc.meta.id
                          << color::YELLOW << std::setw(10) << doc.meta.lang
                          << color::CYAN << std::setw(17) << doc.meta.role
                          << color::RESET << doc.meta.description << '\n';
            }

            std::cout << color::GRAY << "\nTotal: " << docs.size()
                      << " plantillas cargadas.\n\n" << color::RESET;
            return 0;
        }
    });
}

} // namespace gen::commands
