// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "net/core/url.hpp"

#include <cctype>
#include <cstdio>

namespace mininet_b {

namespace {

std::string toLowerCopy(std::string_view sv) {
    std::string out;
    out.reserve(sv.size());
    for (unsigned char c : sv) {
        out.push_back(static_cast<char>(std::tolower(c)));
    }
    return out;
}

int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    return -1;
}

std::string normalizePath(const std::string& rawPath) {
    if (rawPath.empty()) return "/";

    bool trailingSlash = (rawPath.back() == '/');
    std::vector<std::string> segments;
    size_t i = 0;
    while (i < rawPath.size()) {
        while (i < rawPath.size() && rawPath[i] == '/') ++i;
        size_t start = i;
        while (i < rawPath.size() && rawPath[i] != '/') ++i;
        if (start < i) {
            std::string seg = rawPath.substr(start, i - start);
            if (seg == ".") {
                continue;
            } else if (seg == "..") {
                if (!segments.empty()) segments.pop_back();
            } else {
                segments.push_back(std::move(seg));
            }
        }
    }

    std::string result = "/";
    for (size_t idx = 0; idx < segments.size(); ++idx) {
        if (idx > 0) result.push_back('/');
        result += segments[idx];
    }
    if (trailingSlash && result.size() > 1) {
        result.push_back('/');
    }
    return result;
}

} // namespace

std::string schemeToString(Scheme scheme) {
    switch (scheme) {
        case Scheme::HTTP:  return "http";
        case Scheme::HTTPS: return "https";
    }
    return "http";
}

uint16_t Url::defaultPort() const noexcept {
    return (scheme == Scheme::HTTPS) ? 443 : 80;
}

bool Url::hasExplicitPort() const noexcept {
    return port != defaultPort();
}

std::string Url::hostHeader() const {
    bool isIpv6 = (host.find(':') != std::string::npos);
    std::string out = isIpv6 ? ("[" + host + "]") : host;
    if (hasExplicitPort()) {
        out += ":" + std::to_string(port);
    }
    return out;
}

std::string Url::requestTarget() const {
    std::string target = path.empty() ? "/" : path;
    if (target.front() != '/') {
        target.insert(target.begin(), '/');
    }
    if (!query.empty()) {
        target.push_back('?');
        target += query;
    }
    return target;
}

std::string Url::toString() const {
    std::string out = schemeToString(scheme) + "://";
    if (!userInfo.empty()) {
        out += userInfo + "@";
    }
    out += hostHeader();
    out += requestTarget();
    if (!fragment.empty()) {
        out.push_back('#');
        out += fragment;
    }
    return out;
}

std::optional<Url> Url::resolve(std::string_view relativeOrAbsolute) const {
    if (relativeOrAbsolute.empty()) {
        return *this;
    }

    if (relativeOrAbsolute.find("://") != std::string_view::npos) {
        return Url::parse(relativeOrAbsolute);
    }

    if (relativeOrAbsolute.size() >= 2 && relativeOrAbsolute[0] == '/' && relativeOrAbsolute[1] == '/') {
        return Url::parse(schemeToString(scheme) + ":" + std::string(relativeOrAbsolute));
    }

    Url resolved = *this;
    resolved.fragment.clear();

    std::string_view ref = relativeOrAbsolute;
    auto hashPos = ref.find('#');
    if (hashPos != std::string_view::npos) {
        resolved.fragment = std::string(ref.substr(hashPos + 1));
        ref = ref.substr(0, hashPos);
    }

    if (ref.empty()) {
        return resolved;
    }

    if (ref.front() == '?') {
        resolved.query = std::string(ref.substr(1));
        return resolved;
    }

    std::string_view refPath = ref;
    auto queryPos = ref.find('?');
    if (queryPos != std::string_view::npos) {
        resolved.query = std::string(ref.substr(queryPos + 1));
        refPath = ref.substr(0, queryPos);
    } else {
        resolved.query.clear();
    }

    if (refPath.front() == '/') {
        resolved.path = normalizePath(std::string(refPath));
    } else {
        std::string baseDir = path.empty() ? "/" : path;
        auto lastSlash = baseDir.rfind('/');
        if (lastSlash != std::string::npos) {
            baseDir = baseDir.substr(0, lastSlash + 1);
        } else {
            baseDir = "/";
        }
        resolved.path = normalizePath(baseDir + std::string(refPath));
    }

    return resolved;
}

std::optional<Url> Url::parse(std::string_view raw) {
    while (!raw.empty() && std::isspace(static_cast<unsigned char>(raw.front()))) raw.remove_prefix(1);
    while (!raw.empty() && std::isspace(static_cast<unsigned char>(raw.back()))) raw.remove_suffix(1);
    if (raw.empty()) return std::nullopt;

    Url url;

    auto schemeEnd = raw.find("://");
    if (schemeEnd == std::string_view::npos) {
        return std::nullopt;
    }

    std::string schemeStr = toLowerCopy(raw.substr(0, schemeEnd));
    if (schemeStr == "http") {
        url.scheme = Scheme::HTTP;
        url.port = 80;
    } else if (schemeStr == "https") {
        url.scheme = Scheme::HTTPS;
        url.port = 443;
    } else {
        return std::nullopt;
    }

    std::string_view rest = raw.substr(schemeEnd + 3);

    auto hashPos = rest.find('#');
    if (hashPos != std::string_view::npos) {
        url.fragment = std::string(rest.substr(hashPos + 1));
        rest = rest.substr(0, hashPos);
    }

    size_t authEnd = rest.find_first_of("/?");
    std::string_view authority = (authEnd == std::string_view::npos) ? rest : rest.substr(0, authEnd);
    std::string_view pathAndQuery = (authEnd == std::string_view::npos) ? std::string_view{} : rest.substr(authEnd);

    if (authority.empty()) {
        return std::nullopt;
    }

    auto atPos = authority.rfind('@');
    if (atPos != std::string_view::npos) {
        url.userInfo = std::string(authority.substr(0, atPos));
        authority = authority.substr(atPos + 1);
    }

    if (authority.empty()) {
        return std::nullopt;
    }

    std::string_view portStr;
    if (authority.front() == '[') {
        auto closeBracket = authority.find(']');
        if (closeBracket == std::string_view::npos) {
            return std::nullopt;
        }
        url.host = std::string(authority.substr(1, closeBracket - 1));
        std::string_view afterBracket = authority.substr(closeBracket + 1);
        if (!afterBracket.empty()) {
            if (afterBracket.front() != ':') return std::nullopt;
            portStr = afterBracket.substr(1);
        }
    } else {
        auto colonPos = authority.rfind(':');
        if (colonPos != std::string_view::npos) {
            url.host = std::string(authority.substr(0, colonPos));
            portStr = authority.substr(colonPos + 1);
        } else {
            url.host = std::string(authority);
        }
    }

    if (url.host.empty()) {
        return std::nullopt;
    }

    if (!portStr.empty()) {
        uint32_t parsedPort = 0;
        for (char c : portStr) {
            if (!std::isdigit(static_cast<unsigned char>(c))) return std::nullopt;
            parsedPort = parsedPort * 10 + static_cast<uint32_t>(c - '0');
            if (parsedPort > 65535) return std::nullopt;
        }
        if (parsedPort == 0) return std::nullopt;
        url.port = static_cast<uint16_t>(parsedPort);
    }

    if (pathAndQuery.empty()) {
        url.path = "/";
    } else {
        auto queryPos = pathAndQuery.find('?');
        if (queryPos != std::string_view::npos) {
            std::string_view p = pathAndQuery.substr(0, queryPos);
            url.path = p.empty() ? "/" : std::string(p);
            url.query = std::string(pathAndQuery.substr(queryPos + 1));
        } else {
            url.path = std::string(pathAndQuery);
        }
    }

    return url;
}

std::string urlEncode(std::string_view input) {
    std::string out;
    out.reserve(input.size() * 3 / 2);
    char buf[4];
    for (unsigned char c : input) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            out.push_back(static_cast<char>(c));
        } else {
            std::snprintf(buf, sizeof(buf), "%%%02X", static_cast<unsigned int>(c));
            out.append(buf, 3);
        }
    }
    return out;
}

std::string urlDecode(std::string_view input) {
    std::string out;
    out.reserve(input.size());
    for (size_t i = 0; i < input.size(); ++i) {
        if (input[i] == '%' && i + 2 < input.size()) {
            int hi = hexValue(input[i + 1]);
            int lo = hexValue(input[i + 2]);
            if (hi >= 0 && lo >= 0) {
                out.push_back(static_cast<char>((hi << 4) | lo));
                i += 2;
                continue;
            }
        } else if (input[i] == '+') {
            out.push_back(' ');
            continue;
        }
        out.push_back(input[i]);
    }
    return out;
}

std::string buildQuery(const std::vector<std::pair<std::string, std::string>>& params) {
    std::string out;
    for (size_t i = 0; i < params.size(); ++i) {
        if (i > 0) out.push_back('&');
        out += urlEncode(params[i].first);
        out.push_back('=');
        out += urlEncode(params[i].second);
    }
    return out;
}

} // namespace mininet_b
