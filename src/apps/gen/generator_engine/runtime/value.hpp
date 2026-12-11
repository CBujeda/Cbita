// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GEN_ENGINE_RUNTIME_VALUE_HPP
#define CBITA_GEN_ENGINE_RUNTIME_VALUE_HPP

#include <cstdint>
#include <string>
#include <variant>

#include "generator_engine/ast/ast.hpp"

namespace gen::engine {

class Value {
public:
    Value() : data_(std::string{}) {}
    explicit Value(std::int64_t v) : data_(v) {}
    explicit Value(bool v) : data_(v) {}
    explicit Value(std::string v) : data_(std::move(v)) {}

    static Value fromLiteral(const LiteralValue& lit);
    static Value defaultFor(VarType type);

    bool isInt() const { return std::holds_alternative<std::int64_t>(data_); }
    bool isBool() const { return std::holds_alternative<bool>(data_); }
    bool isString() const { return std::holds_alternative<std::string>(data_); }

    std::int64_t asInt() const;
    bool asBool() const;
    std::string asString() const;

    Value coercedTo(VarType type) const;

    bool equals(const Value& other) const;

private:
    std::variant<std::int64_t, bool, std::string> data_;
};

} // namespace gen::engine

#endif // CBITA_GEN_ENGINE_RUNTIME_VALUE_HPP
