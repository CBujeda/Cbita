// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "games/marcianos/marcianos.hpp"
#include "games/pong/pong.hpp"
#include "games/wordle/wordle.hpp"
#include "utils/cliCompletion.hpp"
#include "utils/licenseInfo.hpp"

#include <functional>
#include <iostream>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace {

using GameFunc = std::function<int(const std::vector<std::string_view>&)>;

struct GameEntry {
    std::string_view name;
    std::string_view description;
    GameFunc run;
};

const std::vector<GameEntry> kGames = {
    {
        "marcianos",
        "Space Invaders clásico en la terminal (CbitUI)",
        [](const std::vector<std::string_view>&) { return cbita::games::runMarcianos(); }
    },
    {
        "wordle",
        "Wordle diario en ASCII con colores y configuración de idioma",
        cbita::games::runWordle
    },
    {
        "pong",
        "Pong clásico (1P vs CPU o 2P local) en la terminal (CbitUI)",
        cbita::games::runPong
    }
};

void printHelp(std::string_view programName) {
    std::cout << "Uso: " << programName << " <juego | comando> [opciones]\n\n"
              << "Juegos disponibles:\n";
    for (const auto& game : kGames) {
        std::cout << "  " << game.name << "  - " << game.description << '\n';
    }
    std::cout << "\nComandos:\n"
              << "  list       - Muestra la lista de juegos disponibles\n"
              << "  help       - Muestra esta ayuda\n";
}

void printList() {
    std::cout << "Juegos disponibles:\n";
    for (const auto& game : kGames) {
        std::cout << "  - " << game.name << ": " << game.description << '\n';
    }
}

} // namespace

int main(int argc, char* argv[]) {
    Utils::CliCompletion completion("game", "Minijuegos interactivos para terminal");
    completion.addCommand("marcianos", "Space Invaders clásico en la terminal (CbitUI)");
    Utils::CommandDef wordleDef;
    wordleDef.name = "wordle";
    wordleDef.description = "Wordle diario en ASCII con colores";
    wordleDef.subcommands = {
        {"config",  "Ver o cambiar idioma y opciones de Wordle", {}, {}, {}, false},
        {"stats",   "Ver estadísticas, rachas y distribución de Wordle", {}, {}, {}, false},
        {"history", "Ver historial completo de partidas de Wordle", {}, {}, {}, false}
    };
    completion.addCommand(std::move(wordleDef));
    Utils::CommandDef pongDef;
    pongDef.name = "pong";
    pongDef.description = "Pong clásico (1P vs CPU o 2P local) en la terminal";
    pongDef.subcommands = {
        {"1p", "Inicia directamente 1 Jugador vs CPU", {}, {}, {}, false},
        {"2p", "Inicia directamente 2 Jugadores local", {}, {}, {}, false}
    };
    completion.addCommand(std::move(pongDef));
    completion.addCommand("list", "Muestra la lista de juegos disponibles");
    completion.addCommand("help", "Muestra esta ayuda");
    completion.addFlag("-h", "--help", "Muestra esta ayuda");
    completion.addFlag("-v", "--version", "Muestra versión, autoría y licencia");
    if (completion.handle(argc, argv)) {
        return 0;
    }

    if (argc < 2) {
        printHelp(argv[0]);
        return 0;
    }

    const std::string_view command = argv[1];

    if (command == "-v" || command == "--version") {
        Utils::License::printVersionNotice("game", "0.1.2");
        return 0;
    }

    if (command == "help" || command == "-h" || command == "--help") {
        printHelp(argv[0]);
        return 0;
    }

    if (command == "list") {
        printList();
        return 0;
    }

    std::unordered_map<std::string_view, GameFunc> registry;
    for (const auto& game : kGames) {
        registry.emplace(game.name, game.run);
    }

    const auto it = registry.find(command);
    if (it != registry.end()) {
        std::vector<std::string_view> gameArgs;
        for (int i = 2; i < argc; ++i) {
            gameArgs.emplace_back(argv[i]);
        }
        return it->second(gameArgs);
    }

    std::cerr << "Juego desconocido: '" << command << "'. Usa 'game list' para ver los disponibles.\n";
    return 1;
}
