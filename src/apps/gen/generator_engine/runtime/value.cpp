// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "generator_engine/runtime/value.hpp"

#include <cstdlib>

#include "core/string_utils.hpp"

namespace gen::engine {

Value Value::fromLiteral(const LiteralValue& lit) {
    if (std::holds_alternative<std::int64_t>(lit)) {
        return Value(std::get<std::int64_t>(lit));
    }
    if (std::holds_alternative<bool>(lit)) {
        return Value(std::get<bool>(lit));
    }
    return Value(std::get<std::string>(lit));
}

Value Value::defaultFor(VarType type) {
    switch (type) {
        case VarType::Int:    return Value(std::int64_t{0});
        case VarType::Bool:   return Value(false);
        case VarType::String: return Value(std::string{});
    }
    return Value(std::string{});
}

std::int64_t Value::asInt() const {
    if (isInt()) {
        return std::get<std::int64_t>(data_);
    }
    if (isBool()) {
        return std::get<bool>(data_) ? 1 : 0;
    }
    const auto& s = std::get<std::string>(data_);
    if (s.empty()) {
        return 0;
    }
    return std::strtoll(s.c_str(), nullptr, 10);
}

bool Value::asBool() const {
    if (isBool()) {
        return std::get<bool>(data_);
    }
    if (isInt()) {
        return std::get<std::int64_t>(data_) != 0;
    }
    const std::string lower = str::toLower(str::trim(std::get<std::string>(data_)));
    return !lower.empty() && lower != "false" && lower != "0";
}

std::string Value::asString() const {
    if (isString()) {
        return std::get<std::string>(data_);
    }
    if (isInt()) {
        return std::to_string(std::get<std::int64_t>(data_));
    }
    return std::get<bool>(data_) ? "true" : "false";
}

Value Value::coercedTo(VarType type) const {
    switch (type) {
        case VarType::Int:    return Value(asInt());
        case VarType::Bool:   return Value(asBool());
        case VarType::String: return Value(asString());
    }
    return *this;
}

bool Value::equals(const Value& other) const {
    if (isInt() && other.isInt()) {
        return std::get<std::int64_t>(data_) == std::get<std::int64_t>(other.data_);
    }
    if (isBool() && other.isBool()) {
        return std::get<bool>(data_) == std::get<bool>(other.data_);
    }
    return asString() == other.asString();
}

} // namespace gen::engine
