// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GEN_ENGINE_DIAGNOSTIC_HPP
#define CBITA_GEN_ENGINE_DIAGNOSTIC_HPP

#include <cstddef>
#include <sstream>
#include <string>

namespace gen::engine {

struct SourceSpan {
    std::size_t line = 1;
    std::size_t column = 1;
    std::size_t length = 1;
};

struct Diagnostic {
    std::string phase;   // "lexer", "parser", "runtime"
    std::string file;
    SourceSpan span;
    std::string message;

    std::string format() const {
        std::ostringstream oss;
        if (!file.empty()) {
            oss << file << ':';
        }
        oss << span.line << ':' << span.column << ": error [" << phase << "]: " << message;
        return oss.str();
    }
};

} // namespace gen::engine

#endif // CBITA_GEN_ENGINE_DIAGNOSTIC_HPP
