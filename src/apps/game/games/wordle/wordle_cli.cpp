// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "games/wordle/wordle.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>

namespace cbita::games {

namespace {

void printWordleHelp() {
    std::cout << "Uso: game wordle [subcomando]\n\n"
              << "Subcomandos:\n"
              << "  (sin argumentos)           Inicia el juego interactivo Wordle\n"
              << "  config                     Muestra la configuracion actual y los idiomas\n"
              << "  config lang <codigo>       Cambia el idioma (p. ej. 'es')\n"
              << "  config daily <on|off>      Activa o desactiva el limite de 1 partida por dia\n"
              << "  stats                      Muestra estadisticas, rachas y distribucion\n"
              << "  history [N]                Muestra el historial de las ultimas N partidas (defecto 15)\n"
              << "  help                       Muestra esta ayuda\n";
}

int handleConfigCli(const std::vector<std::string_view>& args) {
    WordleStorage storage;
    storage.ensureInitialized();
    WordleConfig cfg = storage.loadConfig();
    const auto langs = storage.availableLanguages();

    if (args.size() == 1) {
        std::cout << "Configuracion de Wordle:\n"
                  << "  Idioma activo : " << WordleStorage::languageDisplayName(cfg.language) << '\n'
                  << "  Limite diario : " << (cfg.dailyLimit ? "ON (1 partida por dia)" : "OFF (modo libre)") << '\n'
                  << "  Carpeta datos : " << storage.baseDir().string() << '\n'
                  << "  Idiomas       : ";
        for (std::size_t i = 0; i < langs.size(); ++i) {
            if (i > 0) std::cout << ", ";
            std::cout << langs[i];
        }
        std::cout << '\n';
        return 0;
    }

    const std::string_view option = args[1];
    if (option == "lang" && args.size() >= 3) {
        const std::string code(args[2]);
        if (std::find(langs.begin(), langs.end(), code) == langs.end()) {
            std::cerr << "Idioma no disponible: '" << code
                      << "'. Coloca '" << code << ".txt' en " << storage.langDir().string() << '\n';
            return 1;
        }
        cfg.language = code;
        storage.saveConfig(cfg);
        std::cout << "Idioma cambiado a: " << WordleStorage::languageDisplayName(code) << '\n';
        return 0;
    }

    if (option == "daily" && args.size() >= 3) {
        const std::string_view val = args[2];
        if (val == "on" || val == "true" || val == "1") {
            cfg.dailyLimit = true;
        } else if (val == "off" || val == "false" || val == "0") {
            cfg.dailyLimit = false;
        } else {
            std::cerr << "Valor invalido para 'daily': usa 'on' o 'off'.\n";
            return 1;
        }
        storage.saveConfig(cfg);
        std::cout << "Limite diario: " << (cfg.dailyLimit ? "ON" : "OFF") << '\n';
        return 0;
    }

    printWordleHelp();
    return 1;
}

int handleStatsCli() {
    WordleStorage storage;
    storage.ensureInitialized();
    const WordleConfig cfg = storage.loadConfig();
    const WordleStats st = storage.loadStats(cfg.language);
    const WordleDailyState daily = storage.loadDailyState(cfg.language);
    const auto used = storage.loadUsedWords(cfg.language);
    const std::string today = wordle_text::currentDateIso();
    const int winPct = (st.played > 0) ? (st.won * 100 / st.played) : 0;

    std::cout << "=== ESTADISTICAS WORDLE (" << wordle_text::toUpperUtf8(cfg.language) << ") ===\n"
              << "  Partidas jugadas : " << st.played << '\n'
              << "  Victorias        : " << st.won << " (" << winPct << "%)\n"
              << "  Derrotas         : " << st.lost << '\n'
              << "  Racha actual     : " << st.streak << '\n'
              << "  Mejor racha      : " << st.maxStreak << '\n'
              << "  Palabras usadas  : " << used.size() << '\n'
              << "  Partida de hoy (" << today << "): "
              << (daily.date == today ? daily.status : "pendiente") << "\n\n"
              << "  Distribucion de victorias:\n";

    int maxBucket = 1;
    for (int c : st.distribution) {
        maxBucket = std::max(maxBucket, c);
    }
    for (int i = 0; i < kWordleMaxAttempts; ++i) {
        const int count = st.distribution[static_cast<std::size_t>(i)];
        const int barLen = (count > 0) ? std::max(1, (count * 20) / maxBucket) : 0;
        std::cout << "    " << (i + 1) << "/6 | "
                  << std::string(static_cast<std::size_t>(barLen), '#')
                  << " (" << count << ")\n";
    }
    return 0;
}

int handleHistoryCli(const std::vector<std::string_view>& args) {
    WordleStorage storage;
    storage.ensureInitialized();
    const WordleConfig cfg = storage.loadConfig();
    const auto history = storage.loadHistory(cfg.language);

    int limit = 15;
    if (args.size() >= 2) {
        const int parsed = std::atoi(std::string(args[1]).c_str());
        if (parsed > 0) {
            limit = parsed;
        }
    }

    std::cout << "=== HISTORIAL WORDLE (" << wordle_text::toUpperUtf8(cfg.language)
              << ", " << history.size() << " partidas) ===\n";
    if (history.empty()) {
        std::cout << "  (Aun no hay partidas registradas)\n";
        return 0;
    }

    const int total = static_cast<int>(history.size());
    const int start = std::max(0, total - limit);
    for (int i = total - 1; i >= start; --i) {
        const auto& rec = history[static_cast<std::size_t>(i)];
        std::cout << "  " << rec.date
                  << " | " << wordle_text::toUpperUtf8(rec.targetDisplay)
                  << " | " << (rec.won ? "GANADA " : "PERDIDA")
                  << " (" << rec.attempts << "/6)"
                  << " | " << wordle_text::joinChar(rec.guesses, ',') << '\n';
    }
    return 0;
}

} // namespace

int runWordle(const std::vector<std::string_view>& args) {
    if (!args.empty()) {
        if (args[0] == "help" || args[0] == "-h" || args[0] == "--help") {
            printWordleHelp();
            return 0;
        }
        if (args[0] == "config") {
            return handleConfigCli(args);
        }
        if (args[0] == "stats") {
            return handleStatsCli();
        }
        if (args[0] == "history") {
            return handleHistoryCli(args);
        }
        std::cerr << "Subcomando desconocido para wordle: '" << args[0] << "'.\n";
        printWordleHelp();
        return 1;
    }

    WordleGame game;
    if (!game.initialize()) {
        std::cerr << "Error inicializando Wordle: " << game.statusMessage() << '\n';
        return 1;
    }

    cbitui::TerminalSession session(true);
    if (!session.isActive()) {
        std::cerr << "Error al iniciar la terminal: " << session.getError() << '\n';
        return 1;
    }

    cbitui::Input input;
    cbitui::Size termSize = cbitui::Terminal::getSize();
    cbitui::Screen screen(termSize.width, termSize.height);
    cbitui::Renderer renderer;

    screen.clear();
    WordleUI::draw(game, screen);
    renderer.render(screen);

    while (!game.shouldQuit()) {
        cbitui::KeyEvent ke;
        bool redraw = false;
        if (input.pollKey(ke, 80)) {
            game.handleKey(ke);
            redraw = true;
        }

        const cbitui::Size currentSize = cbitui::Terminal::getSize();
        if (currentSize != screen.size()) {
            screen.resize(currentSize.width, currentSize.height);
            renderer.invalidate();
            redraw = true;
        }

        if (redraw && !game.shouldQuit()) {
            screen.clear();
            WordleUI::draw(game, screen);
            renderer.render(screen);
        }
    }

    return 0;
}

} // namespace cbita::games
