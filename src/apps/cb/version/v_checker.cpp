// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "v_checker.hpp"
#include <cstdio>
#include <tuple>
#include <net/mininet_b.hpp>
#include <iostream>

namespace cb_version_checker {
    
    bool SemVer::operator<(const SemVer& o) const {
        return std::tie(major, minor, patch, build) < std::tie(o.major, o.minor, o.patch, o.build);
    }
    
    bool SemVer::operator==(const SemVer& o) const {
        return std::tie(major, minor, patch, build) == std::tie(o.major, o.minor, o.patch, o.build);
    }
    
    bool SemVer::operator!=(const SemVer& o) const { return !(*this == o); }
    bool SemVer::operator>(const SemVer& o) const  { return o < *this; }
    bool SemVer::operator<=(const SemVer& o) const { return !(o < *this); }
    bool SemVer::operator>=(const SemVer& o) const { return !(*this < o); }
    
    std::string SemVer::to_string() const {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%d.%d.%d : %02d", major, minor, patch, build);
        return std::string(buf);
    }
    
    std::string AppVersionInfo::display_version() const {
        return raw_version.empty() ? ver.to_string() : raw_version;
    }
    
    // Checker
    Checker::Checker(){
        getOnlineVersion();
    }
    
    bool Checker::getOnlineVersion(){
       if (std::optional<std::string> contenido = mininet_b::fetchText(this->appverPath)) {
            std::cout << "Contenido: " << *contenido << '\n';
        }else {
            std::cerr << "Error al obtener la versión en línea.\n";
        }
        return false;
    }

};