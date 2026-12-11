// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "core/string_utils.hpp"

#include <cctype>

namespace fs = std::filesystem;

namespace gen::str {

std::string trim(std::string_view text) {
    std::size_t start = 0;
    while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start]))) {
        ++start;
    }
    std::size_t end = text.size();
    while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return std::string(text.substr(start, end - start));
}

std::string toLower(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (unsigned char c : text) {
        out.push_back(static_cast<char>(std::tolower(c)));
    }
    return out;
}

std::string toUpper(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (unsigned char c : text) {
        out.push_back(static_cast<char>(std::toupper(c)));
    }
    return out;
}

std::string sanitizeIdentifier(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (unsigned char c : text) {
        if (std::isalnum(c) || c == '_') {
            out.push_back(static_cast<char>(c));
        } else if (c == '-' || c == ' ' || c == '.') {
            if (!out.empty() && out.back() != '_') {
                out.push_back('_');
            }
        }
    }
    while (!out.empty() && out.back() == '_') {
        out.pop_back();
    }
    if (out.empty()) {
        return "App";
    }
    if (std::isdigit(static_cast<unsigned char>(out.front()))) {
        out.insert(out.begin(), '_');
    }
    return out;
}

bool looksLikeClassName(std::string_view stem) {
    if (stem.empty()) {
        return false;
    }
    if (!std::isupper(static_cast<unsigned char>(stem.front()))) {
        return false;
    }
    for (unsigned char c : stem) {
        if (!std::isalnum(c) && c != '_') {
            return false;
        }
    }
    return true;
}

std::string makeIncludeGuard(const fs::path& filePath) {
    fs::path normalized = filePath.lexically_normal();
    std::string guard;

    bool firstPart = true;
    for (const auto& part : normalized) {
        std::string s = part.string();
        if (s.empty() || s == "." || s == ".." || s == "/") {
            continue;
        }
        if (firstPart && (s == "include" || s == "inc" || s == "src")) {
            firstPart = false;
            continue;
        }
        firstPart = false;

        if (!guard.empty() && guard.back() != '_') {
            guard.push_back('_');
        }
        for (unsigned char c : s) {
            if (std::isalnum(c)) {
                guard.push_back(static_cast<char>(std::toupper(c)));
            } else if (!guard.empty() && guard.back() != '_') {
                guard.push_back('_');
            }
        }
    }

    while (!guard.empty() && guard.back() == '_') {
        guard.pop_back();
    }
    if (guard.empty()) {
        return "HEADER_HPP";
    }
    if (std::isdigit(static_cast<unsigned char>(guard.front()))) {
        guard.insert(guard.begin(), '_');
    }
    return guard;
}

} // namespace gen::str
