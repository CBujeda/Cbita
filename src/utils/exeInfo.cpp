// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "utils/exeInfo.hpp"

#include <string>

// Dependencias según el Sistema Operativo
#ifdef _WIN32
    #include <windows.h>
#elif __linux__
    #include <unistd.h>
    #include <limits.h>
#elif __APPLE__
    #include <mach-o/dyld.h>
    #include <limits.h>
#endif

namespace Utils {

    std::filesystem::path obtenerCarpetaMadre() {
    #ifdef _WIN32
        char buffer[MAX_PATH];
        GetModuleFileNameA(NULL, buffer, MAX_PATH);
        return std::filesystem::path(buffer).parent_path();
        
    #elif __linux__
        char buffer[PATH_MAX];
        // Linux: Leemos el enlace simbólico hacia nuestro propio proceso
        ssize_t count = readlink("/proc/self/exe", buffer, PATH_MAX);
        if (count != -1) {
            return std::filesystem::path(std::string(buffer, count)).parent_path();
        }
        return std::filesystem::current_path(); // Respaldo
        
    #elif __APPLE__
        char buffer[PATH_MAX];
        uint32_t size = sizeof(buffer);
        // Mac: Función nativa de Apple para buscar el ejecutable
        if (_NSGetExecutablePath(buffer, &size) == 0) {
            return std::filesystem::path(buffer).parent_path();
        }
        return std::filesystem::current_path(); // Respaldo
        
    #else
        // Respaldo para sistemas operativos desconocidos
        return std::filesystem::current_path();
    #endif
    }

}