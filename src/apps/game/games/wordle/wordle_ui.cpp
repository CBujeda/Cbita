// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "games/wordle/wordle_ui.hpp"

#include "games/wordle/wordle_text.hpp"

#include <algorithm>
#include <string>

namespace cbita::games {

void WordleUI::draw(const WordleGame& game, cbitui::Screen& screen) {
    using namespace cbitui;

    if (screen.width() < kMinTermWidth || screen.height() < kMinTermHeight) {
        const int cy = std::max(0, screen.height() / 2 - 1);
        Drawing::drawText(screen, {0, cy, screen.width(), 1},
                          "Terminal demasiado pequeña para Wordle",
                          Style{}.withForeground(Color::BrightYellow()).withBold(), Alignment::Center);
        Drawing::drawText(screen, {0, cy + 1, screen.width(), 1},
                          "Mínimo: " + std::to_string(kMinTermWidth) + "x" + std::to_string(kMinTermHeight),
                          Style{}.withForeground(Color::White()), Alignment::Center);
        return;
    }

    const int originX = (screen.width() - kMinTermWidth) / 2;
    const int originY = (screen.height() - kMinTermHeight) / 2;

    switch (game.screenMode()) {
        case WordleScreenMode::Play:
            drawPlayScreen(game, screen, originX, originY);
            break;
        case WordleScreenMode::Config:
            drawConfigScreen(game, screen, originX, originY);
            break;
        case WordleScreenMode::History:
            drawHistoryScreen(game, screen, originX, originY);
            break;
    }
}

void WordleUI::drawPlayScreen(const WordleGame& game, cbitui::Screen& screen, int originX, int originY) {
    using namespace cbitui;

    const Rect frame{originX, originY, kMinTermWidth, kMinTermHeight};
    const Style borderStyle = Style{}.withForeground(Color::Cyan());
    const Style titleStyle = Style{}.withForeground(Color::BrightYellow()).withBold();

    Drawing::drawBox(screen, frame, BorderStyle::Ascii, borderStyle, "W O R D L E", titleStyle);

    const std::string langTag = "[" + wordle_text::toUpperUtf8(game.config().language) + "]";
    const std::string modeTag = game.config().dailyLimit ? "DIARIO" : "LIBRE";
    const std::string header = " Idioma: " + langTag + " | " + game.today() +
                               " | " + modeTag + " | V:" + std::to_string(game.stats().won) +
                               " Racha:" + std::to_string(game.stats().streak);
    Drawing::drawText(screen, {originX + 1, originY + 1, kMinTermWidth - 2, 1}, header,
                      Style{}.withForeground(Color::BrightWhite()).withBold(), Alignment::Center);

    screen.putChar(originX, originY + 2, '+', borderStyle);
    Drawing::drawHorizontalLine(screen, originX + 1, originY + 2, kMinTermWidth - 2, "-", borderStyle);
    screen.putChar(originX + kMinTermWidth - 1, originY + 2, '+', borderStyle);

    const int boardX = originX + (kMinTermWidth - 21) / 2;
    drawBoard(game, screen, boardX, originY + 3);

    Drawing::drawText(screen, {originX + 2, originY + 16, kMinTermWidth - 4, 1},
                      game.statusMessage(),
                      Style{}.withForeground(game.statusColor()).withBold(),
                      Alignment::Center);

    drawKeyboard(game, screen, originX + 1, originY + 17);

    screen.putChar(originX, originY + 20, '+', borderStyle);
    Drawing::drawHorizontalLine(screen, originX + 1, originY + 20, kMinTermWidth - 2, "-", borderStyle);
    screen.putChar(originX + kMinTermWidth - 1, originY + 20, '+', borderStyle);

    const std::string footer = (game.isFinished() && !game.isDailyLocked())
        ? "[Enter] Nueva palabra  [Tab] Config  [Ctrl+H] Historial  [Esc] Salir"
        : "[A-Z/Ñ] Letra [Bksp] Borrar [Enter] Probar [Tab] Config [Esc] Salir";
    Drawing::drawText(screen, {originX + 1, originY + 21, kMinTermWidth - 2, 1},
                      footer, Style{}.withForeground(Color::BrightBlack()), Alignment::Center);
}

void WordleUI::drawBoard(const WordleGame& game, cbitui::Screen& screen, int startX, int startY) {
    using namespace cbitui;

    const Style gridStyle = Style{}.withForeground(Color::BrightBlack());
    const Style activeGridStyle = Style{}.withForeground(Color::BrightCyan());
    const std::string hLine = "+---+---+---+---+---+";

    const auto& guesses = game.guessesLetters();
    const auto& results = game.guessResults();
    const auto& input = game.currentInput();
    const int activeRow = game.isFinished() ? -1 : static_cast<int>(guesses.size());

    for (int row = 0; row < WordleGame::kMaxAttempts; ++row) {
        const int yLine = startY + row * 2;
        const int yCell = yLine + 1;
        const bool isCurrent = (row == activeRow);

        screen.putText(startX, yLine, hLine, isCurrent ? activeGridStyle : gridStyle);

        for (int col = 0; col < WordleGame::kWordLength; ++col) {
            const int cx = startX + col * 4;
            screen.putChar(cx, yCell, '|', isCurrent ? activeGridStyle : gridStyle);

            std::string letter = " ";
            Style cellStyle = Style{}.withForeground(Color::White());

            if (row < static_cast<int>(guesses.size())) {
                const auto rIdx = static_cast<std::size_t>(row);
                const auto cIdx = static_cast<std::size_t>(col);
                letter = guesses[rIdx][cIdx];
                const LetterStatus st = results[rIdx][cIdx];
                if (st == LetterStatus::Correct) {
                    cellStyle = Style{}.withForeground(Color::Black()).withBackground(Color::BrightGreen()).withBold();
                } else if (st == LetterStatus::Present) {
                    cellStyle = Style{}.withForeground(Color::Black()).withBackground(Color::BrightYellow()).withBold();
                } else {
                    cellStyle = Style{}.withForeground(Color::White()).withBackground(Color::BrightBlack()).withBold();
                }
            } else if (isCurrent) {
                if (col < static_cast<int>(input.size())) {
                    letter = input[static_cast<std::size_t>(col)];
                    cellStyle = Style{}.withForeground(Color::BrightWhite()).withBold();
                } else if (col == static_cast<int>(input.size())) {
                    letter = "_";
                    cellStyle = Style{}.withForeground(Color::BrightCyan()).withBold();
                }
            }

            screen.putText(cx + 1, yCell, " " + letter + " ", cellStyle, 3);
        }
        screen.putChar(startX + WordleGame::kWordLength * 4, yCell, '|',
                       isCurrent ? activeGridStyle : gridStyle);
    }

    screen.putText(startX, startY + WordleGame::kMaxAttempts * 2, hLine, gridStyle);
}

void WordleUI::drawKeyboard(const WordleGame& game, cbitui::Screen& screen, int areaX, int startY) {
    using namespace cbitui;

    static const std::vector<std::vector<std::string>> kRows = {
        {"Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P"},
        {"A", "S", "D", "F", "G", "H", "J", "K", "L", "Ñ"},
        {"Z", "X", "C", "V", "B", "N", "M"}
    };

    const auto& kbStatus = game.keyboardStatus();
    const int areaWidth = kMinTermWidth - 2;

    for (std::size_t r = 0; r < kRows.size(); ++r) {
        const auto& rowKeys = kRows[r];
        const int rowWidth = static_cast<int>(rowKeys.size()) * 3;
        int curX = areaX + (areaWidth - rowWidth) / 2;

        for (const auto& keyLetter : rowKeys) {
            LetterStatus st = LetterStatus::Unknown;
            const auto it = kbStatus.find(keyLetter);
            if (it != kbStatus.end()) {
                st = it->second;
            }

            Style style = Style{}.withForeground(Color::White());
            if (st == LetterStatus::Correct) {
                style = Style{}.withForeground(Color::Black()).withBackground(Color::BrightGreen()).withBold();
            } else if (st == LetterStatus::Present) {
                style = Style{}.withForeground(Color::Black()).withBackground(Color::BrightYellow()).withBold();
            } else if (st == LetterStatus::Absent) {
                style = Style{}.withForeground(Color::BrightBlack()).withDim();
            }

            screen.putText(curX, startY + static_cast<int>(r), "[" + keyLetter + "]", style, 3);
            curX += 3;
        }
    }
}

void WordleUI::drawConfigScreen(const WordleGame& game, cbitui::Screen& screen, int originX, int originY) {
    using namespace cbitui;

    const Rect frame{originX, originY, kMinTermWidth, kMinTermHeight};
    const Style borderStyle = Style{}.withForeground(Color::BrightYellow());
    const Style titleStyle = Style{}.withForeground(Color::BrightWhite()).withBold();
    Drawing::drawBox(screen, frame, BorderStyle::Ascii, borderStyle, "WORDLE - CONFIGURACION", titleStyle);

    const Style normal = Style{}.withForeground(Color::White());
    const Style selected = Style{}.withForeground(Color::Black()).withBackground(Color::BrightCyan()).withBold();
    const Style dim = Style{}.withForeground(Color::BrightBlack());

    const int x = originX + 4;
    const int w = kMinTermWidth - 8;
    const int cur = game.configCursor();

    Drawing::drawText(screen, {x, originY + 2, w, 1},
                      "Usa [↑/↓] para elegir y [Enter / ← / →] para cambiar:",
                      Style{}.withForeground(Color::BrightCyan()));

    const std::string opt0 = (cur == 0 ? "> " : "  ") +
                             std::string("Idioma activo      : < ") +
                             WordleStorage::languageDisplayName(game.config().language) + " >";
    const std::string opt1 = (cur == 1 ? "> " : "  ") +
                             std::string("Limite 1 por dia   : < ") +
                             (game.config().dailyLimit ? "ACTIVADO (ON)" : "DESACTIVADO (OFF)") + " >";
    const std::string opt2 = (cur == 2 ? "> " : "  ") +
                             std::string("[ Ver estadisticas e historial ]");
    const std::string opt3 = (cur == 3 ? "> " : "  ") +
                             std::string("[ Volver al juego ]");

    Drawing::drawText(screen, {x, originY + 4, w, 1}, opt0, cur == 0 ? selected : normal);
    Drawing::drawText(screen, {x, originY + 6, w, 1}, opt1, cur == 1 ? selected : normal);
    Drawing::drawText(screen, {x, originY + 8, w, 1}, opt2, cur == 2 ? selected : normal);
    Drawing::drawText(screen, {x, originY + 10, w, 1}, opt3, cur == 3 ? selected : normal);

    std::string langsList;
    const auto& langs = game.availableLanguages();
    for (std::size_t i = 0; i < langs.size(); ++i) {
        if (i > 0) langsList += ", ";
        langsList += langs[i];
    }

    const WordleStats& st = game.stats();
    const int winPct = (st.played > 0) ? (st.won * 100 / st.played) : 0;

    Drawing::drawHorizontalLine(screen, originX + 2, originY + 12, kMinTermWidth - 4, "-", dim);
    Drawing::drawText(screen, {x, originY + 13, w, 1},
                      "Idiomas detectados : " + (langsList.empty() ? "(ninguno)" : langsList), normal);
    Drawing::drawText(screen, {x, originY + 14, w, 1},
                      "Diccionario activo : " + std::to_string(game.dictionarySize()) +
                          " palabras (" + std::to_string(game.usedWordsCount()) + " usadas)", normal);
    Drawing::drawText(screen, {x, originY + 16, w, 1},
                      "Estadisticas       : " + std::to_string(st.played) + " jug | " +
                          std::to_string(st.won) + " vic (" + std::to_string(winPct) + "%) | Racha: " +
                          std::to_string(st.streak) + "/" + std::to_string(st.maxStreak),
                      Style{}.withForeground(Color::BrightGreen()));
    Drawing::drawText(screen, {x, originY + 18, w, 1},
                      "Carpeta assets     : " + game.storage().baseDir().string(), dim);
    Drawing::drawText(screen, {originX + 1, originY + 21, kMinTermWidth - 2, 1},
                      "Añade idiomas colocando <codigo>.txt en assets/wordle/lang/  [Esc] Volver",
                      dim, Alignment::Center);
}

void WordleUI::drawHistoryScreen(const WordleGame& game, cbitui::Screen& screen, int originX, int originY) {
    using namespace cbitui;

    const Rect frame{originX, originY, kMinTermWidth, kMinTermHeight};
    const Style borderStyle = Style{}.withForeground(Color::BrightGreen());
    const Style titleStyle = Style{}.withForeground(Color::BrightWhite()).withBold();
    Drawing::drawBox(screen, frame, BorderStyle::Ascii, borderStyle, "WORDLE - HISTORIAL Y STATS", titleStyle);

    const Style normal = Style{}.withForeground(Color::White());
    const Style dim = Style{}.withForeground(Color::BrightBlack());
    const WordleStats& st = game.stats();
    const int winPct = (st.played > 0) ? (st.won * 100 / st.played) : 0;

    const int x = originX + 3;
    const int w = kMinTermWidth - 6;

    Drawing::drawText(screen, {x, originY + 2, w, 1},
                      "Jugadas: " + std::to_string(st.played) +
                          "   Victorias: " + std::to_string(st.won) + " (" + std::to_string(winPct) + "%)" +
                          "   Racha: " + std::to_string(st.streak) + " (Max " + std::to_string(st.maxStreak) + ")",
                      Style{}.withForeground(Color::BrightYellow()).withBold(), Alignment::Center);

    // Distribución de victorias por número de intentos (1..6)
    int maxBucket = 1;
    for (int count : st.distribution) {
        maxBucket = std::max(maxBucket, count);
    }

    Drawing::drawText(screen, {x, originY + 4, w, 1}, "Distribucion de victorias:",
                      Style{}.withForeground(Color::BrightCyan()).withBold());

    for (int i = 0; i < kWordleMaxAttempts; ++i) {
        const int count = st.distribution[static_cast<std::size_t>(i)];
        const int barLen = (count > 0) ? std::max(1, (count * 26) / maxBucket) : 0;
        const std::string bar(static_cast<std::size_t>(barLen), '#');
        const std::string line = "  " + std::to_string(i + 1) + "/6 | " + bar + " (" + std::to_string(count) + ")";
        Drawing::drawText(screen, {x, originY + 5 + i, w, 1}, line,
                          count > 0 ? Style{}.withForeground(Color::BrightGreen()) : dim);
    }

    Drawing::drawHorizontalLine(screen, originX + 2, originY + 12, kMinTermWidth - 4, "-", dim);
    Drawing::drawText(screen, {x, originY + 13, w, 1}, "Ultimas partidas guardadas:",
                      Style{}.withForeground(Color::BrightCyan()).withBold());

    const auto& hist = game.history();
    if (hist.empty()) {
        Drawing::drawText(screen, {x, originY + 15, w, 1}, "(Aun no hay partidas finalizadas)", dim);
    } else {
        const int maxRows = 6;
        const int total = static_cast<int>(hist.size());
        const int startIdx = std::max(0, total - maxRows);
        int rowY = originY + 14;
        for (int i = total - 1; i >= startIdx && rowY <= originY + 19; --i, ++rowY) {
            const auto& rec = hist[static_cast<std::size_t>(i)];
            const std::string tag = rec.won ? "GANADA " : "PERDIDA";
            const std::string line = rec.date + "  " +
                                     wordle_text::toUpperUtf8(rec.targetDisplay) + "  " +
                                     tag + " (" + std::to_string(rec.attempts) + "/6)";
            Drawing::drawText(screen, {x, rowY, w, 1}, line,
                              rec.won ? Style{}.withForeground(Color::BrightGreen())
                                      : Style{}.withForeground(Color::BrightRed()));
        }
    }

    Drawing::drawText(screen, {originX + 1, originY + 21, kMinTermWidth - 2, 1},
                      "[Esc / Enter / Tab] Volver al juego", normal, Alignment::Center);
}

} // namespace cbita::games
