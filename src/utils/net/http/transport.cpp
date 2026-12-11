// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "transport.hpp"

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#include <vector>

#ifdef MININET_B_HAS_OPENSSL
#include <openssl/err.h>
#include <openssl/x509v3.h>
#endif

namespace mininet_b::detail {

namespace {

using Clock = std::chrono::steady_clock;

int waitFd(int fd, short events, int timeoutMs, const std::atomic<bool>* cancelToken, std::string& errOut) {
    auto deadline = Clock::now() + std::chrono::milliseconds(timeoutMs > 0 ? timeoutMs : 1);
    while (true) {
        if (isCancelled(cancelToken)) {
            errOut = "Operacion cancelada";
            return -2;
        }

        auto now = Clock::now();
        int remainingMs = 0;
        if (timeoutMs > 0) {
            if (now >= deadline) {
                errOut = "Tiempo de espera agotado (timeout)";
                return 0;
            }
            remainingMs = static_cast<int>(
                std::chrono::duration_cast<std::chrono::milliseconds>(deadline - now).count());
            if (remainingMs <= 0) remainingMs = 1;
        } else {
            remainingMs = 100;
        }

        int sliceMs = std::min(remainingMs, 100);
        struct pollfd pfd {};
        pfd.fd = fd;
        pfd.events = events;
        pfd.revents = 0;

        int rc = ::poll(&pfd, 1, sliceMs);
        if (rc > 0) return 1;
        if (rc < 0) {
            if (errno == EINTR) continue;
            errOut = std::string("Error en poll(): ") + std::strerror(errno);
            return -1;
        }
    }
}

} // namespace

bool isCancelled(const std::atomic<bool>* token) {
    return token != nullptr && token->load(std::memory_order_relaxed);
}

bool SocketTransport::connectTo(const Url& url, const RequestOptions& opts, std::string& errOut) {
    struct addrinfo hints {};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    std::string portStr = std::to_string(url.port);
    struct addrinfo* res = nullptr;
    int gaiErr = ::getaddrinfo(url.host.c_str(), portStr.c_str(), &hints, &res);
    if (gaiErr != 0) {
        errOut = std::string("No se pudo resolver el host '") + url.host + "': " + gai_strerror(gaiErr);
        return false;
    }

    std::string lastErr = "No se pudo establecer la conexion TCP";
    for (struct addrinfo* rp = res; rp != nullptr; rp = rp->ai_next) {
        if (isCancelled(opts.cancelToken)) {
            lastErr = "Operacion cancelada";
            break;
        }

        int fd = ::socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (fd < 0) {
            lastErr = std::string("Error creando socket: ") + std::strerror(errno);
            continue;
        }

        int flags = ::fcntl(fd, F_GETFL, 0);
        if (flags >= 0) {
            ::fcntl(fd, F_SETFL, flags | O_NONBLOCK);
        }

        int rc = ::connect(fd, rp->ai_addr, rp->ai_addrlen);
        if (rc == 0) {
            fd_ = fd;
            break;
        }

        if (errno == EINPROGRESS) {
            std::string waitErr;
            int w = waitFd(fd, POLLOUT, opts.connectTimeoutMs, opts.cancelToken, waitErr);
            if (w > 0) {
                int soErr = 0;
                socklen_t len = sizeof(soErr);
                if (::getsockopt(fd, SOL_SOCKET, SO_ERROR, &soErr, &len) == 0 && soErr == 0) {
                    fd_ = fd;
                    break;
                }
                lastErr = std::string("Error conectando: ") + std::strerror(soErr);
            } else {
                lastErr = waitErr;
            }
        } else {
            lastErr = std::string("Error en connect(): ") + std::strerror(errno);
        }

        ::close(fd);
    }

    ::freeaddrinfo(res);

    if (fd_ < 0) {
        errOut = lastErr;
        return false;
    }

    if (url.scheme == Scheme::HTTPS) {
#ifdef MININET_B_HAS_OPENSSL
        if (!initTls(url.host, opts, errOut)) {
            close();
            return false;
        }
#else
        errOut = "Soporte HTTPS no compilado (OpenSSL no disponible)";
        close();
        return false;
#endif
    }

    return true;
}

bool SocketTransport::writeAll(const char* data, size_t len, int timeoutMs, const std::atomic<bool>* cancelToken, std::string& errOut) {
    size_t sent = 0;
    while (sent < len) {
        if (isCancelled(cancelToken)) {
            errOut = "Operacion cancelada";
            return false;
        }
#ifdef MININET_B_HAS_OPENSSL
        if (ssl_ != nullptr) {
            int n = ::SSL_write(ssl_, data + sent, static_cast<int>(len - sent));
            if (n > 0) {
                sent += static_cast<size_t>(n);
                continue;
            }
            int sslErr = ::SSL_get_error(ssl_, n);
            if (sslErr == SSL_ERROR_WANT_READ || sslErr == SSL_ERROR_WANT_WRITE) {
                short ev = (sslErr == SSL_ERROR_WANT_READ) ? POLLIN : POLLOUT;
                if (waitFd(fd_, ev, timeoutMs, cancelToken, errOut) <= 0) return false;
                continue;
            }
            errOut = "Error escribiendo datos TLS";
            return false;
        }
#endif
        ssize_t n = ::send(fd_, data + sent, len - sent, MSG_NOSIGNAL);
        if (n > 0) {
            sent += static_cast<size_t>(n);
            continue;
        }
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            if (waitFd(fd_, POLLOUT, timeoutMs, cancelToken, errOut) <= 0) return false;
            continue;
        }
        if (n < 0 && errno == EINTR) continue;
        errOut = std::string("Error enviando datos: ") + std::strerror(errno);
        return false;
    }
    return true;
}

ssize_t SocketTransport::readSome(char* buf, size_t maxLen, int timeoutMs, const std::atomic<bool>* cancelToken, std::string& errOut) {
    while (true) {
        if (isCancelled(cancelToken)) {
            errOut = "Operacion cancelada";
            return -1;
        }
#ifdef MININET_B_HAS_OPENSSL
        if (ssl_ != nullptr) {
            int n = ::SSL_read(ssl_, buf, static_cast<int>(maxLen));
            if (n > 0) return static_cast<ssize_t>(n);
            int sslErr = ::SSL_get_error(ssl_, n);
            if (sslErr == SSL_ERROR_ZERO_RETURN) return 0;
            if (sslErr == SSL_ERROR_WANT_READ || sslErr == SSL_ERROR_WANT_WRITE) {
                short ev = (sslErr == SSL_ERROR_WANT_READ) ? POLLIN : POLLOUT;
                if (waitFd(fd_, ev, timeoutMs, cancelToken, errOut) <= 0) return -1;
                continue;
            }
            if (sslErr == SSL_ERROR_SYSCALL && errno == 0) return 0;
            errOut = "Error leyendo datos TLS";
            return -1;
        }
#endif
        ssize_t n = ::recv(fd_, buf, maxLen, 0);
        if (n > 0) return n;
        if (n == 0) return 0;
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            if (waitFd(fd_, POLLIN, timeoutMs, cancelToken, errOut) <= 0) return -1;
            continue;
        }
        if (errno == EINTR) continue;
        errOut = std::string("Error leyendo socket: ") + std::strerror(errno);
        return -1;
    }
}

void SocketTransport::close() {
#ifdef MININET_B_HAS_OPENSSL
    if (ssl_ != nullptr) {
        ::SSL_shutdown(ssl_);
        ::SSL_free(ssl_);
        ssl_ = nullptr;
    }
    if (sslCtx_ != nullptr) {
        ::SSL_CTX_free(sslCtx_);
        sslCtx_ = nullptr;
    }
#endif
    if (fd_ >= 0) {
        ::close(fd_);
        fd_ = -1;
    }
}

#ifdef MININET_B_HAS_OPENSSL
bool SocketTransport::initTls(const std::string& host, const RequestOptions& opts, std::string& errOut) {
    sslCtx_ = ::SSL_CTX_new(::TLS_client_method());
    if (sslCtx_ == nullptr) {
        errOut = "No se pudo crear SSL_CTX";
        return false;
    }

    if (opts.verifyTls) {
        ::SSL_CTX_set_default_verify_paths(sslCtx_);
        ::SSL_CTX_set_verify(sslCtx_, SSL_VERIFY_PEER, nullptr);
    } else {
        ::SSL_CTX_set_verify(sslCtx_, SSL_VERIFY_NONE, nullptr);
    }

    ssl_ = ::SSL_new(sslCtx_);
    if (ssl_ == nullptr) {
        errOut = "No se pudo crear objeto SSL";
        return false;
    }

    ::SSL_set_tlsext_host_name(ssl_, host.c_str());
    if (opts.verifyTls) {
        ::SSL_set1_host(ssl_, host.c_str());
    }
    ::SSL_set_fd(ssl_, fd_);

    while (true) {
        if (isCancelled(opts.cancelToken)) {
            errOut = "Operacion cancelada";
            return false;
        }
        int rc = ::SSL_connect(ssl_);
        if (rc == 1) return true;

        int sslErr = ::SSL_get_error(ssl_, rc);
        if (sslErr == SSL_ERROR_WANT_READ || sslErr == SSL_ERROR_WANT_WRITE) {
            short ev = (sslErr == SSL_ERROR_WANT_READ) ? POLLIN : POLLOUT;
            if (waitFd(fd_, ev, opts.connectTimeoutMs, opts.cancelToken, errOut) <= 0) return false;
            continue;
        }

        unsigned long code = ::ERR_get_error();
        char errBuf[256] = {};
        ::ERR_error_string_n(code, errBuf, sizeof(errBuf));
        errOut = std::string("Fallo en handshake TLS: ") + (code != 0 ? errBuf : "error desconocido");
        return false;
    }
}
#endif

// --- BufferedReader ---

BufferedReader::BufferedReader(SocketTransport& transport, int timeoutMs, const std::atomic<bool>* cancelToken)
    : transport_(transport), timeoutMs_(timeoutMs), cancelToken_(cancelToken) {}

bool BufferedReader::readLine(std::string& lineOut, std::string& errOut, size_t maxLen) {
    lineOut.clear();
    while (true) {
        auto nl = buffer_.find('\n');
        if (nl != std::string::npos) {
            lineOut = buffer_.substr(0, nl);
            buffer_.erase(0, nl + 1);
            if (!lineOut.empty() && lineOut.back() == '\r') lineOut.pop_back();
            return true;
        }
        if (buffer_.size() > maxLen) {
            errOut = "Linea HTTP demasiado larga";
            return false;
        }
        char tmp[4096];
        ssize_t n = transport_.readSome(tmp, sizeof(tmp), timeoutMs_, cancelToken_, errOut);
        if (n < 0) return false;
        if (n == 0) {
            if (!buffer_.empty()) {
                lineOut = std::move(buffer_);
                buffer_.clear();
                if (!lineOut.empty() && lineOut.back() == '\r') lineOut.pop_back();
                return true;
            }
            errOut = "Conexion cerrada inesperadamente al leer cabeceras";
            return false;
        }
        buffer_.append(tmp, static_cast<size_t>(n));
    }
}

ssize_t BufferedReader::readBytes(char* out, size_t maxLen, std::string& errOut) {
    if (!buffer_.empty()) {
        size_t toCopy = std::min(maxLen, buffer_.size());
        std::memcpy(out, buffer_.data(), toCopy);
        buffer_.erase(0, toCopy);
        return static_cast<ssize_t>(toCopy);
    }
    return transport_.readSome(out, maxLen, timeoutMs_, cancelToken_, errOut);
}

bool BufferedReader::readExact(size_t count, const std::function<bool(const char*, size_t)>& sink, std::string& errOut) {
    std::vector<char> tmp(std::min<size_t>(count, 65536));
    size_t remaining = count;
    while (remaining > 0) {
        size_t want = std::min(remaining, tmp.size());
        ssize_t n = readBytes(tmp.data(), want, errOut);
        if (n < 0) return false;
        if (n == 0) {
            errOut = "Conexion cerrada antes de completar el cuerpo";
            return false;
        }
        if (!sink(tmp.data(), static_cast<size_t>(n))) {
            errOut = "Transferencia cancelada por el usuario";
            return false;
        }
        remaining -= static_cast<size_t>(n);
    }
    return true;
}

} // namespace mininet_b::detail
