// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "generators/password_generator.hpp"

#include <algorithm>
#include <random>
#include <string_view>

namespace gen::password_generator {

std::string generate(std::size_t length) {
    constexpr std::string_view kLower   = "abcdefghijklmnopqrstuvwxyz";
    constexpr std::string_view kUpper   = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    constexpr std::string_view kDigits  = "0123456789";
    constexpr std::string_view kSymbols = "!@#$%^&*()-_=+[]{}";
    constexpr std::string_view kAll     =
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!@#$%^&*()-_=+[]{}";

    if (length < 4) {
        length = 4;
    } else if (length > 128) {
        length = 128;
    }

    std::random_device rd;
    std::mt19937 rng(rd());

    auto pickFrom = [&](std::string_view alphabet) {
        std::uniform_int_distribution<std::size_t> dist(0, alphabet.size() - 1);
        return alphabet[dist(rng)];
    };

    std::string pass;
    pass.reserve(length);
    pass.push_back(pickFrom(kLower));
    pass.push_back(pickFrom(kUpper));
    pass.push_back(pickFrom(kDigits));
    pass.push_back(pickFrom(kSymbols));

    while (pass.size() < length) {
        pass.push_back(pickFrom(kAll));
    }

    std::shuffle(pass.begin(), pass.end(), rng);
    return pass;
}

} // namespace gen::password_generator
