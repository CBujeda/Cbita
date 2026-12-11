// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_UTILS_CLI_COMPLETION_HPP
#define CBITA_UTILS_CLI_COMPLETION_HPP

#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#if defined(__has_include)
    #if __has_include("CLI11.hpp")
        #include "CLI11.hpp"
        #define CBITA_HAS_CLI11 1
    #elif __has_include(<CLI11.hpp>)
        #include <CLI11.hpp>
        #define CBITA_HAS_CLI11 1
    #elif __has_include("CLI/CLI.hpp")
        #include "CLI/CLI.hpp"
        #define CBITA_HAS_CLI11 1
    #elif __has_include(<CLI/CLI.hpp>)
        #include <CLI/CLI.hpp>
        #define CBITA_HAS_CLI11 1
    #else
        #define CBITA_HAS_CLI11 0
    #endif
#else
    #define CBITA_HAS_CLI11 0
#endif

namespace Utils {

enum class ShellType {
    Bash,
    Zsh,
    Fish,
    Unknown
};

struct CompletionCandidate {
    std::string value;
    std::string description;
};

struct CommandDef {
    std::string name;
    std::string description;
    std::vector<std::string> aliases;
    std::vector<std::string> valueSuggestions;
    std::vector<CommandDef> subcommands;
    bool completeFiles = false;
};

/**
 * @brief Utilidad de autocompletado de terminal basada en CLI11.hpp.
 *
 * Permite a cualquier programa de Cbita registrar sus comandos, subcomandos,
 * alias y flags para ofrecer predicción interactiva al pulsar TAB en la terminal.
 * Solo está activa cuando CLI11.hpp está disponible en tiempo de compilación y
 * el sistema soporta shells compatibles (Bash / Zsh / Fish).
 */
class CliCompletion {
public:
    explicit CliCompletion(std::string programName, std::string description = "");
    ~CliCompletion();

    CliCompletion(const CliCompletion&) = delete;
    CliCompletion& operator=(const CliCompletion&) = delete;
    CliCompletion(CliCompletion&&) noexcept;
    CliCompletion& operator=(CliCompletion&&) noexcept;

    static constexpr bool hasCli11() {
        return CBITA_HAS_CLI11 != 0;
    }

    static bool isAvailable();
    static ShellType detectCurrentShell();
    static ShellType parseShell(std::string_view name);
    static std::string shellName(ShellType shell);

    CliCompletion& addCommand(CommandDef def);
    CliCompletion& addCommand(std::string name,
                              std::string description = "",
                              std::vector<std::string> valueSuggestions = {},
                              bool completeFiles = false);
    CliCompletion& addAlias(std::string_view commandName, std::string alias);
    CliCompletion& addFlag(std::string shortFlag,
                           std::string longFlag,
                           std::string description = "");

#if CBITA_HAS_CLI11
    CLI::App& cliApp();
    const CLI::App& cliApp() const;
    CliCompletion& registerFromApp(const CLI::App& app);
#endif

    /**
     * @brief Calcula las sugerencias de autocompletado para los argumentos actuales.
     */
    std::vector<CompletionCandidate> complete(const std::vector<std::string>& words,
                                              std::size_t currentIndex,
                                              bool* outShouldCompleteFiles = nullptr) const;

    /**
     * @brief Intercepta invocaciones internas de autocompletado (--__complete, --completion).
     *
     * @return true si el comando fue gestionado por el sistema de autocompletado y el programa
     *         debe terminar inmediatamente con código 0.
     */
    bool handle(int argc, char* argv[]) const;

    /**
     * @brief Genera el script de autocompletado para este ejecutable y la shell indicada.
     */
    std::string generateScript(ShellType shell) const;

    /**
     * @brief Genera un archivo unificado de autocompletado para todos los binarios de Cbita.
     */
    static std::string generateMultiAppScript(ShellType shell,
                                              const std::filesystem::path& binDir,
                                              const std::vector<std::string>& apps);

private:
    struct CommandMeta {
        std::vector<std::string> valueSuggestions;
        bool completeFiles = false;
    };

    std::string programName_;
    std::string description_;

#if CBITA_HAS_CLI11
    std::unique_ptr<CLI::App> cliApp_;
    std::unordered_map<const CLI::App*, CommandMeta> commandMeta_;

    CLI::App* registerCommandTree(CLI::App& parent, const CommandDef& def);
#endif
};

} // namespace Utils

#endif // CBITA_UTILS_CLI_COMPLETION_HPP
