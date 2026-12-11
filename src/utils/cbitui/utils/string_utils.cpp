// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/utils/string_utils.hpp"

#include <algorithm>

namespace cbitui::string_utils {

namespace {

bool isCombiningMark(uint32_t cp) {
    return (cp >= 0x0300 && cp <= 0x036F) ||
           (cp >= 0x1AB0 && cp <= 0x1AFF) ||
           (cp >= 0x1DC0 && cp <= 0x1DFF) ||
           (cp >= 0x20D0 && cp <= 0x20FF) ||
           (cp >= 0xFE20 && cp <= 0xFE2F) ||
           (cp == 0x200B || cp == 0x200C || cp == 0x200D || cp == 0xFEFF);
}

bool isWideCodepoint(uint32_t cp) {
    // Rangos East Asian Wide / Fullwidth (CJK, Hiragana, Katakana, Hangul, Fullwidth, Emojis)
    return (cp >= 0x1100 && cp <= 0x115F) ||
           (cp == 0x2329 || cp == 0x232A) ||
           (cp >= 0x2E80 && cp <= 0x303E) ||
           (cp >= 0x3040 && cp <= 0x33FF) || // Hiragana, Katakana, CJK Symbols
           (cp >= 0x3400 && cp <= 0x4DBF) || // CJK Unified Ideographs Extension A
           (cp >= 0x4E00 && cp <= 0xA4CF) || // CJK Unified Ideographs + Yi
           (cp >= 0xA960 && cp <= 0xA97F) || // Hangul Jamo Extended-A
           (cp >= 0xAC00 && cp <= 0xD7A3) || // Hangul Syllables
           (cp >= 0xF900 && cp <= 0xFAFF) || // CJK Compatibility Ideographs
           (cp >= 0xFE10 && cp <= 0xFE19) ||
           (cp >= 0xFE30 && cp <= 0xFE6F) || // CJK Compatibility Forms
           (cp >= 0xFF00 && cp <= 0xFF60) || // Fullwidth Forms
           (cp >= 0xFFE0 && cp <= 0xFFE6) ||
           (cp >= 0x1F300 && cp <= 0x1FAFF) || // Pictographs & Emojis
           (cp >= 0x20000 && cp <= 0x3FFFD);   // CJK Extensions B..G
}

} // namespace

int codepointWidth(uint32_t cp) {
    if (cp == 0 || cp < 0x20 || (cp >= 0x7F && cp < 0xA0)) {
        return 0;
    }
    if (isCombiningMark(cp)) {
        return 0;
    }
    if (isWideCodepoint(cp)) {
        return 2;
    }
    return 1;
}

std::vector<Utf8Glyph> decodeUtf8(std::string_view text) {
    std::vector<Utf8Glyph> glyphs;
    glyphs.reserve(text.size());

    std::size_t i = 0;
    const std::size_t n = text.size();

    while (i < n) {
        const unsigned char c0 = static_cast<unsigned char>(text[i]);
        uint32_t cp = 0;
        std::size_t len = 1;

        if ((c0 & 0x80) == 0x00) {
            cp = c0;
            len = 1;
        } else if ((c0 & 0xE0) == 0xC0 && i + 1 < n) {
            const unsigned char c1 = static_cast<unsigned char>(text[i + 1]);
            if ((c1 & 0xC0) == 0x80) {
                cp = ((c0 & 0x1F) << 6) | (c1 & 0x3F);
                len = 2;
            } else {
                cp = 0xFFFD;
            }
        } else if ((c0 & 0xF0) == 0xE0 && i + 2 < n) {
            const unsigned char c1 = static_cast<unsigned char>(text[i + 1]);
            const unsigned char c2 = static_cast<unsigned char>(text[i + 2]);
            if ((c1 & 0xC0) == 0x80 && (c2 & 0xC0) == 0x80) {
                cp = ((c0 & 0x0F) << 12) | ((c1 & 0x3F) << 6) | (c2 & 0x3F);
                len = 3;
            } else {
                cp = 0xFFFD;
            }
        } else if ((c0 & 0xF8) == 0xF0 && i + 3 < n) {
            const unsigned char c1 = static_cast<unsigned char>(text[i + 1]);
            const unsigned char c2 = static_cast<unsigned char>(text[i + 2]);
            const unsigned char c3 = static_cast<unsigned char>(text[i + 3]);
            if ((c1 & 0xC0) == 0x80 && (c2 & 0xC0) == 0x80 && (c3 & 0xC0) == 0x80) {
                cp = ((c0 & 0x07) << 18) | ((c1 & 0x3F) << 12) | ((c2 & 0x3F) << 6) | (c3 & 0x3F);
                len = 4;
            } else {
                cp = 0xFFFD;
            }
        } else {
            cp = 0xFFFD;
            len = 1;
        }

        Utf8Glyph glyph;
        glyph.bytes = (cp == 0xFFFD && (c0 & 0x80) != 0) ? "\xEF\xBF\xBD" : std::string(text.substr(i, len));
        glyph.codepoint = cp;
        glyph.width = codepointWidth(cp);
        glyphs.push_back(std::move(glyph));
        i += len;
    }

    return glyphs;
}

int displayWidth(std::string_view text) {
    int total = 0;
    for (const auto& glyph : decodeUtf8(text)) {
        total += glyph.width;
    }
    return total;
}

std::string truncateToWidth(std::string_view text, int maxWidth, std::string_view ellipsis) {
    if (maxWidth <= 0) {
        return {};
    }

    const int fullWidth = displayWidth(text);
    if (fullWidth <= maxWidth) {
        return std::string(text);
    }

    const int ellipsisWidth = displayWidth(ellipsis);
    const bool useEllipsis = !ellipsis.empty() && ellipsisWidth <= maxWidth;
    const int budget = useEllipsis ? (maxWidth - ellipsisWidth) : maxWidth;

    std::string result;
    int currentWidth = 0;
    for (const auto& glyph : decodeUtf8(text)) {
        if (currentWidth + glyph.width > budget) {
            break;
        }
        result += glyph.bytes;
        currentWidth += glyph.width;
    }

    if (useEllipsis) {
        result += ellipsis;
    }
    return result;
}

std::string padRight(std::string_view text, int targetWidth, char fill) {
    std::string result(text);
    const int currentWidth = displayWidth(text);
    if (currentWidth < targetWidth) {
        result.append(static_cast<std::size_t>(targetWidth - currentWidth), fill);
    }
    return result;
}

std::vector<std::string> wrapText(std::string_view text, int maxWidth) {
    std::vector<std::string> lines;
    if (maxWidth <= 0) {
        return lines;
    }

    std::size_t start = 0;
    while (start <= text.size()) {
        std::size_t newlinePos = text.find('\n', start);
        std::string_view paragraph = (newlinePos == std::string_view::npos)
            ? text.substr(start)
            : text.substr(start, newlinePos - start);

        if (!paragraph.empty() && paragraph.back() == '\r') {
            paragraph.remove_suffix(1);
        }

        if (paragraph.empty()) {
            lines.emplace_back();
        } else {
            std::string currentLine;
            int currentWidth = 0;
            for (const auto& glyph : decodeUtf8(paragraph)) {
                if (glyph.width > maxWidth) {
                    continue;
                }
                if (currentWidth + glyph.width > maxWidth && !currentLine.empty()) {
                    lines.push_back(std::move(currentLine));
                    currentLine.clear();
                    currentWidth = 0;
                }
                currentLine += glyph.bytes;
                currentWidth += glyph.width;
            }
            if (!currentLine.empty()) {
                lines.push_back(std::move(currentLine));
            }
        }

        if (newlinePos == std::string_view::npos) {
            break;
        }
        start = newlinePos + 1;
    }

    return lines;
}

} // namespace cbitui::string_utils
