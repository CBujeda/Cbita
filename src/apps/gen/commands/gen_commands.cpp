// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "commands/gen_commands.hpp"

#include "commands/file_commands.hpp"
#include "commands/project_commands.hpp"
#include "commands/util_commands.hpp"

namespace gen::commands {

void registerAll(CommandRegistry& registry) {
    registerFileCommands(registry);
    registerProjectCommands(registry);
    registerUtilCommands(registry);
}

} // namespace gen::commands
