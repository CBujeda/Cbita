// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "utils/cliCompletion.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <unordered_set>

namespace Utils {

namespace {

std::string toLowerCopy(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (unsigned char c : text) {
        out.push_back(static_cast<char>(std::tolower(c)));
    }
    return out;
}

#if CBITA_HAS_CLI11
bool startsWith(std::string_view text, std::string_view prefix) {
    return text.size() >= prefix.size() && text.substr(0, prefix.size()) == prefix;
}
#endif

std::string escapeZshDesc(std::string_view desc) {
    std::string out;
    out.reserve(desc.size());
    for (char c : desc) {
        if (c == ':' || c == '\\') {
            out.push_back('\\');
        }
        if (c == '\n' || c == '\r') {
            out.push_back(' ');
        } else {
            out.push_back(c);
        }
    }
    return out;
}

#if CBITA_HAS_CLI11
bool matchesSubcommand(const CLI::App* sub, std::string_view token) {
    if (sub == nullptr) {
        return false;
    }
    if (sub->get_name() == token) {
        return true;
    }
#if defined(CLI11_VERSION_MAJOR) && CLI11_VERSION_MAJOR >= 2
    for (const auto& alias : sub->get_aliases()) {
        if (alias == token) {
            return true;
        }
    }
#endif
    return false;
}
#endif

} // namespace

CliCompletion::CliCompletion(std::string programName, std::string description)
    : programName_(std::move(programName)), description_(std::move(description)) {
#if CBITA_HAS_CLI11
    cliApp_ = std::make_unique<CLI::App>(description_, programName_);
#endif
}

CliCompletion::~CliCompletion() = default;
CliCompletion::CliCompletion(CliCompletion&&) noexcept = default;
CliCompletion& CliCompletion::operator=(CliCompletion&&) noexcept = default;

bool CliCompletion::isAvailable() {
#if defined(_WIN32)
    return false;
#else
    return hasCli11();
#endif
}

ShellType CliCompletion::detectCurrentShell() {
    const char* shellEnv = std::getenv("SHELL");
    if (shellEnv == nullptr || *shellEnv == '\0') {
        return ShellType::Unknown;
    }
    std::string base = std::filesystem::path(shellEnv).filename().string();
    return parseShell(base);
}

ShellType CliCompletion::parseShell(std::string_view name) {
    std::string lower = toLowerCopy(name);
    if (lower == "bash" || lower == "sh" || lower == "ksh" || lower == "mksh" || lower == "ash") {
        return ShellType::Bash;
    }
    if (lower == "zsh") {
        return ShellType::Zsh;
    }
    if (lower == "fish") {
        return ShellType::Fish;
    }
    return ShellType::Unknown;
}

std::string CliCompletion::shellName(ShellType shell) {
    switch (shell) {
        case ShellType::Bash: return "bash";
        case ShellType::Zsh:  return "zsh";
        case ShellType::Fish: return "fish";
        default:              return "unknown";
    }
}

#if CBITA_HAS_CLI11
CLI::App& CliCompletion::cliApp() {
    return *cliApp_;
}

const CLI::App& CliCompletion::cliApp() const {
    return *cliApp_;
}

CLI::App* CliCompletion::registerCommandTree(CLI::App& parent, const CommandDef& def) {
    if (def.name.empty()) {
        return nullptr;
    }

    CLI::App* sub = parent.add_subcommand(def.name, def.description);
#if defined(CLI11_VERSION_MAJOR) && CLI11_VERSION_MAJOR >= 2
    for (const auto& alias : def.aliases) {
        if (!alias.empty()) {
            sub->alias(alias);
        }
    }
#endif

    commandMeta_[sub] = CommandMeta{def.valueSuggestions, def.completeFiles};

    for (const auto& child : def.subcommands) {
        registerCommandTree(*sub, child);
    }
    return sub;
}

CliCompletion& CliCompletion::registerFromApp(const CLI::App& app) {
    for (const CLI::App* sub : app.get_subcommands({})) {
        if (sub == nullptr || sub->get_name().empty()) {
            continue;
        }
        CommandDef def;
        def.name = sub->get_name();
        def.description = sub->get_description();
#if defined(CLI11_VERSION_MAJOR) && CLI11_VERSION_MAJOR >= 2
        def.aliases = sub->get_aliases();
#endif
        for (const CLI::App* nested : sub->get_subcommands({})) {
            if (nested != nullptr && !nested->get_name().empty()) {
                CommandDef child;
                child.name = nested->get_name();
                child.description = nested->get_description();
#if defined(CLI11_VERSION_MAJOR) && CLI11_VERSION_MAJOR >= 2
                child.aliases = nested->get_aliases();
#endif
                def.subcommands.push_back(std::move(child));
            }
        }
        addCommand(std::move(def));
    }

    for (const CLI::Option* opt : app.get_options({})) {
        if (opt == nullptr || opt->get_positional()) {
            continue;
        }
        std::string shortFlag;
        std::string longFlag;
        if (!opt->get_snames().empty()) {
            shortFlag = "-" + opt->get_snames().front();
        }
        if (!opt->get_lnames().empty()) {
            longFlag = "--" + opt->get_lnames().front();
        }
        if (!shortFlag.empty() || !longFlag.empty()) {
            addFlag(shortFlag, longFlag, opt->get_description());
        }
    }

    return *this;
}
#endif

CliCompletion& CliCompletion::addCommand(CommandDef def) {
#if CBITA_HAS_CLI11
    if (cliApp_) {
        registerCommandTree(*cliApp_, def);
    }
#else
    (void)def;
#endif
    return *this;
}

CliCompletion& CliCompletion::addCommand(std::string name,
                                         std::string description,
                                         std::vector<std::string> valueSuggestions,
                                         bool completeFiles) {
    CommandDef def;
    def.name = std::move(name);
    def.description = std::move(description);
    def.valueSuggestions = std::move(valueSuggestions);
    def.completeFiles = completeFiles;
    return addCommand(std::move(def));
}

CliCompletion& CliCompletion::addAlias(std::string_view commandName, std::string alias) {
#if CBITA_HAS_CLI11 && defined(CLI11_VERSION_MAJOR) && CLI11_VERSION_MAJOR >= 2
    if (cliApp_ && !alias.empty()) {
        for (CLI::App* sub : cliApp_->get_subcommands({})) {
            if (sub != nullptr && sub->get_name() == commandName) {
                sub->alias(alias);
                break;
            }
        }
    }
#else
    (void)commandName;
    (void)alias;
#endif
    return *this;
}

CliCompletion& CliCompletion::addFlag(std::string shortFlag,
                                      std::string longFlag,
                                      std::string description) {
#if CBITA_HAS_CLI11
    if (cliApp_) {
        std::string spec;
        if (!shortFlag.empty()) {
            spec = shortFlag;
        }
        if (!longFlag.empty()) {
            if (!spec.empty()) {
                spec += ",";
            }
            spec += longFlag;
        }
        if (!spec.empty()) {
            try {
                cliApp_->add_flag(spec, description);
            } catch (...) {
                // Ignoramos flags duplicados (p. ej. -h/--help ya registrados por CLI11)
            }
        }
    }
#else
    (void)shortFlag;
    (void)longFlag;
    (void)description;
#endif
    return *this;
}

std::vector<CompletionCandidate> CliCompletion::complete(
    const std::vector<std::string>& words,
    std::size_t currentIndex,
    bool* outShouldCompleteFiles) const {
    if (outShouldCompleteFiles != nullptr) {
        *outShouldCompleteFiles = false;
    }

    std::vector<CompletionCandidate> results;
#if !CBITA_HAS_CLI11
    (void)words;
    (void)currentIndex;
    return results;
#else
    if (!cliApp_) {
        return results;
    }

    const std::string prefix = (currentIndex < words.size()) ? words[currentIndex] : "";

    const CLI::App* activeApp = cliApp_.get();
    std::size_t nonFlagArgPos = 0;

    // Descendemos por el árbol de subcomandos CLI11 usando las palabras previas a currentIndex
    for (std::size_t i = 1; i < currentIndex && i < words.size(); ++i) {
        const std::string& token = words[i];
        if (token.empty() || token[0] == '-') {
            continue;
        }
        bool descended = false;
        for (const CLI::App* sub : activeApp->get_subcommands({})) {
            if (matchesSubcommand(sub, token)) {
                activeApp = sub;
                nonFlagArgPos = 0;
                descended = true;
                break;
            }
        }
        if (!descended) {
            ++nonFlagArgPos;
        }
    }

    std::unordered_set<std::string> seen;
    auto pushUnique = [&](std::string value, std::string desc) {
        if (value.empty() || !startsWith(value, prefix)) {
            return;
        }
        if (seen.insert(value).second) {
            results.push_back(CompletionCandidate{std::move(value), std::move(desc)});
        }
    };

    const bool completingFlag = !prefix.empty() && prefix[0] == '-';

    if (completingFlag) {
        auto collectFlagsFrom = [&](const CLI::App* app) {
            for (const CLI::Option* opt : app->get_options({})) {
                if (opt == nullptr || opt->get_positional()) {
                    continue;
                }
                const std::string desc = opt->get_description();
                for (const auto& sname : opt->get_snames()) {
                    pushUnique("-" + sname, desc);
                }
                for (const auto& lname : opt->get_lnames()) {
                    pushUnique("--" + lname, desc);
                }
            }
        };
        collectFlagsFrom(activeApp);
        if (activeApp != cliApp_.get()) {
            collectFlagsFrom(cliApp_.get());
        }
    } else {
        // Subcomandos registrados en el nodo actual de CLI11
        if (nonFlagArgPos == 0) {
            for (const CLI::App* sub : activeApp->get_subcommands({})) {
                if (sub == nullptr) {
                    continue;
                }
                pushUnique(sub->get_name(), sub->get_description());
#if defined(CLI11_VERSION_MAJOR) && CLI11_VERSION_MAJOR >= 2
                for (const auto& alias : sub->get_aliases()) {
                    pushUnique(alias, sub->get_description());
                }
#endif
            }
        }

        // Sugerencias de valores o completado de ficheros para el comando actual
        auto metaIt = commandMeta_.find(activeApp);
        if (metaIt != commandMeta_.end()) {
            if (nonFlagArgPos == 0) {
                for (const auto& suggestion : metaIt->second.valueSuggestions) {
                    pushUnique(suggestion, "Opción de " + activeApp->get_name());
                }
            }
            if (metaIt->second.completeFiles && outShouldCompleteFiles != nullptr) {
                *outShouldCompleteFiles = true;
            }
        }
    }

    std::sort(results.begin(), results.end(),
              [](const CompletionCandidate& a, const CompletionCandidate& b) {
                  return a.value < b.value;
              });
    return results;
#endif
}

bool CliCompletion::handle(int argc, char* argv[]) const {
    if (argc < 2) {
        return false;
    }

    const std::string_view firstArg = argv[1];
    const bool isCompleteRaw = (firstArg == "--__complete");
    const bool isCompleteZsh = (firstArg == "--__complete-zsh");
    const bool isPrintScript = (firstArg == "--completion");

    if (!isCompleteRaw && !isCompleteZsh && !isPrintScript) {
        return false;
    }

    if (!isAvailable()) {
        if (isPrintScript) {
            std::cerr << "Autocompletado no disponible: compila el proyecto con CLI11.hpp "
                         "en include/CLI11.hpp (o /usr/include/CLI/CLI.hpp).\n";
        }
        return true;
    }

    if (isPrintScript) {
        ShellType shell = (argc >= 3) ? parseShell(argv[2]) : detectCurrentShell();
        if (shell == ShellType::Unknown) {
            shell = ShellType::Bash;
        }
        std::cout << generateScript(shell);
        return true;
    }

    // Formato: <bin> --__complete <cword> <word0> <word1> ...
    std::size_t cword = 1;
    std::vector<std::string> words;
    if (argc >= 3) {
        try {
            long parsed = std::stol(argv[2]);
            cword = (parsed > 0) ? static_cast<std::size_t>(parsed) : 1;
        } catch (...) {
            cword = 1;
        }
        for (int i = 3; i < argc; ++i) {
            words.emplace_back(argv[i]);
        }
    }
    if (words.empty()) {
        words.push_back(programName_);
    }

    bool completeFiles = false;
    const auto candidates = complete(words, cword, &completeFiles);

    if (isCompleteZsh) {
        for (const auto& c : candidates) {
            std::cout << c.value << ':' << escapeZshDesc(c.description) << '\n';
        }
    } else {
        for (const auto& c : candidates) {
            std::cout << c.value << '\n';
        }
    }

    if (completeFiles) {
        std::cout << "__CBITA_FILES__\n";
    }
    return true;
}

std::string CliCompletion::generateScript(ShellType shell) const {
    return generateMultiAppScript(shell, {}, {programName_});
}

std::string CliCompletion::generateMultiAppScript(ShellType shell,
                                                  const std::filesystem::path& binDir,
                                                  const std::vector<std::string>& apps) {
    if (!isAvailable() || apps.empty()) {
        return "";
    }

    std::ostringstream oss;

    if (shell == ShellType::Zsh) {
        oss << "# Autocompletado Zsh generado por Cbita (CLI11)\n"
            << "if ! command -v compdef >/dev/null 2>&1; then\n"
            << "    autoload -Uz compinit && compinit\n"
            << "fi\n"
            << "if command -v compdef >/dev/null 2>&1; then\n\n"
            << "_cbita_dynamic_complete() {\n"
            << "    local app=\"${words[1]}\"\n"
            << "    local cword=$((CURRENT - 1))\n"
            << "    local -a raw_lines descriptions\n"
            << "    local want_files=0\n"
            << "    local line\n"
            << "    raw_lines=(\"${(@f)$(\"$app\" --__complete-zsh \"$cword\" \"${words[@]}\" 2>/dev/null)}\")\n"
            << "    for line in \"${raw_lines[@]}\"; do\n"
            << "        if [[ \"$line\" == \"__CBITA_FILES__\" ]]; then\n"
            << "            want_files=1\n"
            << "        elif [[ -n \"$line\" ]]; then\n"
            << "            descriptions+=(\"$line\")\n"
            << "        fi\n"
            << "    done\n"
            << "    if (( ${#descriptions[@]} > 0 )); then\n"
            << "        _describe 'comandos' descriptions\n"
            << "    fi\n"
            << "    if (( want_files == 1 )); then\n"
            << "        _files\n"
            << "    fi\n"
            << "}\n\n";
        for (const auto& app : apps) {
            oss << "compdef _cbita_dynamic_complete " << app << "\n";
        }
        oss << "\nfi\n";
        return oss.str();
    }

    if (shell == ShellType::Fish) {
        oss << "# Autocompletado Fish generado por Cbita (CLI11)\n\n"
            << "function __cbita_complete\n"
            << "    set -l tokens (commandline -opc)\n"
            << "    set -l current (commandline -ct)\n"
            << "    set -l app $tokens[1]\n"
            << "    set -l cword (count $tokens)\n"
            << "    for line in ($app --__complete $cword $tokens $current 2>/dev/null)\n"
            << "        if test \"$line\" != \"__CBITA_FILES__\"\n"
            << "            echo $line\n"
            << "        end\n"
            << "    end\n"
            << "end\n\n";
        for (const auto& app : apps) {
            oss << "complete -c " << app << " -f -a '(__cbita_complete)'\n";
        }
        return oss.str();
    }

    // Bash / POSIX compatible
    (void)binDir;
    oss << "# Autocompletado Bash generado por Cbita (CLI11)\n\n";
    oss << "_cbita_dynamic_complete() {\n"
        << "    local app=\"${COMP_WORDS[0]}\"\n"
        << "    local cur=\"${COMP_WORDS[COMP_CWORD]}\"\n"
        << "    local raw line\n"
        << "    local want_files=0\n"
        << "    local candidates=()\n"
        << "    raw=$(\"$app\" --__complete \"$COMP_CWORD\" \"${COMP_WORDS[@]}\" 2>/dev/null)\n"
        << "    while IFS= read -r line; do\n"
        << "        if [ \"$line\" = \"__CBITA_FILES__\" ]; then\n"
        << "            want_files=1\n"
        << "        elif [ -n \"$line\" ]; then\n"
        << "            candidates+=(\"$line\")\n"
        << "        fi\n"
        << "    done <<< \"$raw\"\n"
        << "    COMPREPLY=()\n"
        << "    if [ ${#candidates[@]} -gt 0 ]; then\n"
        << "        COMPREPLY=( $(compgen -W \"${candidates[*]}\" -- \"$cur\") )\n"
        << "    fi\n"
        << "    if [ \"$want_files\" -eq 1 ]; then\n"
        << "        COMPREPLY+=( $(compgen -f -- \"$cur\") )\n"
        << "    fi\n"
        << "}\n\n";

    for (const auto& app : apps) {
        oss << "complete -o default -F _cbita_dynamic_complete " << app << "\n";
    }

    return oss.str();
}

} // namespace Utils
