// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GAME_WORDLE_TYPES_HPP
#define CBITA_GAME_WORDLE_TYPES_HPP

#include <array>
#include <string>
#include <vector>

namespace cbita::games {

inline constexpr int kWordleWordLength = 5;
inline constexpr int kWordleMaxAttempts = 6;

/**
 * @brief Estado de evaluación de una letra en Wordle.
 */
enum class LetterStatus {
    Unknown = 0,
    Absent = 1,   // Gris: no está en la palabra
    Present = 2,  // Amarillo: está en otra posición
    Correct = 3   // Verde: posición correcta
};

/**
 * @brief Entrada del diccionario de palabras.
 */
struct WordEntry {
    std::string normalized; // Mayúsculas sin tilde (conserva Ñ)
    std::string original;   // Forma original del diccionario (con tildes)
};

/**
 * @brief Configuración persistente de Wordle (bin/assets/wordle/config.cfg).
 */
struct WordleConfig {
    std::string language = "es";
    bool dailyLimit = true;
};

/**
 * @brief Registro inmutable de una partida finalizada (append-only en history_<lang>.tsv).
 */
struct WordleMatchRecord {
    std::string date;          // YYYY-MM-DD
    std::string language = "es";
    std::string targetNorm;
    std::string targetDisplay;
    bool won = false;
    int attempts = 0;          // 1..6
    std::vector<std::string> guesses;
};

/**
 * @brief Estadísticas acumuladas por idioma (stats_<lang>.cfg).
 */
struct WordleStats {
    int played = 0;
    int won = 0;
    int lost = 0;
    int streak = 0;
    int maxStreak = 0;
    std::string lastDate;
    std::array<int, kWordleMaxAttempts> distribution{}; // Índice 0 = acertar en 1 intento ... 5 = en 6
};

/**
 * @brief Estado de la partida activa/del día para un idioma (daily_state_<lang>.cfg).
 */
struct WordleDailyState {
    std::string date;                   // YYYY-MM-DD
    std::string language = "es";
    std::string targetNorm;
    std::string targetDisplay;
    std::string status = "in_progress"; // in_progress | won | lost
    std::vector<std::string> guesses;
};

} // namespace cbita::games

#endif
