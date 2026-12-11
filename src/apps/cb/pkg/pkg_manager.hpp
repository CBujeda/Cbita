// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "string"

enum Type {
    Pkg_cb = 0,
    Pkg_cb_genTpl = 1,
    Pkg_cb_game = 2,
    
    Pkg_ext = 100
};


struct pkg {
    unsigned int id;
    std::string name;
    Type a;
};


class PkgManager{
    
  
    
    PkgManager();
    
    void pkgList();
    
    
};