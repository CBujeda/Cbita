// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "task_state.hpp"
#include "net/http/client.hpp"

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <mutex>
#include <thread>
#include <unistd.h>
#include <vector>

namespace mininet_b::detail {

namespace {

struct ChunkRange {
    uint64_t start = 0;
    uint64_t end = 0; // inclusivo
};

bool pwriteAll(int fd, const char* data, size_t size, uint64_t offset, std::string& errOut) {
    size_t written = 0;
    while (written < size) {
        ssize_t n = ::pwrite(fd, data + written, size - written, static_cast<off_t>(offset + written));
        if (n < 0) {
            if (errno == EINTR) continue;
            errOut = std::string("Error escribiendo archivo (pwrite): ") + std::strerror(errno);
            return false;
        }
        written += static_cast<size_t>(n);
    }
    return true;
}

std::vector<ChunkRange> splitRanges(uint64_t totalSize, const DownloadOptions& opts) {
    std::vector<ChunkRange> chunks;
    uint64_t chunkSize = opts.chunkSizeBytes;
    if (chunkSize == 0) {
        chunkSize = (totalSize + opts.parallelChunks - 1) / opts.parallelChunks;
    }
    chunkSize = std::max<uint64_t>(chunkSize, 1024);

    for (uint64_t pos = 0; pos < totalSize; pos += chunkSize) {
        uint64_t end = std::min<uint64_t>(totalSize - 1, pos + chunkSize - 1);
        chunks.push_back(ChunkRange{pos, end});
    }
    return chunks;
}

} // namespace

ChunkedAttempt executeChunkedParallel(const std::string& effectiveUrl,
                                      uint64_t totalSize,
                                      TargetMode mode,
                                      const std::filesystem::path& destPath,
                                      const DownloadOptions& opts,
                                      const RequestOptions& baseReq,
                                      DownloadTaskState& state,
                                      std::mutex& cbMutex) {
    ChunkedAttempt attempt;
    attempt.result.finalUrl = effectiveUrl;
    if (mode == TargetMode::File) {
        attempt.result.filePath = destPath;
    }

    auto chunks = splitRanges(totalSize, opts);
    state.totalBytes.store(totalSize, std::memory_order_relaxed);
    state.totalChunks.store(chunks.size(), std::memory_order_relaxed);
    state.completedChunks.store(0, std::memory_order_relaxed);

    int outFd = -1;
    std::vector<uint8_t> memBuffer;

    if (mode == TargetMode::File) {
        if (opts.createParentDirs && destPath.has_parent_path()) {
            std::error_code ec;
            std::filesystem::create_directories(destPath.parent_path(), ec);
            if (ec) {
                attempt.result.error = "No se pudo crear el directorio destino: " + ec.message();
                return attempt;
            }
        }
        outFd = ::open(destPath.c_str(), O_CREAT | O_WRONLY | O_TRUNC, 0644);
        if (outFd < 0) {
            attempt.result.error = std::string("No se pudo abrir archivo destino: ") + std::strerror(errno);
            return attempt;
        }
        if (::ftruncate(outFd, static_cast<off_t>(totalSize)) != 0) {
            attempt.result.error = std::string("No se pudo reservar espacio en disco: ") + std::strerror(errno);
            ::close(outFd);
            return attempt;
        }
    } else if (mode == TargetMode::Memory) {
        try {
            memBuffer.resize(static_cast<size_t>(totalSize));
        } catch (const std::bad_alloc&) {
            attempt.result.error = "Memoria insuficiente para almacenar la descarga";
            return attempt;
        }
    }

    std::atomic<size_t> nextChunk{0};
    std::atomic<bool> anyError{false};
    std::atomic<bool> rangeRejected{false};
    std::mutex errMutex;
    std::string firstError;

    HttpClient client(baseReq);
    size_t workerCount = std::min(opts.parallelChunks, chunks.size());
    std::vector<std::thread> workers;
    workers.reserve(workerCount);

    for (size_t w = 0; w < workerCount; ++w) {
        workers.emplace_back([&]() {
            while (true) {
                if (anyError.load(std::memory_order_relaxed) || checkCancel(opts, state)) {
                    return;
                }
                size_t idx = nextChunk.fetch_add(1, std::memory_order_relaxed);
                if (idx >= chunks.size()) return;

                const ChunkRange range = chunks[idx];
                const uint64_t expectedLen = range.end - range.start + 1;
                uint64_t writeOffset = range.start;
                uint64_t chunkReceived = 0;

                state.activeChunks.fetch_add(1, std::memory_order_relaxed);

                RequestOptions chunkReq = baseReq;
                chunkReq.headers.set("Range", "bytes=" + std::to_string(range.start) + "-" + std::to_string(range.end));

                std::string writeErr;
                DataCallback sink = [&](const char* data, size_t size) -> bool {
                    if (anyError.load(std::memory_order_relaxed) || checkCancel(opts, state)) {
                        return false;
                    }
                    if (chunkReceived + size > expectedLen) {
                        writeErr = "El servidor envio mas bytes de los solicitados en el rango";
                        return false;
                    }
                    if (mode == TargetMode::File) {
                        if (!pwriteAll(outFd, data, size, writeOffset, writeErr)) return false;
                    } else {
                        std::memcpy(memBuffer.data() + writeOffset, data, size);
                    }
                    writeOffset += size;
                    chunkReceived += size;
                    state.downloadedBytes.fetch_add(size, std::memory_order_relaxed);
                    emitProgress(state, opts.onProgress, cbMutex);
                    return true;
                };

                Response r = client.getStream(effectiveUrl, sink, nullptr, &chunkReq);
                state.activeChunks.fetch_sub(1, std::memory_order_relaxed);

                if (checkCancel(opts, state)) return;

                if (!writeErr.empty()) {
                    std::lock_guard<std::mutex> lock(errMutex);
                    if (firstError.empty()) firstError = writeErr;
                    anyError.store(true, std::memory_order_relaxed);
                    return;
                }
                if (!r.error.empty()) {
                    std::lock_guard<std::mutex> lock(errMutex);
                    if (firstError.empty()) firstError = r.error;
                    anyError.store(true, std::memory_order_relaxed);
                    return;
                }
                if (r.statusCode != 206) {
                    rangeRejected.store(true, std::memory_order_relaxed);
                    anyError.store(true, std::memory_order_relaxed);
                    return;
                }
                if (chunkReceived != expectedLen) {
                    std::lock_guard<std::mutex> lock(errMutex);
                    if (firstError.empty()) firstError = "Trozo incompleto recibido del servidor";
                    anyError.store(true, std::memory_order_relaxed);
                    return;
                }

                state.completedChunks.fetch_add(1, std::memory_order_relaxed);
                emitProgress(state, opts.onProgress, cbMutex);
            }
        });
    }

    for (auto& t : workers) {
        if (t.joinable()) t.join();
    }

    if (outFd >= 0) {
        ::close(outFd);
    }

    if (checkCancel(opts, state)) {
        if (mode == TargetMode::File) {
            std::error_code ec;
            std::filesystem::remove(destPath, ec);
        }
        attempt.result.cancelled = true;
        attempt.result.error = "Descarga cancelada";
        return attempt;
    }

    if (!anyError.load(std::memory_order_relaxed)) {
        attempt.result.success = true;
        attempt.result.statusCode = 200;
        attempt.result.totalBytes = totalSize;
        if (mode == TargetMode::Memory) {
            attempt.result.data = std::move(memBuffer);
        }
        state.statusCode.store(200, std::memory_order_relaxed);
        emitProgress(state, opts.onProgress, cbMutex);
        return attempt;
    }

    if (rangeRejected.load(std::memory_order_relaxed)) {
        state.downloadedBytes.store(0, std::memory_order_relaxed);
        state.completedChunks.store(0, std::memory_order_relaxed);
        attempt.fallbackToStream = true;
        return attempt;
    }

    if (mode == TargetMode::File) {
        std::error_code ec;
        std::filesystem::remove(destPath, ec);
    }
    attempt.result.error = firstError.empty() ? "Error descargando trozos en paralelo" : firstError;
    return attempt;
}

} // namespace mininet_b::detail
