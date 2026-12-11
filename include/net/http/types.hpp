// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef MININET_B_HTTP_TYPES_HPP
#define MININET_B_HTTP_TYPES_HPP

#include "net/core/headers.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace mininet_b {

enum class Method {
    GET = 0,
    POST = 1,
    HEAD = 2,
    PUT = 3,
    DELETE = 4,
    PATCH = 5,
    OPTIONS = 6
};

std::string methodToString(Method method);

/// Progreso de una transferencia HTTP individual.
struct TransferProgress {
    uint64_t downloadedBytes = 0;
    uint64_t totalBytes = 0; // 0 si el servidor no informa Content-Length
    double   speedBytesPerSec = 0.0;

    /// Porcentaje [0.0, 100.0], o -1.0 si totalBytes es desconocido.
    double percentage() const noexcept;
};

/// Callback llamado al recibir cada bloque de datos. Devolver false cancela la transferencia.
using DataCallback = std::function<bool(const char* data, size_t size)>;

/// Callback de progreso opcional durante una petición HTTP.
using ProgressCallback = std::function<void(const TransferProgress& progress)>;

struct RequestOptions {
    Headers            headers;
    int                connectTimeoutMs = 10000;
    int                readTimeoutMs = 30000;
    bool               followRedirects = true;
    int                maxRedirects = 10;
    bool               verifyTls = true;
    std::string        userAgent = "mininet_b/1.0 (Cbita)";
    size_t             readBufferSize = 65536;
    std::atomic<bool>* cancelToken = nullptr;
};

struct Response {
    int         statusCode = 0;
    std::string statusText;
    Headers     headers;
    std::string body;
    std::string finalUrl;
    std::string error;

    bool ok() const noexcept { return error.empty() && statusCode >= 200 && statusCode < 300; }
    bool isRedirect() const noexcept;

    std::optional<uint64_t> contentLength() const;
    bool acceptsRanges() const;

    /// Copia el cuerpo como vector de bytes (útil para datos binarios en memoria).
    std::vector<uint8_t> bodyBytes() const;
};

} // namespace mininet_b

#endif // MININET_B_HTTP_TYPES_HPP
