// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "games/wordle/wordle_evaluator.hpp"

namespace cbita::games {

std::array<LetterStatus, kWordleWordLength> evaluateWordleGuess(
    const std::vector<std::string>& target,
    const std::vector<std::string>& guess) {
    std::array<LetterStatus, kWordleWordLength> result{};
    result.fill(LetterStatus::Absent);

    if (static_cast<int>(target.size()) != kWordleWordLength ||
        static_cast<int>(guess.size()) != kWordleWordLength) {
        return result;
    }

    std::map<std::string, int> remaining;
    for (int i = 0; i < kWordleWordLength; ++i) {
        const auto idx = static_cast<std::size_t>(i);
        if (guess[idx] == target[idx]) {
            result[idx] = LetterStatus::Correct;
        } else {
            remaining[target[idx]] += 1;
        }
    }

    for (int i = 0; i < kWordleWordLength; ++i) {
        const auto idx = static_cast<std::size_t>(i);
        if (result[idx] == LetterStatus::Correct) {
            continue;
        }
        const auto it = remaining.find(guess[idx]);
        if (it != remaining.end() && it->second > 0) {
            result[idx] = LetterStatus::Present;
            it->second -= 1;
        }
    }

    return result;
}

std::map<std::string, LetterStatus> computeKeyboardStatus(
    const std::vector<std::vector<std::string>>& guessesLetters,
    const std::vector<std::array<LetterStatus, kWordleWordLength>>& guessResults) {
    std::map<std::string, LetterStatus> status;
    const std::size_t rows = std::min(guessesLetters.size(), guessResults.size());
    for (std::size_t row = 0; row < rows; ++row) {
        for (int col = 0; col < kWordleWordLength; ++col) {
            const auto c = static_cast<std::size_t>(col);
            const std::string& letter = guessesLetters[row][c];
            const LetterStatus st = guessResults[row][c];
            const auto it = status.find(letter);
            if (it == status.end() || static_cast<int>(st) > static_cast<int>(it->second)) {
                status[letter] = st;
            }
        }
    }
    return status;
}

} // namespace cbita::games
