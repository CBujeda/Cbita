// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GEN_CORE_COMMAND_HPP
#define CBITA_GEN_CORE_COMMAND_HPP

#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace gen {

struct ParsedArgs {
    std::vector<std::string_view> positional;
    bool force = false;
};

using CommandFunc = std::function<int(const ParsedArgs&)>;

struct CommandSpec {
    std::string name;
    std::vector<std::string> aliases;
    std::string usage;
    std::string description;
    std::string category;
    CommandFunc handler;
};

ParsedArgs parseArgs(const std::vector<std::string_view>& rawArgs);

class CommandRegistry {
public:
    void registerCommand(CommandSpec spec);
    bool hasCommand(std::string_view name) const;
    int dispatch(std::string_view name, const std::vector<std::string_view>& rawArgs) const;
    const std::vector<CommandSpec>& commands() const { return commands_; }

private:
    std::vector<CommandSpec> commands_;
    std::unordered_map<std::string, std::size_t> lookup_;
};

} // namespace gen

#endif // CBITA_GEN_CORE_COMMAND_HPP
