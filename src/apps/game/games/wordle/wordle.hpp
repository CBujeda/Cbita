#ifndef CBITA_GAME_WORDLE_HPP
#define CBITA_GAME_WORDLE_HPP

#include <cbitui/cbitui.hpp>

#include <array>
#include <filesystem>
#include <map>
#include <random>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace cbita::games {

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
 * @brief Configuración persistente de Wordle (bin/assets/wordle/config.cfg).
 */
struct WordleConfig {
    std::string language = "es";
    bool dailyLimit = true;
};

/**
 * @brief Estado diario y estadísticas persistentes (bin/assets/wordle/daily_state.cfg).
 */
struct WordleDailyState {
    std::string date;          // YYYY-MM-DD
    std::string language = "es";
    std::string targetNorm;    // Palabra normalizada en mayúsculas (A-Z / Ñ)
    std::string targetDisplay; // Palabra original con acentos
    std::string status = "in_progress"; // in_progress | won | lost
    std::vector<std::string> guesses;   // Intentos normalizados

    int played = 0;
    int won = 0;
    int streak = 0;
    int maxStreak = 0;
};

/**
 * @brief Entrada del diccionario de palabras.
 */
struct WordEntry {
    std::string normalized;
    std::string original;
};

/**
 * @brief Utilidades de normalización UTF-8 para español (acentos -> base, conserva Ñ).
 */
namespace wordle_text {

std::vector<std::string> splitNormalizedLetters(std::string_view input);
std::string normalizeWord(std::string_view input);
std::string toUpperUtf8(std::string_view input);
std::string currentDateIso();

} // namespace wordle_text

/**
 * @brief Gestiona carpetas de assets, diccionarios, configuración, palabras usadas y estado diario.
 */
class WordleStorage {
public:
    explicit WordleStorage(std::filesystem::path baseDir = {});

    /**
     * @brief Crea automáticamente las carpetas de assets/lang, copia diccionarios si faltan
     *        e inicializa config.cfg.
     */
    bool ensureInitialized();

    const std::filesystem::path& baseDir() const { return baseDir_; }
    std::filesystem::path langDir() const { return baseDir_ / "lang"; }
    std::filesystem::path configPath() const { return baseDir_ / "config.cfg"; }
    std::filesystem::path dailyStatePath() const { return baseDir_ / "daily_state.cfg"; }
    std::filesystem::path usedWordsPath(const std::string& lang) const;

    std::vector<std::string> availableLanguages() const;
    static std::string languageDisplayName(const std::string& code);

    WordleConfig loadConfig() const;
    bool saveConfig(const WordleConfig& config) const;

    std::vector<WordEntry> loadDictionary(const std::string& lang) const;
    std::unordered_set<std::string> loadUsedWords(const std::string& lang) const;
    bool appendUsedWord(const std::string& lang,
                        const std::string& date,
                        const WordEntry& entry) const;
    bool clearUsedWords(const std::string& lang) const;

    WordleDailyState loadDailyState() const;
    bool saveDailyState(const WordleDailyState& state) const;

private:
    static std::filesystem::path defaultBaseDir();
    void syncBundledLanguages() const;
    void writeFallbackSpanishDictionary(const std::filesystem::path& targetFile) const;

    std::filesystem::path baseDir_;
};

/**
 * @brief Evaluador clásico de Wordle con soporte correcto para letras repetidas.
 */
std::array<LetterStatus, 5> evaluateWordleGuess(const std::vector<std::string>& target,
                                                const std::vector<std::string>& guess);

/**
 * @brief Motor interactivo de Wordle en ASCII + colores con CbitUI.
 */
class WordleGame {
public:
    static constexpr int kWordLength = 5;
    static constexpr int kMaxAttempts = 6;
    static constexpr int kMinTermWidth = 62;
    static constexpr int kMinTermHeight = 23;

    explicit WordleGame(WordleStorage storage = WordleStorage{}, std::string todayDate = {});

    bool initialize();
    void handleKey(const cbitui::KeyEvent& keyEvent);
    void draw(cbitui::Screen& screen) const;

    bool shouldQuit() const { return quit_; }
    bool isDailyLocked() const;
    bool isFinished() const;
    const WordleConfig& config() const { return config_; }
    const WordleDailyState& dailyState() const { return dailyState_; }
    const std::string& statusMessage() const { return statusMessage_; }

private:
    enum class ScreenMode {
        Play,
        Config
    };

    void loadLanguageData(const std::string& lang);
    void prepareSession(bool forceNewWord);
    WordEntry pickUnusedWord();
    void submitCurrentGuess();
    void rebuildKeyboardStatus();
    void handleConfigKey(const cbitui::KeyEvent& ke);

    void drawPlayScreen(cbitui::Screen& screen, int originX, int originY) const;
    void drawConfigScreen(cbitui::Screen& screen, int originX, int originY) const;
    void drawBoard(cbitui::Screen& screen, int startX, int startY) const;
    void drawKeyboard(cbitui::Screen& screen, int startX, int startY) const;

    WordleStorage storage_;
    std::string today_;
    WordleConfig config_{};
    WordleDailyState dailyState_{};

    std::vector<std::string> availableLangs_;
    std::vector<WordEntry> dictionary_;
    std::unordered_set<std::string> validWords_;

    std::vector<std::string> targetLetters_;
    std::vector<std::vector<std::string>> guessesLetters_;
    std::vector<std::array<LetterStatus, kWordLength>> guessResults_;
    std::vector<std::string> currentInput_;
    std::map<std::string, LetterStatus> keyboardStatus_;

    ScreenMode mode_ = ScreenMode::Play;
    int configCursor_ = 0;

    std::string statusMessage_;
    cbitui::Color statusColor_ = cbitui::Color::BrightCyan();
    bool quit_ = false;
    std::mt19937 rng_;
};

/**
 * @brief Punto de entrada CLI del subcomando `game wordle [config|stats|help]`.
 */
int runWordle(const std::vector<std::string_view>& args);

} // namespace cbita::games

#endif
