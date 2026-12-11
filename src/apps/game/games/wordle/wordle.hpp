// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GAME_WORDLE_HPP
#define CBITA_GAME_WORDLE_HPP

#include "games/wordle/wordle_evaluator.hpp"
#include "games/wordle/wordle_game.hpp"
#include "games/wordle/wordle_storage.hpp"
#include "games/wordle/wordle_text.hpp"
#include "games/wordle/wordle_types.hpp"
#include "games/wordle/wordle_ui.hpp"

#include <string_view>
#include <vector>

namespace cbita::games {

/**
 * @brief Punto de entrada CLI del subcomando `game wordle [config|stats|history|help]`.
 */
int runWordle(const std::vector<std::string_view>& args);

} // namespace cbita::games

#endif
