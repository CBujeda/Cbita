// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef MININET_B_HTTP_CLIENT_HPP
#define MININET_B_HTTP_CLIENT_HPP

#include "net/http/types.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace mininet_b {

class HttpClient {
public:
    HttpClient() = default;
    explicit HttpClient(RequestOptions defaultOptions);

    void setDefaultOptions(RequestOptions opts);
    const RequestOptions& defaultOptions() const noexcept { return defaultOptions_; }

    /// Ejecuta una petición HTTP/HTTPS. Si onChunk está definido, los datos se entregan
    /// por trozos al callback en lugar de acumularse en Response::body.
    Response request(Method method,
                     const std::string& url,
                     const std::string& body = "",
                     const RequestOptions* opts = nullptr,
                     DataCallback onChunk = nullptr,
                     ProgressCallback onProgress = nullptr) const;

    Response get(const std::string& url, const RequestOptions* opts = nullptr) const;
    Response head(const std::string& url, const RequestOptions* opts = nullptr) const;
    Response post(const std::string& url,
                  const std::string& body,
                  const std::string& contentType = "application/octet-stream",
                  const RequestOptions* opts = nullptr) const;
    Response put(const std::string& url,
                 const std::string& body,
                 const std::string& contentType = "application/octet-stream",
                 const RequestOptions* opts = nullptr) const;
    Response del(const std::string& url, const RequestOptions* opts = nullptr) const;

    /// Descarga en streaming entregando cada bloque a onChunk sin cargar todo en RAM.
    Response getStream(const std::string& url,
                       DataCallback onChunk,
                       ProgressCallback onProgress = nullptr,
                       const RequestOptions* opts = nullptr) const;

private:
    RequestOptions defaultOptions_;
};

// --- Funciones rápidas de alto nivel ---

Response fetch(const std::string& url, const RequestOptions& opts = {});
std::optional<std::string> fetchText(const std::string& url, const RequestOptions& opts = {});
std::optional<std::vector<uint8_t>> fetchBytes(const std::string& url, const RequestOptions& opts = {});
Response head(const std::string& url, const RequestOptions& opts = {});
Response post(const std::string& url,
              const std::string& body,
              const std::string& contentType = "application/json",
              const RequestOptions& opts = {});

} // namespace mininet_b

#endif // MININET_B_HTTP_CLIENT_HPP
