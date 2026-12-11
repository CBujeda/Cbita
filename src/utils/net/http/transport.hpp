// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef MININET_B_INTERNAL_HTTP_TRANSPORT_HPP
#define MININET_B_INTERNAL_HTTP_TRANSPORT_HPP

#include "net/core/url.hpp"
#include "net/http/types.hpp"

#include <atomic>
#include <cstddef>
#include <functional>
#include <string>
#include <sys/types.h>

#ifdef MININET_B_HAS_OPENSSL
#include <openssl/ssl.h>
#endif

namespace mininet_b::detail {

bool isCancelled(const std::atomic<bool>* token);

/// Transporte TCP + TLS (OpenSSL) con timeouts no bloqueantes y cancelación reactiva.
class SocketTransport {
public:
    SocketTransport() = default;
    ~SocketTransport() { close(); }

    SocketTransport(const SocketTransport&) = delete;
    SocketTransport& operator=(const SocketTransport&) = delete;

    bool connectTo(const Url& url, const RequestOptions& opts, std::string& errOut);
    bool writeAll(const char* data, size_t len, int timeoutMs, const std::atomic<bool>* cancelToken, std::string& errOut);

    /// Devuelve >0 bytes leídos, 0 en EOF limpio, -1 en error/timeout/cancelación.
    ssize_t readSome(char* buf, size_t maxLen, int timeoutMs, const std::atomic<bool>* cancelToken, std::string& errOut);

    void close();

private:
#ifdef MININET_B_HAS_OPENSSL
    bool initTls(const std::string& host, const RequestOptions& opts, std::string& errOut);
    SSL_CTX* sslCtx_ = nullptr;
    SSL*     ssl_ = nullptr;
#endif
    int fd_ = -1;
};

/// Lector con buffer interno sobre SocketTransport para parsear líneas HTTP y cuerpos.
class BufferedReader {
public:
    BufferedReader(SocketTransport& transport, int timeoutMs, const std::atomic<bool>* cancelToken);

    bool readLine(std::string& lineOut, std::string& errOut, size_t maxLen = 65536);
    ssize_t readBytes(char* out, size_t maxLen, std::string& errOut);
    bool readExact(size_t count, const std::function<bool(const char*, size_t)>& sink, std::string& errOut);

private:
    SocketTransport&         transport_;
    int                      timeoutMs_;
    const std::atomic<bool>* cancelToken_;
    std::string              buffer_;
};

} // namespace mininet_b::detail

#endif // MININET_B_INTERNAL_HTTP_TRANSPORT_HPP
