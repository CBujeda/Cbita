// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "generator_engine/runtime/environment.hpp"

namespace gen::engine {

void Environment::define(const std::string& name, Value value) {
    values_[name] = std::move(value);
}

bool Environment::assign(const std::string& name, Value value) {
    auto it = values_.find(name);
    if (it != values_.end()) {
        it->second = std::move(value);
        return true;
    }
    if (parent_ != nullptr) {
        return parent_->assign(name, std::move(value));
    }
    return false;
}

std::optional<Value> Environment::get(std::string_view name) const {
    auto it = values_.find(std::string(name));
    if (it != values_.end()) {
        return it->second;
    }
    if (parent_ != nullptr) {
        return parent_->get(name);
    }
    return std::nullopt;
}

bool Environment::contains(std::string_view name) const {
    return get(name).has_value();
}

void Environment::collectStrings(tplb::TemplateVars& out) const {
    if (parent_ != nullptr) {
        parent_->collectStrings(out);
    }
    for (const auto& [k, v] : values_) {
        out[k] = v.asString();
    }
}

tplb::TemplateVars Environment::flattenToTemplateVars() const {
    tplb::TemplateVars out;
    collectStrings(out);
    return out;
}

} // namespace gen::engine
