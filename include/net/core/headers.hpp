// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef MININET_B_CORE_HEADERS_HPP
#define MININET_B_CORE_HEADERS_HPP

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace mininet_b {

/// Colección de cabeceras HTTP con búsqueda insensible a mayúsculas/minúsculas.
class Headers {
public:
    using Entry = std::pair<std::string, std::string>;

    void set(std::string key, std::string value);
    void add(std::string key, std::string value);
    void remove(std::string_view key);
    void clear() noexcept;

    bool has(std::string_view key) const;
    std::optional<std::string> get(std::string_view key) const;
    std::vector<std::string> getAll(std::string_view key) const;

    bool empty() const noexcept { return entries_.empty(); }
    size_t size() const noexcept { return entries_.size(); }
    const std::vector<Entry>& entries() const noexcept { return entries_; }

private:
    std::vector<Entry> entries_;
};

} // namespace mininet_b

#endif // MININET_B_CORE_HEADERS_HPP
