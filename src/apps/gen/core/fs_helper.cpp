// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "core/fs_helper.hpp"

#include <iostream>
#include <system_error>

#include "core/color.hpp"
#include "utils/fileUtils.hpp"

namespace fs = std::filesystem;

namespace gen::fs_helper {

bool ensureDirectory(const fs::path& dir, bool silent) {
    if (dir.empty() || dir == ".") {
        return true;
    }

    std::error_code ec;
    if (fs::exists(dir, ec)) {
        if (fs::is_directory(dir, ec)) {
            return true;
        }
        std::cerr << color::RED << "Error: " << color::RESET
                  << "'" << dir.string() << "' existe pero no es un directorio.\n";
        return false;
    }

    if (!fs::create_directories(dir, ec) && ec) {
        std::cerr << color::RED << "Error: " << color::RESET
                  << "No se pudo crear el directorio '" << dir.string()
                  << "': " << ec.message() << '\n';
        return false;
    }

    if (!silent) {
        std::cout << color::BLUE << "  [DIR]   " << color::RESET
                  << dir.string() << "/\n";
    }
    return true;
}

bool writeFile(const fs::path& filePath,
               std::string_view content,
               const WriteOptions& opts) {
    std::error_code ec;
    if (fs::exists(filePath, ec) && !opts.force) {
        std::cerr << color::YELLOW << "  [OMIT]  " << color::RESET
                  << filePath.string()
                  << " ya existe (usa -f / --force para sobrescribir).\n";
        return false;
    }

    fs::path parent = filePath.parent_path();
    if (!parent.empty() && !ensureDirectory(parent, true)) {
        return false;
    }

    fs::path dirPath = parent.empty() ? fs::path(".") : parent;
    std::string fileName = filePath.filename().string();

    if (!Utils::savefile(dirPath, fileName, content)) {
        return false;
    }

    if (!opts.silent) {
        std::cout << color::GREEN << "  [CREAR] " << color::RESET
                  << filePath.string() << '\n';
    }
    return true;
}

fs::path ensureExtension(const fs::path& filePath, std::string_view expectedExt) {
    if (expectedExt.empty()) {
        return filePath;
    }
    if (!filePath.has_extension()) {
        fs::path result = filePath;
        result += expectedExt;
        return result;
    }
    return filePath;
}

std::string resolveProjectName(const fs::path& rootDir, std::string_view explicitName) {
    if (!explicitName.empty() && explicitName != ".") {
        fs::path p(explicitName);
        std::string name = p.filename().string();
        if (!name.empty() && name != "." && name != "..") {
            return name;
        }
    }

    std::error_code ec;
    fs::path absPath = fs::weakly_canonical(rootDir.empty() ? fs::current_path(ec) : rootDir, ec);
    std::string name = absPath.filename().string();
    return name.empty() ? "mi_proyecto" : name;
}

} // namespace gen::fs_helper
