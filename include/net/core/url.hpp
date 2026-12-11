// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef MININET_B_CORE_URL_HPP
#define MININET_B_CORE_URL_HPP

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace mininet_b {

enum class Scheme {
    HTTP = 0,
    HTTPS = 1
};

std::string schemeToString(Scheme scheme);

struct Url {
    Scheme      scheme = Scheme::HTTP;
    std::string userInfo;
    std::string host;
    uint16_t    port = 80;
    std::string path = "/";
    std::string query;
    std::string fragment;

    uint16_t defaultPort() const noexcept;
    bool hasExplicitPort() const noexcept;

    /// Valor adecuado para la cabecera HTTP "Host".
    std::string hostHeader() const;

    /// Ruta + query listos para la línea de petición HTTP (p. ej. "/api/v1?x=1").
    std::string requestTarget() const;

    /// Reconstruye la URL completa como texto.
    std::string toString() const;

    /// Resuelve una URL relativa o absoluta tomando esta URL como base (útil para redirecciones).
    std::optional<Url> resolve(std::string_view relativeOrAbsolute) const;

    /// Parsea una URL HTTP o HTTPS. Devuelve std::nullopt si es inválida.
    static std::optional<Url> parse(std::string_view raw);
};

std::string urlEncode(std::string_view input);
std::string urlDecode(std::string_view input);
std::string buildQuery(const std::vector<std::pair<std::string, std::string>>& params);

} // namespace mininet_b

#endif // MININET_B_CORE_URL_HPP
