// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GAME_WORDLE_GAME_HPP
#define CBITA_GAME_WORDLE_GAME_HPP

#include "games/wordle/wordle_storage.hpp"
#include "games/wordle/wordle_types.hpp"

#include <cbitui/cbitui.hpp>

#include <array>
#include <map>
#include <random>
#include <string>
#include <unordered_set>
#include <vector>

namespace cbita::games {

/**
 * @brief Pantallas interactivas disponibles dentro de Wordle.
 */
enum class WordleScreenMode {
    Play,
    Config,
    History
};

/**
 * @brief Motor de estado y reglas de Wordle (desacoplado del renderizado).
 */
class WordleGame {
public:
    static constexpr int kWordLength = kWordleWordLength;
    static constexpr int kMaxAttempts = kWordleMaxAttempts;

    explicit WordleGame(WordleStorage storage = WordleStorage{}, std::string todayDate = {});

    bool initialize();
    void handleKey(const cbitui::KeyEvent& keyEvent);

    // Consultas de estado para UI y tests
    bool shouldQuit() const { return quit_; }
    bool isDailyLocked() const;
    bool isFinished() const;

    WordleScreenMode screenMode() const { return mode_; }
    int configCursor() const { return configCursor_; }

    const std::string& today() const { return today_; }
    const WordleStorage& storage() const { return storage_; }
    const WordleConfig& config() const { return config_; }
    const WordleDailyState& dailyState() const { return dailyState_; }
    const WordleStats& stats() const { return stats_; }
    const std::vector<WordleMatchRecord>& history() const { return history_; }
    const std::vector<std::string>& availableLanguages() const { return availableLangs_; }
    std::size_t dictionarySize() const { return dictionary_.size(); }
    std::size_t usedWordsCount() const { return usedWordsCount_; }

    const std::vector<std::vector<std::string>>& guessesLetters() const { return guessesLetters_; }
    const std::vector<std::array<LetterStatus, kWordLength>>& guessResults() const { return guessResults_; }
    const std::vector<std::string>& currentInput() const { return currentInput_; }
    const std::map<std::string, LetterStatus>& keyboardStatus() const { return keyboardStatus_; }

    const std::string& statusMessage() const { return statusMessage_; }
    cbitui::Color statusColor() const { return statusColor_; }

private:
    void loadLanguageData(const std::string& lang);
    void prepareSession(bool forceNewWord);
    WordEntry pickUnusedWord();
    void submitCurrentGuess();
    void handleConfigKey(const cbitui::KeyEvent& ke);
    void handleHistoryKey(const cbitui::KeyEvent& ke);

    WordleStorage storage_;
    std::string today_;
    WordleConfig config_{};
    WordleDailyState dailyState_{};
    WordleStats stats_{};
    std::vector<WordleMatchRecord> history_;

    std::vector<std::string> availableLangs_;
    std::vector<WordEntry> dictionary_;
    std::unordered_set<std::string> validWords_;
    std::size_t usedWordsCount_ = 0;

    std::vector<std::string> targetLetters_;
    std::vector<std::vector<std::string>> guessesLetters_;
    std::vector<std::array<LetterStatus, kWordLength>> guessResults_;
    std::vector<std::string> currentInput_;
    std::map<std::string, LetterStatus> keyboardStatus_;

    WordleScreenMode mode_ = WordleScreenMode::Play;
    int configCursor_ = 0;

    std::string statusMessage_;
    cbitui::Color statusColor_ = cbitui::Color::BrightCyan();
    bool quit_ = false;
    std::mt19937 rng_;
};

} // namespace cbita::games

#endif
