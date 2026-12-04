#include "commands/file_commands.hpp"

#include <filesystem>
#include <iostream>
#include <string_view>

#include "core/color.hpp"
#include "core/fs_helper.hpp"
#include "generators/files/file_generator.hpp"

namespace gen::commands {

namespace {

template <typename Fn>
int runForEachFile(std::string_view cmdName, const ParsedArgs& args, Fn&& fn) {
    if (args.positional.empty()) {
        std::cerr << color::RED << "Error: " << color::RESET
                  << "'" << cmdName << "' necesita al menos un nombre de archivo.\n";
        return 1;
    }

    WriteOptions opts{args.force, false};
    bool allOk = true;
    for (std::string_view target : args.positional) {
        allOk &= fn(std::filesystem::path(target), opts);
    }
    return allOk ? 0 : 1;
}

} // namespace

void registerFileCommands(CommandRegistry& registry) {
    registry.registerCommand({
        "html", {}, "html <archivo...>",
        "Genera una plantilla HTML5 base",
        "Archivos base",
        [](const ParsedArgs& args) {
            return runForEachFile("html", args, [](const std::filesystem::path& p, const WriteOptions& o) {
                return file_generator::generateHtml(p, o);
            });
        }
    });

    registry.registerCommand({
        "css", {}, "css <archivo...>",
        "Genera una hoja de estilos CSS base",
        "Archivos base",
        [](const ParsedArgs& args) {
            return runForEachFile("css", args, [](const std::filesystem::path& p, const WriteOptions& o) {
                return file_generator::generateCss(p, o);
            });
        }
    });

    registry.registerCommand({
        "js", {}, "js <archivo...>",
        "Genera un script JavaScript base",
        "Archivos base",
        [](const ParsedArgs& args) {
            return runForEachFile("js", args, [](const std::filesystem::path& p, const WriteOptions& o) {
                return file_generator::generateJs(p, o);
            });
        }
    });

    registry.registerCommand({
        "cpp", {"c++", "cc"}, "cpp <archivo...>",
        "Genera .cpp (main.cpp incluye argc/argv; otros generan plantilla)",
        "Archivos base",
        [](const ParsedArgs& args) {
            return runForEachFile("cpp", args, [](const std::filesystem::path& p, const WriteOptions& o) {
                return file_generator::generateCpp(p, o);
            });
        }
    });

    registry.registerCommand({
        "hpp", {"hh"}, "hpp <archivo...>",
        "Genera cabecera C++ (.hpp) con include guards",
        "Archivos base",
        [](const ParsedArgs& args) {
            return runForEachFile("hpp", args, [](const std::filesystem::path& p, const WriteOptions& o) {
                return file_generator::generateHpp(p, o);
            });
        }
    });

    registry.registerCommand({
        "class", {"clase"}, "class <Nombre...>",
        "Genera par de archivos C++ (<Nombre>.hpp y <Nombre>.cpp)",
        "Archivos base",
        [](const ParsedArgs& args) {
            return runForEachFile("class", args, [](const std::filesystem::path& p, const WriteOptions& o) {
                return file_generator::generateCppClass(p, o);
            });
        }
    });

    registry.registerCommand({
        "c", {}, "c <archivo...>",
        "Genera archivo fuente C (.c) con main o plantilla de módulo",
        "Archivos base",
        [](const ParsedArgs& args) {
            return runForEachFile("c", args, [](const std::filesystem::path& p, const WriteOptions& o) {
                return file_generator::generateC(p, o);
            });
        }
    });

    registry.registerCommand({
        "h", {}, "h <archivo...>",
        "Genera cabecera C (.h) con include guards y extern \"C\"",
        "Archivos base",
        [](const ParsedArgs& args) {
            return runForEachFile("h", args, [](const std::filesystem::path& p, const WriteOptions& o) {
                return file_generator::generateH(p, o);
            });
        }
    });

    registry.registerCommand({
        "java", {}, "java <archivo...>",
        "Genera clase Java (Main incluye main(String[] args); otras plantilla)",
        "Archivos base",
        [](const ParsedArgs& args) {
            return runForEachFile("java", args, [](const std::filesystem::path& p, const WriteOptions& o) {
                return file_generator::generateJava(p, o);
            });
        }
    });

    registry.registerCommand({
        "py", {"python"}, "py <archivo...>",
        "Genera script o módulo Python (.py)",
        "Archivos base",
        [](const ParsedArgs& args) {
            return runForEachFile("py", args, [](const std::filesystem::path& p, const WriteOptions& o) {
                return file_generator::generatePython(p, o);
            });
        }
    });

    registry.registerCommand({
        "sh", {"bash"}, "sh <archivo...>",
        "Genera script Bash (.sh) con set -euo pipefail",
        "Archivos base",
        [](const ParsedArgs& args) {
            return runForEachFile("sh", args, [](const std::filesystem::path& p, const WriteOptions& o) {
                return file_generator::generateShell(p, o);
            });
        }
    });

    registry.registerCommand({
        "md", {"markdown"}, "md <archivo...>",
        "Genera documento Markdown (.md)",
        "Archivos base",
        [](const ParsedArgs& args) {
            return runForEachFile("md", args, [](const std::filesystem::path& p, const WriteOptions& o) {
                return file_generator::generateMarkdown(p, o);
            });
        }
    });

    registry.registerCommand({
        "file", {}, "file <archivo.ext...>",
        "Detecta el tipo automáticamente por nombre o extensión",
        "Archivos base",
        [](const ParsedArgs& args) {
            return runForEachFile("file", args, [](const std::filesystem::path& p, const WriteOptions& o) {
                return file_generator::generateByFilename(p, o);
            });
        }
    });
}

} // namespace gen::commands
