// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "games/wordle/wordle_text.hpp"

#include <cbitui/utils/string_utils.hpp>

#include <ctime>
#include <iomanip>
#include <sstream>

namespace cbita::games::wordle_text {

namespace {

std::string normalizeSingleCodepoint(uint32_t cp) {
    if (cp >= 'a' && cp <= 'z') {
        return std::string(1, static_cast<char>(cp - 'a' + 'A'));
    }
    if (cp >= 'A' && cp <= 'Z') {
        return std::string(1, static_cast<char>(cp));
    }

    switch (cp) {
        case 0x00E1: case 0x00C1: case 0x00E0: case 0x00C0: case 0x00E4: case 0x00C4:
            return "A";
        case 0x00E9: case 0x00C9: case 0x00E8: case 0x00C8: case 0x00EB: case 0x00CB:
            return "E";
        case 0x00ED: case 0x00CD: case 0x00EC: case 0x00CC: case 0x00EF: case 0x00CF:
            return "I";
        case 0x00F3: case 0x00D3: case 0x00F2: case 0x00D2: case 0x00F6: case 0x00D6:
            return "O";
        case 0x00FA: case 0x00DA: case 0x00F9: case 0x00D9: case 0x00FC: case 0x00DC:
            return "U";
        case 0x00F1: case 0x00D1:
            return "Ñ";
        default:
            return {};
    }
}

std::string upperSingleCodepoint(uint32_t cp, const std::string& originalBytes) {
    if (cp >= 'a' && cp <= 'z') {
        return std::string(1, static_cast<char>(cp - 'a' + 'A'));
    }
    switch (cp) {
        case 0x00E1: return "Á";
        case 0x00E9: return "É";
        case 0x00ED: return "Í";
        case 0x00F3: return "Ó";
        case 0x00FA: return "Ú";
        case 0x00FC: return "Ü";
        case 0x00F1: return "Ñ";
        default:     return originalBytes;
    }
}

} // namespace

std::vector<std::string> splitNormalizedLetters(std::string_view input) {
    std::vector<std::string> letters;
    for (const auto& glyph : cbitui::string_utils::decodeUtf8(input)) {
        std::string norm = normalizeSingleCodepoint(glyph.codepoint);
        if (!norm.empty()) {
            letters.push_back(std::move(norm));
        }
    }
    return letters;
}

std::string normalizeWord(std::string_view input) {
    return joinLetters(splitNormalizedLetters(input));
}

std::string toUpperUtf8(std::string_view input) {
    std::string out;
    for (const auto& glyph : cbitui::string_utils::decodeUtf8(input)) {
        out += upperSingleCodepoint(glyph.codepoint, glyph.bytes);
    }
    return out;
}

std::string currentDateIso() {
    const std::time_t now = std::time(nullptr);
    std::tm localTm{};
#if defined(_WIN32)
    localtime_s(&localTm, &now);
#else
    localtime_r(&now, &localTm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&localTm, "%Y-%m-%d");
    return oss.str();
}

std::string trim(std::string_view sv) {
    std::size_t start = 0;
    while (start < sv.size() &&
           (sv[start] == ' ' || sv[start] == '\t' || sv[start] == '\r' || sv[start] == '\n')) {
        ++start;
    }
    std::size_t end = sv.size();
    while (end > start &&
           (sv[end - 1] == ' ' || sv[end - 1] == '\t' || sv[end - 1] == '\r' || sv[end - 1] == '\n')) {
        --end;
    }
    return std::string(sv.substr(start, end - start));
}

std::vector<std::string> splitChar(std::string_view text, char delimiter) {
    std::vector<std::string> out;
    if (text.empty()) {
        return out;
    }
    std::size_t start = 0;
    while (start <= text.size()) {
        const auto pos = text.find(delimiter, start);
        const std::string item = trim(pos == std::string_view::npos
                                          ? text.substr(start)
                                          : text.substr(start, pos - start));
        if (!item.empty()) {
            out.push_back(item);
        }
        if (pos == std::string_view::npos) {
            break;
        }
        start = pos + 1;
    }
    return out;
}

std::string joinChar(const std::vector<std::string>& items, char delimiter) {
    std::string out;
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i > 0) {
            out.push_back(delimiter);
        }
        out += items[i];
    }
    return out;
}

std::string joinLetters(const std::vector<std::string>& letters) {
    std::string out;
    for (const auto& l : letters) {
        out += l;
    }
    return out;
}

} // namespace cbita::games::wordle_text
