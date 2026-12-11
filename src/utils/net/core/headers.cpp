// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "net/core/headers.hpp"

#include <algorithm>
#include <cctype>

namespace mininet_b {

namespace {

bool iequals(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) !=
            std::tolower(static_cast<unsigned char>(b[i]))) {
            return false;
        }
    }
    return true;
}

} // namespace

void Headers::set(std::string key, std::string value) {
    remove(key);
    entries_.emplace_back(std::move(key), std::move(value));
}

void Headers::add(std::string key, std::string value) {
    entries_.emplace_back(std::move(key), std::move(value));
}

void Headers::remove(std::string_view key) {
    entries_.erase(
        std::remove_if(entries_.begin(), entries_.end(),
                       [key](const Entry& e) { return iequals(e.first, key); }),
        entries_.end());
}

void Headers::clear() noexcept {
    entries_.clear();
}

bool Headers::has(std::string_view key) const {
    for (const auto& e : entries_) {
        if (iequals(e.first, key)) return true;
    }
    return false;
}

std::optional<std::string> Headers::get(std::string_view key) const {
    for (const auto& e : entries_) {
        if (iequals(e.first, key)) return e.second;
    }
    return std::nullopt;
}

std::vector<std::string> Headers::getAll(std::string_view key) const {
    std::vector<std::string> out;
    for (const auto& e : entries_) {
        if (iequals(e.first, key)) out.push_back(e.second);
    }
    return out;
}

} // namespace mininet_b
