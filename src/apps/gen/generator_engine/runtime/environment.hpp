// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GEN_ENGINE_RUNTIME_ENVIRONMENT_HPP
#define CBITA_GEN_ENGINE_RUNTIME_ENVIRONMENT_HPP

#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>

#include "generator_engine/runtime/value.hpp"
#include "template_engine/tplb_document.hpp"

namespace gen::engine {

/**
 * @brief Tabla de símbolos con soporte para ámbitos léxicos anidados (if, for, use).
 */
class Environment {
public:
    explicit Environment(Environment* parent = nullptr) : parent_(parent) {}

    void define(const std::string& name, Value value);
    bool assign(const std::string& name, Value value);
    std::optional<Value> get(std::string_view name) const;
    bool contains(std::string_view name) const;

    tplb::TemplateVars flattenToTemplateVars() const;

private:
    void collectStrings(tplb::TemplateVars& out) const;

    Environment* parent_ = nullptr;
    std::unordered_map<std::string, Value> values_;
};

} // namespace gen::engine

#endif // CBITA_GEN_ENGINE_RUNTIME_ENVIRONMENT_HPP
