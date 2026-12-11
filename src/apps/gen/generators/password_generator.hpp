// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GEN_GENERATORS_PASSWORD_GENERATOR_HPP
#define CBITA_GEN_GENERATORS_PASSWORD_GENERATOR_HPP

#include <cstddef>
#include <string>

namespace gen::password_generator {

std::string generate(std::size_t length = 16);

} // namespace gen::password_generator

#endif // CBITA_GEN_GENERATORS_PASSWORD_GENERATOR_HPP
