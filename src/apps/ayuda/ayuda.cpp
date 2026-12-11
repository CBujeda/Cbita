// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include <iostream>
#include <filesystem>
#include <iomanip>
#include <vector>
#include <string_view>
#include "utils/cliCompletion.hpp"
#include "utils/exeInfo.hpp"
#include "utils/licenseInfo.hpp"

namespace fs = std::filesystem;

// --- CODIGOS ANSI ---
namespace Color {
    constexpr std::string_view RESET    = "\033[0m";
    constexpr std::string_view VERDE    = "\033[1;32m";
    constexpr std::string_view AZUL     = "\033[1;34m";
    constexpr std::string_view CIAN     = "\033[1;36m";
    constexpr std::string_view AMARILLO = "\033[1;33m";
    constexpr std::string_view GRIS     = "\033[90m";
}

// Structus de formateo de ayuda
struct Argumento {
    std::string_view nombre;
    std::string_view descripcion;
};

struct Comando {
    std::string_view nombre;
    std::string_view descripcion;
    std::vector<Argumento> argumentos; // Puede estar vacío si no tiene argumentos extra
};

// Base de datos de comandos.
const std::vector<Comando> listaComandos = {
    {
        "cb",
        "Configurador del entorno de Cbita (CbitUI)",
        {
            {"config", "Interfaz CbitUI para configurar PATH y autocompletado en ~/*rc"},
            {"config --status", "Muestra los archivos RC detectados y estado de CLI11"},
            {"config --apply", "Aplica PATH y autocompletado de forma segura sin TUI"},
            {"config --remove", "Elimina el bloque gestionado por Cbita de los RC"}
        }
    },
    {
        "ayuda", 
        "Lista de comandos especiales", 
        {
            {"list", "Lista de todos los ejecutables existentes"}
        }
    },
    {
        "gen",
        "Generador de plantillas, Makefiles y proyectos",
        {
            {"html|css|js <archivo>", "Genera archivos web base (HTML5, CSS, JS)"},
            {"cpp|hpp|c|h <archivo>", "Genera fuentes/cabeceras C/C++ (main incluye argc/argv)"},
            {"class <Nombre>", "Genera par <Nombre>.hpp y <Nombre>.cpp"},
            {"java|py|sh|md <archivo>", "Genera plantillas Java, Python, Bash o Markdown"},
            {"Makefile [tipo] [nombre]", "Genera un Makefile listo para compilar y testear"},
            {"project <tipo> [nombre]", "Genera estructura de proyecto (cpp, c, java, web, python)"},
            {"templates", "Lista las plantillas .tplb cargadas desde bin/assets/gen/templates"},
            {"pass [longitud]", "Genera una contraseña segura aleatoria"},
            {"help", "Muestra la ayuda completa de gen"}
        }
    },
    {
        "game",
        "Minijuegos interactivos para terminal",
        {
            {"marcianos", "Space Invaders clásico en la terminal (CbitUI)"},
            {"pong [1p|2p]", "Pong clásico (1P vs CPU o 2P local) en la terminal (CbitUI)"},
            {"wordle", "Wordle diario en ASCII y colores (1 partida/día)"},
            {"wordle config", "Ver/cambiar idioma y opciones de Wordle"},
            {"wordle stats", "Ver estadísticas, rachas y distribución de Wordle"},
            {"wordle history", "Ver historial de partidas guardadas en Wordle"},
            {"list", "Lista los minijuegos disponibles"}
        }
    }
};

// --- MÓDULOS DEL PROGRAMA ---

void listarEjecutables() {
    fs::path ruta = Utils::obtenerCarpetaMadre();
    std::cout << Color::AMARILLO << "\n=== EJECUTABLES DISPONIBLES EN LA CARPETA ===\n" << Color::RESET;

    int contador = 0;
    for (const auto& entrada : fs::directory_iterator(ruta)) {
        // C++ moderno: comprobamos si es archivo y si tiene permisos de ejecución para el propietario
        if (entrada.is_regular_file()) {
            auto permisos = fs::status(entrada).permissions();
            if ((permisos & fs::perms::owner_exec) != fs::perms::none) {
                std::cout << Color::VERDE << "  ➜ " << Color::RESET 
                          << entrada.path().filename().string() << '\n';
                contador++;
            }
        }
    }
    std::cout << Color::GRIS << "Total: " << contador << " ejecutables encontrados.\n" << Color::RESET << '\n';
}

void mostrarTablaAyuda() {
    std::cout << Color::CIAN << "\n================================ TABLA DE COMANDOS ================================\n" << Color::RESET;
    // Header
    std::cout << Color::AZUL << std::left 
              << std::setw(20) << "COMANDO" 
              << std::setw(25) << "ARGUMENTO" 
              << "DESCRIPCIÓN" << Color::RESET << '\n';
    std::cout << Color::GRIS << "-----------------------------------------------------------------------------------\n" << Color::RESET;
    // Body
    for (const auto& cmd : listaComandos) {
        std::cout << Color::VERDE << std::left << std::setw(20) << cmd.nombre;
        if (cmd.argumentos.empty()) {
            std::cout << Color::AMARILLO << std::setw(25) << "-"
                      << Color::RESET << cmd.descripcion << '\n';
        } else {
            std::cout << Color::AMARILLO << std::setw(25) << "-"
                      << Color::RESET << cmd.descripcion << '\n';
            for (const auto& arg : cmd.argumentos) {
                std::cout << std::setw(20) << " " // Espacio vacío para alinear debajo de ARGUMENTO
                          << Color::AMARILLO << std::setw(25) << arg.nombre
                          << Color::RESET << arg.descripcion << '\n';
            }
        }
        std::cout << Color::GRIS << "-----------------------------------------------------------------------------------\n" << Color::RESET;
    }

    std::cout << Color::CIAN << "===================================================================================\n" << Color::RESET;
    std::cout << Color::GRIS
              << "Cbita — Copyright (C) 2026 " << Utils::License::kAuthor
              << " (" << Utils::License::kLicenseName << ") — "
              << Utils::License::kRepoUrl << '\n'
              << Color::RESET << '\n';
}

int main(int argc, char* argv[]) {
    Utils::CliCompletion completion("ayuda", "Lista de comandos y ejecutables de Cbita");
    completion.addCommand("list", "Lista todos los ejecutables existentes en bin/");
    completion.addFlag("-h", "--help", "Muestra la tabla de ayuda");
    completion.addFlag("-v", "--version", "Muestra versión, autoría y licencia");
    if (completion.handle(argc, argv)) {
        return 0;
    }

    std::string_view argumento = (argc > 1) ? argv[1] : "";

    if (argumento == "-v" || argumento == "--version") {
        Utils::License::printVersionNotice("ayuda", "0.1.0");
    } else if (argumento == "list") {
        listarEjecutables();
    } else {
        mostrarTablaAyuda();
    }

    return 0;
}
