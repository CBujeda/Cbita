// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GAME_WORDLE_TEXT_HPP
#define CBITA_GAME_WORDLE_TEXT_HPP

#include <string>
#include <string_view>
#include <vector>

namespace cbita::games::wordle_text {

std::vector<std::string> splitNormalizedLetters(std::string_view input);
std::string normalizeWord(std::string_view input);
std::string toUpperUtf8(std::string_view input);
std::string currentDateIso();

std::string trim(std::string_view sv);
std::vector<std::string> splitChar(std::string_view text, char delimiter);
std::string joinChar(const std::vector<std::string>& items, char delimiter);
std::string joinLetters(const std::vector<std::string>& letters);

} // namespace cbita::games::wordle_text

#endif
