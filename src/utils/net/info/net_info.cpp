// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "net/info/net_info.hpp"
#include "net/http/client.hpp"

#include <algorithm>
#include <arpa/inet.h>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <unordered_map>

namespace mininet_b {

namespace {

std::string addrToString(const struct sockaddr* sa) {
    if (sa == nullptr) return "";
    char buf[INET6_ADDRSTRLEN] = {};
    if (sa->sa_family == AF_INET) {
        const auto* sin = reinterpret_cast<const struct sockaddr_in*>(sa);
        if (::inet_ntop(AF_INET, &sin->sin_addr, buf, sizeof(buf)) != nullptr) {
            return std::string(buf);
        }
    } else if (sa->sa_family == AF_INET6) {
        const auto* sin6 = reinterpret_cast<const struct sockaddr_in6*>(sa);
        if (::inet_ntop(AF_INET6, &sin6->sin6_addr, buf, sizeof(buf)) != nullptr) {
            return std::string(buf);
        }
    }
    return "";
}

void pushUnique(std::vector<std::string>& vec, const std::string& val) {
    if (val.empty()) return;
    if (std::find(vec.begin(), vec.end(), val) == vec.end()) {
        vec.push_back(val);
    }
}

} // namespace

std::string getHostname() {
    char buf[256] = {};
    if (::gethostname(buf, sizeof(buf) - 1) == 0) {
        buf[sizeof(buf) - 1] = '\0';
        return std::string(buf);
    }
    return "";
}

std::vector<NetworkInterface> getLocalInterfaces() {
    std::vector<NetworkInterface> result;
    struct ifaddrs* ifaddr = nullptr;
    if (::getifaddrs(&ifaddr) != 0 || ifaddr == nullptr) {
        return result;
    }

    std::unordered_map<std::string, size_t> indexByName;

    for (struct ifaddrs* ifa = ifaddr; ifa != nullptr; ifa = ifa->ifa_next) {
        if (ifa->ifa_name == nullptr) continue;

        std::string name(ifa->ifa_name);
        auto it = indexByName.find(name);
        size_t idx = 0;
        if (it == indexByName.end()) {
            idx = result.size();
            indexByName[name] = idx;
            NetworkInterface iface;
            iface.name = name;
            iface.isUp = (ifa->ifa_flags & IFF_UP) != 0;
            iface.isRunning = (ifa->ifa_flags & IFF_RUNNING) != 0;
            iface.isLoopback = (ifa->ifa_flags & IFF_LOOPBACK) != 0;
            result.push_back(std::move(iface));
        } else {
            idx = it->second;
        }

        if (ifa->ifa_addr != nullptr) {
            if (ifa->ifa_addr->sa_family == AF_INET) {
                pushUnique(result[idx].ipv4, addrToString(ifa->ifa_addr));
            } else if (ifa->ifa_addr->sa_family == AF_INET6) {
                pushUnique(result[idx].ipv6, addrToString(ifa->ifa_addr));
            }
        }
    }

    ::freeifaddrs(ifaddr);
    return result;
}

HostInfo resolveHost(const std::string& host) {
    HostInfo info;
    info.host = host;

    struct addrinfo hints {};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    struct addrinfo* res = nullptr;
    int err = ::getaddrinfo(host.c_str(), nullptr, &hints, &res);
    if (err != 0) {
        info.error = std::string("Error resolviendo host: ") + gai_strerror(err);
        return info;
    }

    for (struct addrinfo* rp = res; rp != nullptr; rp = rp->ai_next) {
        if (rp->ai_family == AF_INET) {
            pushUnique(info.ipv4, addrToString(rp->ai_addr));
        } else if (rp->ai_family == AF_INET6) {
            pushUnique(info.ipv6, addrToString(rp->ai_addr));
        }
    }

    ::freeaddrinfo(res);
    return info;
}

PingResult pingTcp(const std::string& host, uint16_t port, int timeoutMs) {
    PingResult out;

    struct addrinfo hints {};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    std::string portStr = std::to_string(port);
    struct addrinfo* res = nullptr;
    int err = ::getaddrinfo(host.c_str(), portStr.c_str(), &hints, &res);
    if (err != 0) {
        out.error = std::string("Error resolviendo host: ") + gai_strerror(err);
        return out;
    }

    std::string lastErr = "No se pudo conectar";
    for (struct addrinfo* rp = res; rp != nullptr; rp = rp->ai_next) {
        int fd = ::socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (fd < 0) {
            lastErr = std::string("Error creando socket: ") + std::strerror(errno);
            continue;
        }

        int flags = ::fcntl(fd, F_GETFL, 0);
        if (flags >= 0) {
            ::fcntl(fd, F_SETFL, flags | O_NONBLOCK);
        }

        auto t0 = std::chrono::steady_clock::now();
        int rc = ::connect(fd, rp->ai_addr, rp->ai_addrlen);
        bool connected = false;

        if (rc == 0) {
            connected = true;
        } else if (errno == EINPROGRESS) {
            struct pollfd pfd {};
            pfd.fd = fd;
            pfd.events = POLLOUT;
            int prc = ::poll(&pfd, 1, timeoutMs > 0 ? timeoutMs : 1000);
            if (prc > 0) {
                int soErr = 0;
                socklen_t len = sizeof(soErr);
                if (::getsockopt(fd, SOL_SOCKET, SO_ERROR, &soErr, &len) == 0 && soErr == 0) {
                    connected = true;
                } else {
                    lastErr = std::string("Error conectando: ") + std::strerror(soErr);
                }
            } else if (prc == 0) {
                lastErr = "Tiempo de espera agotado (timeout)";
            } else {
                lastErr = std::string("Error en poll(): ") + std::strerror(errno);
            }
        } else {
            lastErr = std::string("Error en connect(): ") + std::strerror(errno);
        }

        auto t1 = std::chrono::steady_clock::now();
        ::close(fd);

        if (connected) {
            out.reachable = true;
            out.latencyMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
            out.resolvedIp = addrToString(rp->ai_addr);
            out.error.clear();
            ::freeaddrinfo(res);
            return out;
        }
    }

    ::freeaddrinfo(res);
    out.error = lastErr;
    return out;
}

bool checkConnectivity(const std::string& host, uint16_t port, int timeoutMs) {
    return pingTcp(host, port, timeoutMs).reachable;
}

RemoteInfo probeUrl(const std::string& url, const RequestOptions& opts) {
    RemoteInfo info;
    HttpClient client(opts);
    Response resp = client.head(url);

    info.statusCode = resp.statusCode;
    info.finalUrl = resp.finalUrl;
    info.headers = resp.headers;
    info.error = resp.error;
    info.ok = resp.ok();
    info.contentLength = resp.contentLength();
    info.acceptsRanges = resp.acceptsRanges();

    if (auto ct = resp.headers.get("Content-Type"); ct.has_value()) {
        info.contentType = *ct;
    }
    if (auto et = resp.headers.get("ETag"); et.has_value()) {
        info.etag = *et;
    }
    if (auto lm = resp.headers.get("Last-Modified"); lm.has_value()) {
        info.lastModified = *lm;
    }

    return info;
}

} // namespace mininet_b
