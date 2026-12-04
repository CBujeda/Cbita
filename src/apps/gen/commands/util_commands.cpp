#include "commands/util_commands.hpp"

#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "core/color.hpp"
#include "generators/password_generator.hpp"
#include "generators/projects/project_generator.hpp"

namespace gen::commands {

void printHelp(const CommandRegistry& registry) {
    std::cout << color::CYAN
              << "\n==================== GEN - GENERADOR DE ARCHIVOS Y PROYECTOS ====================\n"
              << color::RESET;

    std::cout << color::GRAY
              << "Uso: gen <comando> [argumentos...] [-f|--force]\n"
              << "     gen <archivo.ext> [-f|--force]   (atajo automático por extensión)\n\n"
              << color::RESET;

    const std::vector<std::string> categories = {
        "Archivos base",
        "Proyectos y Build",
        "Utilidades"
    };

    for (const auto& category : categories) {
        std::cout << color::BLUE << "[" << category << "]\n" << color::RESET;
        for (const auto& cmd : registry.commands()) {
            if (cmd.category != category) {
                continue;
            }
            std::cout << "  " << color::GREEN << std::left << std::setw(36) << cmd.usage
                      << color::RESET << cmd.description << '\n';
        }
        std::cout << '\n';
    }

    std::cout << color::BLUE << "[Tipos de proyecto disponibles]\n" << color::RESET;
    for (const auto& p : project_generator::availableProjectTypes()) {
        std::cout << "  " << color::YELLOW << std::left << std::setw(12) << p.id
                  << color::RESET << p.description << '\n';
    }

    std::cout << color::BLUE << "\n[Ejemplos]\n" << color::RESET
              << "  gen cpp main.cpp                  # Genera main.cpp con int main(int argc, char* argv[])\n"
              << "  gen cpp Persona.cpp               # Genera plantilla de implementación para Persona\n"
              << "  gen hpp Persona.hpp               # Genera cabecera con include guards y clase Persona\n"
              << "  gen class Motor                   # Genera Motor.hpp y Motor.cpp\n"
              << "  gen java Main.java                # Genera clase Main con public static void main\n"
              << "  gen java Usuario.java             # Genera plantilla de clase Usuario\n"
              << "  gen Makefile                      # Genera Makefile profesional para C++\n"
              << "  gen proyect cpp mi_app            # Genera proyecto C++ completo en ./mi_app/\n"
              << "  gen templates                     # Muestra todas las plantillas .tplb cargadas\n"
              << "  gen main.cpp                      # Atajo directo por nombre/extensión\n\n";
}

void registerUtilCommands(CommandRegistry& registry) {
    registry.registerCommand({
        "pass", {"password"}, "pass [longitud]",
        "Genera una contraseña aleatoria segura (por defecto 16 caracteres)",
        "Utilidades",
        [](const ParsedArgs& args) {
            std::size_t length = 16;
            if (!args.positional.empty()) {
                try {
                    long parsed = std::stol(std::string(args.positional[0]));
                    if (parsed < 4 || parsed > 128) {
                        std::cerr << color::YELLOW
                                  << "Aviso: longitud ajustada al rango [4, 128].\n"
                                  << color::RESET;
                    }
                    length = static_cast<std::size_t>(
                        parsed < 4 ? 4 : (parsed > 128 ? 128 : parsed));
                } catch (...) {
                    std::cerr << color::RED << "Error: " << color::RESET
                              << "La longitud debe ser un número entero.\n";
                    return 1;
                }
            }
            std::cout << "Tu nueva contraseña es: " << color::GREEN
                      << password_generator::generate(length) << color::RESET << '\n';
            return 0;
        }
    });

    registry.registerCommand({
        "help", {"-h", "--help"}, "help",
        "Muestra esta ayuda detallada",
        "Utilidades",
        [&registry](const ParsedArgs&) {
            printHelp(registry);
            return 0;
        }
    });
}

} // namespace gen::commands
