// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef V_CHECKER_HPP
#define V_CHECKER_HPP
#include <string>

namespace cb_version_checker {
    
    struct SemVer {
        int major = 0;
        int minor = 0;
        int patch = 0;
        int build = 0; // El ": 04" de tu formato
    
        bool operator<(const SemVer& o) const;
        bool operator==(const SemVer& o) const;
        bool operator!=(const SemVer& o) const;
        bool operator>(const SemVer& o) const;
        bool operator<=(const SemVer& o) const;
        bool operator>=(const SemVer& o) const;
        std::string to_string() const;
    };
    
    struct AppVersionInfo {
        SemVer ver;
        std::string raw_version; // Guarda el texto original leído del archivo
        std::string date;
        bool is_release = false;
        std::string stage;
        std::string repo;
    
        std::string display_version() const;
    };
        
    class Checker{
        const std::string appverPath = "https://raw.githubusercontent.com/CBujeda/Cbita/refs/heads/main/app.ver";
        AppVersionInfo newVersion;

        public:

        Checker();
        bool getOnlineVersion();
        
        
    };
    
};

#endif