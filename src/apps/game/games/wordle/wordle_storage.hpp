// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GAME_WORDLE_STORAGE_HPP
#define CBITA_GAME_WORDLE_STORAGE_HPP

#include "games/wordle/wordle_types.hpp"

#include <filesystem>
#include <string>
#include <unordered_set>
#include <vector>

namespace cbita::games {

/**
 * @brief Gestiona la persistencia en bin/assets/wordle/ de forma segura y modular:
 *        - config.cfg                (idioma activo y límite diario)
 *        - lang/<idioma>.txt         (diccionarios)
 *        - used_words_<idioma>.txt   (append-only: palabras ya usadas)
 *        - history_<idioma>.tsv      (append-only: historial completo de partidas)
 *        - stats_<idioma>.cfg        (estadísticas acumuladas sincronizadas con el historial)
 *        - daily_state_<idioma>.cfg  (estado del tablero del día por idioma)
 */
class WordleStorage {
public:
    explicit WordleStorage(std::filesystem::path baseDir = {});

    /**
     * @brief Crea carpetas automáticamente, copia diccionarios si faltan, inicializa config.cfg
     *        y migra si existiera el antiguo daily_state.cfg.
     */
    bool ensureInitialized();

    const std::filesystem::path& baseDir() const { return baseDir_; }
    std::filesystem::path langDir() const { return baseDir_ / "lang"; }
    std::filesystem::path configPath() const { return baseDir_ / "config.cfg"; }
    std::filesystem::path usedWordsPath(const std::string& lang) const;
    std::filesystem::path historyPath(const std::string& lang) const;
    std::filesystem::path statsPath(const std::string& lang) const;
    std::filesystem::path dailyStatePath(const std::string& lang) const;

    std::vector<std::string> availableLanguages() const;
    static std::string languageDisplayName(const std::string& code);

    // Configuración
    WordleConfig loadConfig() const;
    bool saveConfig(const WordleConfig& config) const;

    // Diccionario y palabras usadas
    std::vector<WordEntry> loadDictionary(const std::string& lang) const;
    std::unordered_set<std::string> loadUsedWords(const std::string& lang) const;
    bool appendUsedWord(const std::string& lang,
                        const std::string& date,
                        const WordEntry& entry) const;
    bool clearUsedWords(const std::string& lang) const;

    // Historial append-only y estadísticas acumuladas
    std::vector<WordleMatchRecord> loadHistory(const std::string& lang) const;
    bool appendHistory(const WordleMatchRecord& record) const;

    WordleStats loadStats(const std::string& lang) const;
    bool saveStats(const std::string& lang, const WordleStats& stats) const;

    /**
     * @brief Registra una partida finalizada en history_<lang>.tsv (sin sobrescribir nada)
     *        y actualiza stats_<lang>.cfg de forma consistente.
     */
    WordleStats recordFinishedMatch(const WordleMatchRecord& record) const;

    /**
     * @brief Calcula estadísticas exactas a partir del historial de partidas.
     */
    static WordleStats computeStatsFromHistory(const std::vector<WordleMatchRecord>& history);

    // Estado del tablero del día (por idioma)
    WordleDailyState loadDailyState(const std::string& lang) const;
    bool saveDailyState(const std::string& lang, const WordleDailyState& state) const;

private:
    static std::filesystem::path defaultBaseDir();
    static bool writeFileAtomic(const std::filesystem::path& path, const std::string& content);

    void syncBundledLanguages() const;
    void writeFallbackSpanishDictionary(const std::filesystem::path& targetFile) const;
    void migrateLegacyDailyState() const;

    std::filesystem::path baseDir_;
};

} // namespace cbita::games

#endif
