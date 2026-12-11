// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GEN_COMMANDS_UTIL_COMMANDS_HPP
#define CBITA_GEN_COMMANDS_UTIL_COMMANDS_HPP

#include "core/command.hpp"

namespace gen::commands {

void registerUtilCommands(CommandRegistry& registry);
void printHelp(const CommandRegistry& registry);

} // namespace gen::commands

#endif // CBITA_GEN_COMMANDS_UTIL_COMMANDS_HPP
