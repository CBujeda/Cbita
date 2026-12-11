// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "net/http/client.hpp"
#include "transport.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <sstream>
#include <vector>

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

std::string trimCopy(std::string_view sv) {
    while (!sv.empty() && (sv.front() == ' ' || sv.front() == '\t' || sv.front() == '\r' || sv.front() == '\n')) {
        sv.remove_prefix(1);
    }
    while (!sv.empty() && (sv.back() == ' ' || sv.back() == '\t' || sv.back() == '\r' || sv.back() == '\n')) {
        sv.remove_suffix(1);
    }
    return std::string(sv);
}

bool parseStatusLine(const std::string& line, int& statusCode, std::string& statusText) {
    auto sp1 = line.find(' ');
    if (sp1 == std::string::npos) return false;
    std::string_view proto(line.data(), sp1);
    if (proto.rfind("HTTP/", 0) != 0) return false;

    size_t codeStart = sp1 + 1;
    while (codeStart < line.size() && line[codeStart] == ' ') ++codeStart;
    if (codeStart + 3 > line.size()) return false;

    int code = 0;
    for (size_t i = 0; i < 3; ++i) {
        char c = line[codeStart + i];
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
        code = code * 10 + (c - '0');
    }
    statusCode = code;

    size_t textStart = codeStart + 3;
    while (textStart < line.size() && line[textStart] == ' ') ++textStart;
    statusText = (textStart < line.size()) ? line.substr(textStart) : "";
    return true;
}

} // namespace

// --- Method ---

std::string methodToString(Method method) {
    switch (method) {
        case Method::GET:     return "GET";
        case Method::POST:    return "POST";
        case Method::HEAD:    return "HEAD";
        case Method::PUT:     return "PUT";
        case Method::DELETE:  return "DELETE";
        case Method::PATCH:   return "PATCH";
        case Method::OPTIONS: return "OPTIONS";
    }
    return "GET";
}

// --- TransferProgress ---

double TransferProgress::percentage() const noexcept {
    if (totalBytes == 0) return -1.0;
    double pct = (static_cast<double>(downloadedBytes) * 100.0) / static_cast<double>(totalBytes);
    return std::min(100.0, std::max(0.0, pct));
}

// --- Response ---

bool Response::isRedirect() const noexcept {
    return statusCode == 301 || statusCode == 302 || statusCode == 303 ||
           statusCode == 307 || statusCode == 308;
}

std::optional<uint64_t> Response::contentLength() const {
    auto val = headers.get("Content-Length");
    if (!val.has_value()) return std::nullopt;
    try {
        size_t pos = 0;
        std::string trimmed = trimCopy(*val);
        if (trimmed.empty()) return std::nullopt;
        uint64_t len = std::stoull(trimmed, &pos);
        if (pos != trimmed.size()) return std::nullopt;
        return len;
    } catch (...) {
        return std::nullopt;
    }
}

bool Response::acceptsRanges() const {
    auto val = headers.get("Accept-Ranges");
    if (!val.has_value()) return false;
    return toLowerCopy(trimCopy(*val)).find("bytes") != std::string::npos;
}

std::vector<uint8_t> Response::bodyBytes() const {
    return std::vector<uint8_t>(body.begin(), body.end());
}

// --- HttpClient ---

HttpClient::HttpClient(RequestOptions defaultOptions)
    : defaultOptions_(std::move(defaultOptions)) {}

void HttpClient::setDefaultOptions(RequestOptions opts) {
    defaultOptions_ = std::move(opts);
}

Response HttpClient::request(Method method,
                             const std::string& rawUrl,
                             const std::string& body,
                             const RequestOptions* optsPtr,
                             DataCallback onChunk,
                             ProgressCallback onProgress) const {
    RequestOptions opts = (optsPtr != nullptr) ? *optsPtr : defaultOptions_;
    Method currentMethod = method;
    std::string currentBody = body;

    auto parsedOpt = Url::parse(rawUrl);
    if (!parsedOpt.has_value()) {
        Response resp;
        resp.finalUrl = rawUrl;
        resp.error = "URL invalida: " + rawUrl;
        return resp;
    }

    Url currentUrl = *parsedOpt;
    int redirectsLeft = opts.followRedirects ? std::max(0, opts.maxRedirects) : 0;

    while (true) {
        Response resp;
        resp.finalUrl = currentUrl.toString();

        if (detail::isCancelled(opts.cancelToken)) {
            resp.error = "Operacion cancelada";
            return resp;
        }

        detail::SocketTransport transport;
        if (!transport.connectTo(currentUrl, opts, resp.error)) {
            return resp;
        }

        std::ostringstream req;
        req << methodToString(currentMethod) << ' ' << currentUrl.requestTarget() << " HTTP/1.1\r\n";

        Headers sendHeaders = opts.headers;
        if (!sendHeaders.has("Host")) sendHeaders.set("Host", currentUrl.hostHeader());
        if (!sendHeaders.has("User-Agent") && !opts.userAgent.empty()) sendHeaders.set("User-Agent", opts.userAgent);
        if (!sendHeaders.has("Accept")) sendHeaders.set("Accept", "*/*");
        if (!sendHeaders.has("Connection")) sendHeaders.set("Connection", "close");
        if (!currentBody.empty() && !sendHeaders.has("Content-Length")) {
            sendHeaders.set("Content-Length", std::to_string(currentBody.size()));
        }

        for (const auto& [k, v] : sendHeaders.entries()) {
            req << k << ": " << v << "\r\n";
        }
        req << "\r\n";

        std::string headerStr = req.str();
        if (!transport.writeAll(headerStr.data(), headerStr.size(), opts.readTimeoutMs, opts.cancelToken, resp.error)) {
            return resp;
        }
        if (!currentBody.empty()) {
            if (!transport.writeAll(currentBody.data(), currentBody.size(), opts.readTimeoutMs, opts.cancelToken, resp.error)) {
                return resp;
            }
        }

        detail::BufferedReader reader(transport, opts.readTimeoutMs, opts.cancelToken);
        std::string statusLine;
        if (!reader.readLine(statusLine, resp.error)) return resp;
        if (!parseStatusLine(statusLine, resp.statusCode, resp.statusText)) {
            resp.error = "Linea de estado HTTP invalida: " + statusLine;
            return resp;
        }

        while (true) {
            std::string headerLine;
            if (!reader.readLine(headerLine, resp.error)) return resp;
            if (headerLine.empty()) break;

            auto colon = headerLine.find(':');
            if (colon != std::string::npos) {
                std::string key = trimCopy(std::string_view(headerLine.data(), colon));
                std::string val = trimCopy(std::string_view(headerLine.data() + colon + 1, headerLine.size() - colon - 1));
                resp.headers.add(std::move(key), std::move(val));
            }
        }

        if (resp.isRedirect() && redirectsLeft > 0) {
            auto loc = resp.headers.get("Location");
            if (loc.has_value() && !loc->empty()) {
                auto nextUrl = currentUrl.resolve(*loc);
                if (!nextUrl.has_value()) {
                    resp.error = "Cabecera Location invalida: " + *loc;
                    return resp;
                }
                if (nextUrl->host != currentUrl.host || nextUrl->port != currentUrl.port || nextUrl->scheme != currentUrl.scheme) {
                    opts.headers.remove("Authorization");
                }
                if (resp.statusCode == 303 ||
                    ((resp.statusCode == 301 || resp.statusCode == 302) && currentMethod == Method::POST)) {
                    currentMethod = Method::GET;
                    currentBody.clear();
                    opts.headers.remove("Content-Type");
                    opts.headers.remove("Content-Length");
                }
                currentUrl = *nextUrl;
                --redirectsLeft;
                continue;
            }
        }

        bool hasNoBody = (currentMethod == Method::HEAD) ||
                         (resp.statusCode >= 100 && resp.statusCode < 200) ||
                         (resp.statusCode == 204) ||
                         (resp.statusCode == 304);
        if (hasNoBody) return resp;

        auto totalLenOpt = resp.contentLength();
        uint64_t totalLen = totalLenOpt.value_or(0);
        uint64_t downloaded = 0;
        auto startTime = std::chrono::steady_clock::now();

        auto emitData = [&](const char* data, size_t size) -> bool {
            if (size == 0) return true;
            if (onChunk) {
                if (!onChunk(data, size)) return false;
            } else {
                resp.body.append(data, size);
            }
            downloaded += size;
            if (onProgress) {
                double elapsedSec = std::chrono::duration<double>(std::chrono::steady_clock::now() - startTime).count();
                TransferProgress prog;
                prog.downloadedBytes = downloaded;
                prog.totalBytes = totalLen;
                prog.speedBytesPerSec = (elapsedSec > 0.001) ? (static_cast<double>(downloaded) / elapsedSec) : 0.0;
                onProgress(prog);
            }
            return true;
        };

        auto teOpt = resp.headers.get("Transfer-Encoding");
        bool isChunked = teOpt.has_value() && toLowerCopy(*teOpt).find("chunked") != std::string::npos;

        if (isChunked) {
            while (true) {
                std::string sizeLine;
                if (!reader.readLine(sizeLine, resp.error)) return resp;
                auto semi = sizeLine.find(';');
                if (semi != std::string::npos) sizeLine = sizeLine.substr(0, semi);
                sizeLine = trimCopy(sizeLine);
                if (sizeLine.empty()) continue;

                size_t chunkLen = 0;
                try {
                    chunkLen = std::stoull(sizeLine, nullptr, 16);
                } catch (...) {
                    resp.error = "Tamano de chunk invalido: " + sizeLine;
                    return resp;
                }

                if (chunkLen == 0) {
                    std::string trailer;
                    while (reader.readLine(trailer, resp.error) && !trailer.empty()) {}
                    resp.error.clear();
                    break;
                }

                if (!reader.readExact(chunkLen, emitData, resp.error)) return resp;

                std::string crlf;
                if (!reader.readLine(crlf, resp.error)) return resp;
            }
        } else if (totalLenOpt.has_value()) {
            if (totalLen > 0 && !onChunk && totalLen <= 64 * 1024 * 1024) {
                resp.body.reserve(static_cast<size_t>(totalLen));
            }
            if (!reader.readExact(static_cast<size_t>(totalLen), emitData, resp.error)) return resp;
        } else {
            size_t bufSize = std::max<size_t>(4096, opts.readBufferSize);
            std::vector<char> buf(bufSize);
            while (true) {
                ssize_t n = reader.readBytes(buf.data(), buf.size(), resp.error);
                if (n < 0) return resp;
                if (n == 0) break;
                if (!emitData(buf.data(), static_cast<size_t>(n))) {
                    resp.error = "Transferencia cancelada por el usuario";
                    return resp;
                }
            }
        }

        return resp;
    }
}

Response HttpClient::get(const std::string& url, const RequestOptions* opts) const {
    return request(Method::GET, url, "", opts, nullptr, nullptr);
}

Response HttpClient::head(const std::string& url, const RequestOptions* opts) const {
    return request(Method::HEAD, url, "", opts, nullptr, nullptr);
}

Response HttpClient::post(const std::string& url,
                          const std::string& body,
                          const std::string& contentType,
                          const RequestOptions* opts) const {
    RequestOptions effective = (opts != nullptr) ? *opts : defaultOptions_;
    if (!contentType.empty() && !effective.headers.has("Content-Type")) {
        effective.headers.set("Content-Type", contentType);
    }
    return request(Method::POST, url, body, &effective, nullptr, nullptr);
}

Response HttpClient::put(const std::string& url,
                         const std::string& body,
                         const std::string& contentType,
                         const RequestOptions* opts) const {
    RequestOptions effective = (opts != nullptr) ? *opts : defaultOptions_;
    if (!contentType.empty() && !effective.headers.has("Content-Type")) {
        effective.headers.set("Content-Type", contentType);
    }
    return request(Method::PUT, url, body, &effective, nullptr, nullptr);
}

Response HttpClient::del(const std::string& url, const RequestOptions* opts) const {
    return request(Method::DELETE, url, "", opts, nullptr, nullptr);
}

Response HttpClient::getStream(const std::string& url,
                               DataCallback onChunk,
                               ProgressCallback onProgress,
                               const RequestOptions* opts) const {
    return request(Method::GET, url, "", opts, std::move(onChunk), std::move(onProgress));
}

// --- Funciones rápidas ---

Response fetch(const std::string& url, const RequestOptions& opts) {
    HttpClient client(opts);
    return client.get(url);
}

std::optional<std::string> fetchText(const std::string& url, const RequestOptions& opts) {
    Response r = fetch(url, opts);
    if (!r.ok()) return std::nullopt;
    return std::move(r.body);
}

std::optional<std::vector<uint8_t>> fetchBytes(const std::string& url, const RequestOptions& opts) {
    Response r = fetch(url, opts);
    if (!r.ok()) return std::nullopt;
    return r.bodyBytes();
}

Response head(const std::string& url, const RequestOptions& opts) {
    HttpClient client(opts);
    return client.head(url);
}

Response post(const std::string& url,
              const std::string& body,
              const std::string& contentType,
              const RequestOptions& opts) {
    HttpClient client(opts);
    return client.post(url, body, contentType);
}

} // namespace mininet_b
