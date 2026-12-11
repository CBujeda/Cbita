// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GAME_WORDLE_EVALUATOR_HPP
#define CBITA_GAME_WORDLE_EVALUATOR_HPP

#include "games/wordle/wordle_types.hpp"

#include <array>
#include <map>
#include <string>
#include <vector>

namespace cbita::games {

/**
 * @brief Evalúa un intento de 5 letras contra la palabra objetivo con soporte exacto
 *        para letras repetidas.
 */
std::array<LetterStatus, kWordleWordLength> evaluateWordleGuess(
    const std::vector<std::string>& target,
    const std::vector<std::string>& guess);

/**
 * @brief Recalcula el mejor estado conocido de cada tecla a partir de los intentos hechos.
 */
std::map<std::string, LetterStatus> computeKeyboardStatus(
    const std::vector<std::vector<std::string>>& guessesLetters,
    const std::vector<std::array<LetterStatus, kWordleWordLength>>& guessResults);

} // namespace cbita::games

#endif
