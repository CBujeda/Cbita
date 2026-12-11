// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "core/command.hpp"

#include <utility>

namespace gen {

ParsedArgs parseArgs(const std::vector<std::string_view>& rawArgs) {
    ParsedArgs parsed;
    for (std::string_view arg : rawArgs) {
        if (arg == "-f" || arg == "--force") {
            parsed.force = true;
        } else {
            parsed.positional.push_back(arg);
        }
    }
    return parsed;
}

void CommandRegistry::registerCommand(CommandSpec spec) {
    std::size_t idx = commands_.size();
    lookup_[spec.name] = idx;
    for (const auto& alias : spec.aliases) {
        lookup_[alias] = idx;
    }
    commands_.push_back(std::move(spec));
}

bool CommandRegistry::hasCommand(std::string_view name) const {
    return lookup_.find(std::string(name)) != lookup_.end();
}

int CommandRegistry::dispatch(std::string_view name,
                              const std::vector<std::string_view>& rawArgs) const {
    auto it = lookup_.find(std::string(name));
    if (it == lookup_.end()) {
        return -1;
    }
    ParsedArgs parsed = parseArgs(rawArgs);
    return commands_[it->second].handler(parsed);
}

} // namespace gen
