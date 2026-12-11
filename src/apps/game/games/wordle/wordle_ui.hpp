// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GAME_WORDLE_UI_HPP
#define CBITA_GAME_WORDLE_UI_HPP

#include "games/wordle/wordle_game.hpp"

#include <cbitui/cbitui.hpp>

namespace cbita::games {

/**
 * @brief Renderizador ASCII + colores en CbitUI para las pantallas de Wordle.
 */
class WordleUI {
public:
    static constexpr int kMinTermWidth = 62;
    static constexpr int kMinTermHeight = 23;

    static void draw(const WordleGame& game, cbitui::Screen& screen);

private:
    static void drawPlayScreen(const WordleGame& game, cbitui::Screen& screen, int originX, int originY);
    static void drawBoard(const WordleGame& game, cbitui::Screen& screen, int startX, int startY);
    static void drawKeyboard(const WordleGame& game, cbitui::Screen& screen, int areaX, int startY);
    static void drawConfigScreen(const WordleGame& game, cbitui::Screen& screen, int originX, int originY);
    static void drawHistoryScreen(const WordleGame& game, cbitui::Screen& screen, int originX, int originY);
};

} // namespace cbita::games

#endif
