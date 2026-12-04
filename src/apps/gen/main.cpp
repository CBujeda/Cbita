#include <filesystem>
#include <iostream>
#include <string_view>
#include <vector>

#include "commands/gen_commands.hpp"
#include "core/color.hpp"
#include "core/command.hpp"
#include "core/fs_helper.hpp"
#include "generators/files/file_generator.hpp"

int main(int argc, char* argv[]) {
    gen::CommandRegistry registry;
    gen::commands::registerAll(registry);

    if (argc < 2) {
        std::cerr << "Falta el comando. Usa '" << argv[0] << " help' para ver las opciones.\n";
        return 1;
    }

    std::string_view requested = argv[1];
    std::vector<std::string_view> remainingArgs;
    remainingArgs.reserve(static_cast<std::size_t>(argc - 2));
    for (int i = 2; i < argc; ++i) {
        remainingArgs.emplace_back(argv[i]);
    }

    if (registry.hasCommand(requested)) {
        return registry.dispatch(requested, remainingArgs);
    }

    // Atajo directo: `gen main.cpp`, `gen Persona.hpp`, `gen Main.java`, etc.
    if (gen::file_generator::canGenerateByFilename(requested)) {
        std::vector<std::string_view> allFiles;
        allFiles.push_back(requested);
        allFiles.insert(allFiles.end(), remainingArgs.begin(), remainingArgs.end());

        gen::ParsedArgs parsed = gen::parseArgs(allFiles);
        gen::WriteOptions opts{parsed.force, false};
        bool allOk = true;
        for (std::string_view target : parsed.positional) {
            allOk &= gen::file_generator::generateByFilename(std::filesystem::path(target), opts);
        }
        return allOk ? 0 : 1;
    }

    std::cerr << gen::color::RED << "Comando desconocido: " << gen::color::RESET
              << "'" << requested << "'. Usa '" << argv[0] << " help' para ver las opciones.\n";
    return 1;
}
