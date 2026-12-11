// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef MININET_B_INFO_NET_INFO_HPP
#define MININET_B_INFO_NET_INFO_HPP

#include "net/http/types.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace mininet_b {

struct NetworkInterface {
    std::string              name;
    std::vector<std::string> ipv4;
    std::vector<std::string> ipv6;
    bool                     isUp = false;
    bool                     isRunning = false;
    bool                     isLoopback = false;
};

struct HostInfo {
    std::string              host;
    std::vector<std::string> ipv4;
    std::vector<std::string> ipv6;
    std::string              error;

    bool ok() const noexcept { return error.empty() && (!ipv4.empty() || !ipv6.empty()); }
};

struct PingResult {
    bool        reachable = false;
    double      latencyMs = -1.0;
    std::string resolvedIp;
    std::string error;
};

struct RemoteInfo {
    bool                    ok = false;
    int                     statusCode = 0;
    std::string             finalUrl;
    std::optional<uint64_t> contentLength;
    std::string             contentType;
    bool                    acceptsRanges = false;
    std::string             etag;
    std::string             lastModified;
    Headers                 headers;
    std::string             error;
};

/// Devuelve el nombre de host del sistema local.
std::string getHostname();

/// Lista las interfaces de red locales (IPv4/IPv6 y estado).
std::vector<NetworkInterface> getLocalInterfaces();

/// Resuelve un nombre de dominio o dirección IP mediante DNS.
HostInfo resolveHost(const std::string& host);

/// Mide la latencia de conexión TCP (en milisegundos) a host:port.
PingResult pingTcp(const std::string& host, uint16_t port, int timeoutMs = 3000);

/// Comprueba rápidamente si hay conectividad TCP hacia un destino.
bool checkConnectivity(const std::string& host = "1.1.1.1",
                       uint16_t port = 443,
                       int timeoutMs = 3000);

/// Consulta los metadatos de un recurso remoto mediante una petición HEAD sin descargar el cuerpo.
RemoteInfo probeUrl(const std::string& url, const RequestOptions& opts = {});

} // namespace mininet_b

#endif // MININET_B_INFO_NET_INFO_HPP
