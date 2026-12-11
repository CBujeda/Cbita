// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include <net/mininet_b.hpp>

#include <arpa/inet.h>
#include <atomic>
#include <cassert>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <netinet/in.h>
#include <poll.h>
#include <sstream>
#include <string>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>
#include <vector>

using namespace mininet_b;

namespace {

std::string makeDeterministicPayload(size_t size) {
    std::string data(size, '\0');
    for (size_t i = 0; i < size; ++i) {
        data[i] = static_cast<char>('A' + (i % 26));
    }
    return data;
}

/// Servidor HTTP/1.1 ligero en loopback (127.0.0.1:puerto_efimero) para pruebas locales sin internet.
class LocalTestServer {
public:
    LocalTestServer()
        : largePayload_(makeDeterministicPayload(256 * 1024)) {}

    ~LocalTestServer() { stop(); }

    uint16_t start() {
        listenFd_ = ::socket(AF_INET, SOCK_STREAM, 0);
        assert(listenFd_ >= 0);

        int opt = 1;
        ::setsockopt(listenFd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

        struct sockaddr_in addr {};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = ::htonl(INADDR_LOOPBACK);
        addr.sin_port = 0; // Puerto efímero automático

        assert(::bind(listenFd_, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) == 0);
        assert(::listen(listenFd_, 64) == 0);

        socklen_t len = sizeof(addr);
        assert(::getsockname(listenFd_, reinterpret_cast<struct sockaddr*>(&addr), &len) == 0);
        port_ = ::ntohs(addr.sin_port);

        running_.store(true);
        acceptThread_ = std::thread([this]() { acceptLoop(); });
        return port_;
    }

    void stop() {
        if (!running_.exchange(false)) return;
        if (listenFd_ >= 0) {
            ::shutdown(listenFd_, SHUT_RDWR);
            ::close(listenFd_);
            listenFd_ = -1;
        }
        if (acceptThread_.joinable()) {
            acceptThread_.join();
        }
    }

    std::string baseUrl() const {
        return "http://127.0.0.1:" + std::to_string(port_);
    }

    const std::string& largePayload() const { return largePayload_; }

private:
    static bool sendAll(int fd, const char* data, size_t len) {
        size_t sent = 0;
        while (sent < len) {
            ssize_t n = ::send(fd, data + sent, len - sent, MSG_NOSIGNAL);
            if (n <= 0) return false;
            sent += static_cast<size_t>(n);
        }
        return true;
    }

    void acceptLoop() {
        while (running_.load()) {
            struct pollfd pfd {};
            pfd.fd = listenFd_;
            pfd.events = POLLIN;
            int rc = ::poll(&pfd, 1, 50);
            if (rc <= 0) continue;

            int clientFd = ::accept(listenFd_, nullptr, nullptr);
            if (clientFd < 0) continue;

            std::thread([this, clientFd]() {
                handleClient(clientFd);
                ::close(clientFd);
            }).detach();
        }
    }

    void handleClient(int fd) {
        std::string req;
        char buf[4096];
        size_t headerEnd = std::string::npos;

        while (headerEnd == std::string::npos && req.size() < 65536) {
            ssize_t n = ::recv(fd, buf, sizeof(buf), 0);
            if (n <= 0) return;
            req.append(buf, static_cast<size_t>(n));
            headerEnd = req.find("\r\n\r\n");
        }
        if (headerEnd == std::string::npos) return;

        std::istringstream headerStream(req.substr(0, headerEnd));
        std::string method, path, proto;
        headerStream >> method >> path >> proto;

        std::string line;
        std::getline(headerStream, line); // consumir resto de la primera linea

        size_t contentLength = 0;
        std::string rangeHeader;
        while (std::getline(headerStream, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            auto colon = line.find(':');
            if (colon == std::string::npos) continue;
            std::string k = line.substr(0, colon);
            std::string v = line.substr(colon + 1);
            while (!v.empty() && v.front() == ' ') v.erase(v.begin());
            if (k == "Content-Length" || k == "content-length") {
                contentLength = std::stoull(v);
            } else if (k == "Range" || k == "range") {
                rangeHeader = v;
            }
        }

        std::string body = req.substr(headerEnd + 4);
        while (body.size() < contentLength) {
            ssize_t n = ::recv(fd, buf, sizeof(buf), 0);
            if (n <= 0) break;
            body.append(buf, static_cast<size_t>(n));
        }

        auto sendSimple = [&](int code, const std::string& reason,
                              const std::string& contentType,
                              const std::string& respBody,
                              const std::string& extraHeaders = "") {
            std::ostringstream out;
            out << "HTTP/1.1 " << code << " " << reason << "\r\n"
                << "Content-Type: " << contentType << "\r\n"
                << "Content-Length: " << respBody.size() << "\r\n"
                << "Connection: close\r\n"
                << extraHeaders
                << "\r\n";
            std::string hdr = out.str();
            sendAll(fd, hdr.data(), hdr.size());
            if (method != "HEAD" && !respBody.empty()) {
                sendAll(fd, respBody.data(), respBody.size());
            }
        };

        if (path == "/hello") {
            sendSimple(200, "OK", "text/plain", "Hola desde mininet_b!");
        } else if (path == "/echo") {
            sendSimple(200, "OK", "text/plain", method + ":" + body);
        } else if (path == "/redirect") {
            std::string hdr = "HTTP/1.1 302 Found\r\nLocation: /hello\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
            sendAll(fd, hdr.data(), hdr.size());
        } else if (path == "/chunked") {
            std::string resp =
                "HTTP/1.1 200 OK\r\n"
                "Content-Type: text/plain\r\n"
                "Transfer-Encoding: chunked\r\n"
                "Connection: close\r\n\r\n"
                "5\r\nHola \r\n"
                "6\r\nCbita!\r\n"
                "0\r\n\r\n";
            sendAll(fd, resp.data(), resp.size());
        } else if (path == "/large" || path.rfind("/pkg/", 0) == 0) {
            if (!rangeHeader.empty() && rangeHeader.rfind("bytes=", 0) == 0) {
                std::string spec = rangeHeader.substr(6);
                auto dash = spec.find('-');
                uint64_t start = std::stoull(spec.substr(0, dash));
                uint64_t end = (dash + 1 < spec.size())
                                   ? std::stoull(spec.substr(dash + 1))
                                   : (largePayload_.size() - 1);
                if (end >= largePayload_.size()) end = largePayload_.size() - 1;
                size_t len = static_cast<size_t>(end - start + 1);

                std::ostringstream out;
                out << "HTTP/1.1 206 Partial Content\r\n"
                    << "Content-Type: application/octet-stream\r\n"
                    << "Accept-Ranges: bytes\r\n"
                    << "ETag: \"pkg-v1\"\r\n"
                    << "Content-Range: bytes " << start << "-" << end << "/" << largePayload_.size() << "\r\n"
                    << "Content-Length: " << len << "\r\n"
                    << "Connection: close\r\n\r\n";
                std::string hdr = out.str();
                sendAll(fd, hdr.data(), hdr.size());
                if (method != "HEAD") {
                    sendAll(fd, largePayload_.data() + start, len);
                }
            } else {
                sendSimple(200, "OK", "application/octet-stream", largePayload_,
                           "Accept-Ranges: bytes\r\nETag: \"pkg-v1\"\r\n");
            }
        } else if (path == "/large-noranges") {
            sendSimple(200, "OK", "application/octet-stream", largePayload_, "Accept-Ranges: none\r\n");
        } else if (path == "/slow") {
            std::string hdr =
                "HTTP/1.1 200 OK\r\n"
                "Content-Type: application/octet-stream\r\n"
                "Content-Length: 1048576\r\n"
                "Connection: close\r\n\r\n";
            if (!sendAll(fd, hdr.data(), hdr.size())) return;
            std::string piece(1024, 'X');
            for (int i = 0; i < 1024 && running_.load(); ++i) {
                if (!sendAll(fd, piece.data(), piece.size())) return;
                std::this_thread::sleep_for(std::chrono::milliseconds(15));
            }
        } else {
            sendSimple(404, "Not Found", "text/plain", "Not Found");
        }
    }

    int               listenFd_ = -1;
    uint16_t          port_ = 0;
    std::atomic<bool> running_{false};
    std::thread       acceptThread_;
    std::string       largePayload_;
};

void testUrlParsingAndResolution() {
    auto u1 = Url::parse("https://example.com:8443/api/v1/pkgs?name=cb&ver=1#top");
    assert(u1.has_value());
    assert(u1->scheme == Scheme::HTTPS);
    assert(u1->host == "example.com");
    assert(u1->port == 8443);
    assert(u1->path == "/api/v1/pkgs");
    assert(u1->query == "name=cb&ver=1");
    assert(u1->fragment == "top");
    assert(u1->hasExplicitPort());
    assert(u1->hostHeader() == "example.com:8443");
    assert(u1->requestTarget() == "/api/v1/pkgs?name=cb&ver=1");
    assert(u1->toString() == "https://example.com:8443/api/v1/pkgs?name=cb&ver=1#top");

    auto u2 = Url::parse("http://[::1]:8080/status");
    assert(u2.has_value());
    assert(u2->host == "::1");
    assert(u2->port == 8080);
    assert(u2->hostHeader() == "[::1]:8080");

    auto r1 = u1->resolve("../other?x=2");
    assert(r1.has_value());
    assert(r1->path == "/api/other");
    assert(r1->query == "x=2");

    auto r2 = u1->resolve("/root");
    assert(r2.has_value());
    assert(r2->path == "/root");
    assert(r2->query.empty());

    assert(!Url::parse("ftp://invalid.scheme/file").has_value());
    assert(!Url::parse("not-a-url").has_value());

    std::string encoded = urlEncode("hola mundo/100%");
    assert(encoded == "hola%20mundo%2F100%25");
    assert(urlDecode(encoded) == "hola mundo/100%");
    assert(buildQuery({{"a", "1 2"}, {"b", "x&y"}}) == "a=1%202&b=x%26y");
}

void testHeaders() {
    Headers h;
    h.set("Content-Type", "application/json");
    assert(h.has("content-type"));
    assert(h.get("CONTENT-TYPE") == "application/json");

    h.add("X-Test", "one");
    h.add("x-test", "two");
    auto all = h.getAll("X-TEST");
    assert(all.size() == 2 && all[0] == "one" && all[1] == "two");

    h.remove("x-test");
    assert(!h.has("X-Test"));
}

void testHttpMethodsAndFeatures(const LocalTestServer& server) {
    // GET como variable de texto
    auto text = fetchText(server.baseUrl() + "/hello");
    assert(text.has_value());
    assert(*text == "Hola desde mininet_b!");

    // GET como bytes
    auto bytes = fetchBytes(server.baseUrl() + "/hello");
    assert(bytes.has_value());
    assert(std::string(bytes->begin(), bytes->end()) == "Hola desde mininet_b!");

    // POST / PUT / DELETE / HEAD
    HttpClient client;
    auto postResp = client.post(server.baseUrl() + "/echo", "payload-123", "text/plain");
    assert(postResp.ok());
    assert(postResp.body == "POST:payload-123");

    auto putResp = client.put(server.baseUrl() + "/echo", "updated", "text/plain");
    assert(putResp.ok());
    assert(putResp.body == "PUT:updated");

    auto delResp = client.del(server.baseUrl() + "/echo");
    assert(delResp.ok());
    assert(delResp.body == "DELETE:");

    auto headResp = client.head(server.baseUrl() + "/large");
    assert(headResp.ok());
    assert(headResp.body.empty());
    assert(headResp.contentLength() == server.largePayload().size());
    assert(headResp.acceptsRanges());

    // Redirección 302
    auto redirResp = client.get(server.baseUrl() + "/redirect");
    assert(redirResp.ok());
    assert(redirResp.body == "Hola desde mininet_b!");
    assert(redirResp.finalUrl == server.baseUrl() + "/hello");

    // Transfer-Encoding: chunked
    auto chunkedResp = client.get(server.baseUrl() + "/chunked");
    assert(chunkedResp.ok());
    assert(chunkedResp.body == "Hola Cbita!");

    // Streaming por callback
    std::string streamed;
    size_t callbackCalls = 0;
    auto streamResp = client.getStream(
        server.baseUrl() + "/large",
        [&](const char* data, size_t size) {
            streamed.append(data, size);
            ++callbackCalls;
            return true;
        });
    assert(streamResp.ok());
    assert(callbackCalls > 0);
    assert(streamed == server.largePayload());
}

void testParallelChunkedDownload(const LocalTestServer& server) {
    namespace fs = std::filesystem;
    fs::path tmpFile = fs::temp_directory_path() / "mininet_b_test_large.bin";
    std::error_code ec;
    fs::remove(tmpFile, ec);

    DownloadOptions opts;
    opts.enableChunkedParallel = true;
    opts.chunkThresholdBytes = 32 * 1024; // 32 KiB -> activará 4 trozos paralelos para 256 KiB
    opts.parallelChunks = 4;

    size_t maxObservedTotalChunks = 0;
    opts.onProgress = [&](const DownloadProgress& p) {
        if (p.totalChunks > maxObservedTotalChunks) {
            maxObservedTotalChunks = p.totalChunks;
        }
    };

    // 1. Descarga por trozos en paralelo a archivo
    DownloadResult fileRes = downloadToFile(server.baseUrl() + "/large", tmpFile, opts);
    assert(fileRes.ok());
    assert(fileRes.totalBytes == server.largePayload().size());
    assert(maxObservedTotalChunks == 4);

    std::ifstream in(tmpFile, std::ios::binary);
    std::string fileContent((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    assert(fileContent == server.largePayload());
    fs::remove(tmpFile, ec);

    // 2. Descarga por trozos en paralelo directamente a variable en memoria
    DownloadResult memRes = downloadToMemory(server.baseUrl() + "/large", opts);
    assert(memRes.ok());
    assert(memRes.totalBytes == server.largePayload().size());
    assert(memRes.asString() == server.largePayload());

    // 3. Fallback limpio cuando el servidor NO soporta Range
    DownloadResult noRangeRes = downloadToMemory(server.baseUrl() + "/large-noranges", opts);
    assert(noRangeRes.ok());
    assert(noRangeRes.asString() == server.largePayload());
}

void testDownloadManagerParallelAndProgress(const LocalTestServer& server) {
    namespace fs = std::filesystem;
    fs::path dir = fs::temp_directory_path() / "mininet_b_mgr_test";
    std::error_code ec;
    fs::remove_all(dir, ec);

    DownloadManager manager(3);
    DownloadOptions opts;
    opts.chunkThresholdBytes = 64 * 1024;
    opts.parallelChunks = 4;

    auto id1 = manager.enqueueToFile(server.baseUrl() + "/pkg/a", dir / "pkg_a.bin", opts);
    auto id2 = manager.enqueueToFile(server.baseUrl() + "/pkg/b", dir / "pkg_b.bin", opts);
    auto id3 = manager.enqueueToMemory(server.baseUrl() + "/pkg/c", opts);
    auto id4 = manager.enqueueToMemory(server.baseUrl() + "/hello", opts);

    // Consultar progreso mientras se ejecuta
    auto allProg = manager.getAllProgress();
    assert(allProg.size() == 4);

    auto results = manager.waitAll();
    assert(results.size() == 4);
    for (const auto& r : results) {
        assert(r.ok());
    }

    assert(results[2].asString() == server.largePayload());
    assert(results[3].asString() == "Hola desde mininet_b!");

    auto agg = manager.getAggregateProgress();
    assert(agg.state == DownloadState::Completed);
    assert(agg.downloadedBytes == server.largePayload().size() * 3 + std::string("Hola desde mininet_b!").size());
    assert(agg.percentage() >= 99.9);
    assert(manager.isIdle());
    assert(manager.completedCount() == 4);
    assert(manager.getProgress(id1).state == DownloadState::Completed);
    assert(manager.getProgress(id2).state == DownloadState::Completed);
    assert(manager.getProgress(id3).state == DownloadState::Completed);
    assert(manager.getProgress(id4).state == DownloadState::Completed);

    fs::remove_all(dir, ec);
}

void testDownloadCancellation(const LocalTestServer& server) {
    DownloadOptions opts;
    opts.enableChunkedParallel = false;

    DownloadTask task = downloadToMemoryAsync(server.baseUrl() + "/slow", opts);
    std::this_thread::sleep_for(std::chrono::milliseconds(60));
    task.cancel();

    DownloadResult res = task.wait();
    assert(res.cancelled);
    assert(!res.ok());
    assert(task.state() == DownloadState::Cancelled);
}

void testNetInfo(const LocalTestServer& server, uint16_t port) {
    std::string host = getHostname();
    assert(!host.empty());

    auto ifaces = getLocalInterfaces();
    assert(!ifaces.empty());
    bool foundLoopback = false;
    for (const auto& iface : ifaces) {
        if (iface.isLoopback) {
            foundLoopback = true;
            break;
        }
    }
    assert(foundLoopback);

    auto resolved = resolveHost("127.0.0.1");
    assert(resolved.ok());
    assert(!resolved.ipv4.empty());

    auto ping = pingTcp("127.0.0.1", port, 2000);
    assert(ping.reachable);
    assert(ping.latencyMs >= 0.0);
    assert(checkConnectivity("127.0.0.1", port, 2000));

    auto info = probeUrl(server.baseUrl() + "/large");
    assert(info.ok);
    assert(info.statusCode == 200);
    assert(info.contentLength == server.largePayload().size());
    assert(info.acceptsRanges);
    assert(info.contentType == "application/octet-stream");
    assert(info.etag == "\"pkg-v1\"");
}

} // namespace

int main() {
    LocalTestServer server;
    uint16_t port = server.start();

    testUrlParsingAndResolution();
    testHeaders();
    testHttpMethodsAndFeatures(server);
    testParallelChunkedDownload(server);
    testDownloadManagerParallelAndProgress(server);
    testDownloadCancellation(server);
    testNetInfo(server, port);

    server.stop();
    std::cout << "Todos los tests de mininet_b han pasado correctamente.\n";
    return 0;
}
