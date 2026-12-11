// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "games/wordle/wordle_game.hpp"

#include "games/wordle/wordle_evaluator.hpp"
#include "games/wordle/wordle_text.hpp"

#include <algorithm>
#include <chrono>

namespace cbita::games {

WordleGame::WordleGame(WordleStorage storage, std::string todayDate)
    : storage_(std::move(storage)),
      today_(todayDate.empty() ? wordle_text::currentDateIso() : std::move(todayDate)),
      rng_(static_cast<unsigned int>(
          std::chrono::steady_clock::now().time_since_epoch().count())) {}

bool WordleGame::initialize() {
    if (!storage_.ensureInitialized()) {
        statusMessage_ = "Error al crear carpeta de assets/wordle.";
        statusColor_ = cbitui::Color::BrightRed();
        return false;
    }

    availableLangs_ = storage_.availableLanguages();
    config_ = storage_.loadConfig();
    if (std::find(availableLangs_.begin(), availableLangs_.end(), config_.language) == availableLangs_.end()) {
        config_.language = availableLangs_.empty() ? "es" : availableLangs_.front();
        storage_.saveConfig(config_);
    }

    loadLanguageData(config_.language);
    if (dictionary_.empty()) {
        statusMessage_ = "No se pudo cargar el diccionario de idioma '" + config_.language + "'.";
        statusColor_ = cbitui::Color::BrightRed();
        return false;
    }

    prepareSession(false);
    return true;
}

void WordleGame::loadLanguageData(const std::string& lang) {
    dictionary_ = storage_.loadDictionary(lang);
    validWords_.clear();
    validWords_.reserve(dictionary_.size());
    for (const auto& entry : dictionary_) {
        validWords_.insert(entry.normalized);
    }

    dailyState_ = storage_.loadDailyState(lang);
    stats_ = storage_.loadStats(lang);
    history_ = storage_.loadHistory(lang);
    usedWordsCount_ = storage_.loadUsedWords(lang).size();
}

WordEntry WordleGame::pickUnusedWord() {
    const auto used = storage_.loadUsedWords(config_.language);
    std::vector<const WordEntry*> candidates;
    candidates.reserve(dictionary_.size());

    for (const auto& entry : dictionary_) {
        if (used.find(entry.normalized) == used.end()) {
            candidates.push_back(&entry);
        }
    }

    // Si ya se han usado todas las palabras del diccionario, reiniciamos solo el ciclo de usadas
    if (candidates.empty()) {
        storage_.clearUsedWords(config_.language);
        for (const auto& entry : dictionary_) {
            candidates.push_back(&entry);
        }
    }

    std::uniform_int_distribution<std::size_t> dist(0, candidates.size() - 1);
    const WordEntry chosen = *candidates[dist(rng_)];
    storage_.appendUsedWord(config_.language, today_, chosen);
    usedWordsCount_ = storage_.loadUsedWords(config_.language).size();
    return chosen;
}

void WordleGame::prepareSession(bool forceNewWord) {
    currentInput_.clear();
    guessesLetters_.clear();
    guessResults_.clear();
    keyboardStatus_.clear();

    const bool sameDay = (dailyState_.date == today_);
    const bool sameLang = (dailyState_.language == config_.language);
    const bool hasValidTarget = !dailyState_.targetNorm.empty() &&
                                static_cast<int>(wordle_text::splitNormalizedLetters(dailyState_.targetNorm).size()) == kWordLength;

    if (!forceNewWord && sameDay && sameLang && hasValidTarget) {
        targetLetters_ = wordle_text::splitNormalizedLetters(dailyState_.targetNorm);
        for (const auto& g : dailyState_.guesses) {
            auto letters = wordle_text::splitNormalizedLetters(g);
            if (static_cast<int>(letters.size()) == kWordLength) {
                guessResults_.push_back(evaluateWordleGuess(targetLetters_, letters));
                guessesLetters_.push_back(std::move(letters));
            }
        }
        keyboardStatus_ = computeKeyboardStatus(guessesLetters_, guessResults_);

        if (dailyState_.status == "won") {
            statusMessage_ = "¡Acertaste hoy (" + wordle_text::toUpperUtf8(dailyState_.targetDisplay) +
                             ")! " + (config_.dailyLimit ? "Vuelve mañana." : "[Enter] Nueva palabra.");
            statusColor_ = cbitui::Color::BrightGreen();
        } else if (dailyState_.status == "lost") {
            statusMessage_ = "Palabra de hoy: " + wordle_text::toUpperUtf8(dailyState_.targetDisplay) +
                             ". " + (config_.dailyLimit ? "Vuelve mañana." : "[Enter] Nueva palabra.");
            statusColor_ = cbitui::Color::BrightRed();
        } else {
            statusMessage_ = "Adivina la palabra de 5 letras (" +
                             WordleStorage::languageDisplayName(config_.language) + ")";
            statusColor_ = cbitui::Color::BrightCyan();
        }
        return;
    }

    const WordEntry chosen = pickUnusedWord();
    dailyState_.date = today_;
    dailyState_.language = config_.language;
    dailyState_.targetNorm = chosen.normalized;
    dailyState_.targetDisplay = chosen.original;
    dailyState_.status = "in_progress";
    dailyState_.guesses.clear();
    storage_.saveDailyState(config_.language, dailyState_);

    targetLetters_ = wordle_text::splitNormalizedLetters(dailyState_.targetNorm);
    statusMessage_ = "Adivina la palabra de 5 letras (" +
                     WordleStorage::languageDisplayName(config_.language) + ")";
    statusColor_ = cbitui::Color::BrightCyan();
}

bool WordleGame::isFinished() const {
    return dailyState_.status == "won" || dailyState_.status == "lost";
}

bool WordleGame::isDailyLocked() const {
    return config_.dailyLimit && dailyState_.date == today_ && isFinished();
}

void WordleGame::submitCurrentGuess() {
    if (isFinished()) {
        return;
    }

    if (static_cast<int>(currentInput_.size()) < kWordLength) {
        statusMessage_ = "Faltan letras: escribe una palabra de 5 letras.";
        statusColor_ = cbitui::Color::BrightYellow();
        return;
    }

    const std::string guessNorm = wordle_text::joinLetters(currentInput_);
    if (validWords_.find(guessNorm) == validWords_.end()) {
        statusMessage_ = "'" + guessNorm + "' no está en el diccionario (" + config_.language + ").";
        statusColor_ = cbitui::Color::BrightRed();
        return;
    }

    const auto eval = evaluateWordleGuess(targetLetters_, currentInput_);
    guessesLetters_.push_back(currentInput_);
    guessResults_.push_back(eval);
    dailyState_.guesses.push_back(guessNorm);
    currentInput_.clear();
    keyboardStatus_ = computeKeyboardStatus(guessesLetters_, guessResults_);

    const bool allCorrect = std::all_of(eval.begin(), eval.end(),
                                        [](LetterStatus st) { return st == LetterStatus::Correct; });

    if (allCorrect) {
        dailyState_.status = "won";
        statusMessage_ = "¡VICTORIA en " + std::to_string(guessesLetters_.size()) + "/" +
                         std::to_string(kMaxAttempts) + "! (" +
                         wordle_text::toUpperUtf8(dailyState_.targetDisplay) + ")";
        statusColor_ = cbitui::Color::BrightGreen();
    } else if (static_cast<int>(guessesLetters_.size()) >= kMaxAttempts) {
        dailyState_.status = "lost";
        statusMessage_ = "Sin intentos. La palabra era: " +
                         wordle_text::toUpperUtf8(dailyState_.targetDisplay);
        statusColor_ = cbitui::Color::BrightRed();
    } else {
        const int left = kMaxAttempts - static_cast<int>(guessesLetters_.size());
        statusMessage_ = "Te quedan " + std::to_string(left) +
                         (left == 1 ? " intento." : " intentos.");
        statusColor_ = cbitui::Color::BrightCyan();
    }

    // Guardar progreso del día por idioma
    storage_.saveDailyState(config_.language, dailyState_);

    // Si terminó la partida, anexar al historial append-only y actualizar stats acumuladas
    if (isFinished()) {
        WordleMatchRecord record;
        record.date = dailyState_.date;
        record.language = config_.language;
        record.targetNorm = dailyState_.targetNorm;
        record.targetDisplay = dailyState_.targetDisplay;
        record.won = (dailyState_.status == "won");
        record.attempts = static_cast<int>(dailyState_.guesses.size());
        record.guesses = dailyState_.guesses;

        stats_ = storage_.recordFinishedMatch(record);
        history_ = storage_.loadHistory(config_.language);
    }
}

void WordleGame::handleKey(const cbitui::KeyEvent& ke) {
    if (ke.key == cbitui::Key::Character && ke.ctrl && ke.character == 'c') {
        quit_ = true;
        return;
    }

    if (mode_ == WordleScreenMode::Config) {
        handleConfigKey(ke);
        return;
    }

    if (mode_ == WordleScreenMode::History) {
        handleHistoryKey(ke);
        return;
    }

    if (ke.key == cbitui::Key::Escape) {
        quit_ = true;
        return;
    }

    if (ke.key == cbitui::Key::Tab ||
        (ke.key == cbitui::Key::Character && ke.ctrl && ke.character == 'o')) {
        availableLangs_ = storage_.availableLanguages();
        mode_ = WordleScreenMode::Config;
        configCursor_ = 0;
        return;
    }

    if (ke.key == cbitui::Key::Character && ke.ctrl && ke.character == 'h') {
        history_ = storage_.loadHistory(config_.language);
        stats_ = storage_.loadStats(config_.language);
        mode_ = WordleScreenMode::History;
        return;
    }

    if (isFinished()) {
        if (ke.key == cbitui::Key::Enter) {
            if (isDailyLocked()) {
                statusMessage_ = "Ya jugaste hoy (" + today_ + "). Cambia modo diario en [Tab] o vuelve mañana.";
                statusColor_ = cbitui::Color::BrightYellow();
            } else {
                prepareSession(true);
            }
        }
        return;
    }

    if (ke.key == cbitui::Key::Backspace) {
        if (!currentInput_.empty()) {
            currentInput_.pop_back();
        }
        return;
    }

    if (ke.key == cbitui::Key::Enter) {
        submitCurrentGuess();
        return;
    }

    if (ke.key == cbitui::Key::Character && !ke.ctrl && !ke.alt && !ke.text.empty()) {
        if (static_cast<int>(currentInput_.size()) >= kWordLength) {
            return;
        }
        const auto letters = wordle_text::splitNormalizedLetters(ke.text);
        if (!letters.empty()) {
            currentInput_.push_back(letters.front());
        }
    }
}

void WordleGame::handleConfigKey(const cbitui::KeyEvent& ke) {
    if (ke.key == cbitui::Key::Escape || ke.key == cbitui::Key::Tab) {
        mode_ = WordleScreenMode::Play;
        return;
    }

    constexpr int kMenuItems = 4;
    if (ke.key == cbitui::Key::ArrowUp) {
        configCursor_ = (configCursor_ + kMenuItems - 1) % kMenuItems;
        return;
    }
    if (ke.key == cbitui::Key::ArrowDown) {
        configCursor_ = (configCursor_ + 1) % kMenuItems;
        return;
    }

    const bool activate = (ke.key == cbitui::Key::Enter) ||
                          (ke.key == cbitui::Key::Character && !ke.ctrl && !ke.alt && ke.character == ' ') ||
                          (ke.key == cbitui::Key::ArrowLeft) ||
                          (ke.key == cbitui::Key::ArrowRight);
    if (!activate) {
        return;
    }

    if (configCursor_ == 0 && !availableLangs_.empty()) {
        const auto it = std::find(availableLangs_.begin(), availableLangs_.end(), config_.language);
        std::size_t idx = (it == availableLangs_.end())
            ? 0
            : static_cast<std::size_t>(std::distance(availableLangs_.begin(), it));
        if (ke.key == cbitui::Key::ArrowLeft) {
            idx = (idx + availableLangs_.size() - 1) % availableLangs_.size();
        } else {
            idx = (idx + 1) % availableLangs_.size();
        }
        const std::string newLang = availableLangs_[idx];
        if (newLang != config_.language) {
            config_.language = newLang;
            storage_.saveConfig(config_);
            loadLanguageData(config_.language);
            prepareSession(false);
        }
    } else if (configCursor_ == 1) {
        config_.dailyLimit = !config_.dailyLimit;
        storage_.saveConfig(config_);
        if (isFinished()) {
            statusMessage_ = config_.dailyLimit
                ? "Modo diario activado: 1 partida por día (" + today_ + ")."
                : "Modo libre activado: pulsa [Enter] para jugar otra palabra.";
            statusColor_ = cbitui::Color::BrightCyan();
        }
    } else if (configCursor_ == 2) {
        history_ = storage_.loadHistory(config_.language);
        stats_ = storage_.loadStats(config_.language);
        mode_ = WordleScreenMode::History;
    } else if (configCursor_ == 3) {
        mode_ = WordleScreenMode::Play;
    }
}

void WordleGame::handleHistoryKey(const cbitui::KeyEvent& ke) {
    if (ke.key == cbitui::Key::Escape || ke.key == cbitui::Key::Enter || ke.key == cbitui::Key::Tab) {
        mode_ = WordleScreenMode::Play;
    }
}

} // namespace cbita::games
