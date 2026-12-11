// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "task_state.hpp"
#include "net/http/client.hpp"

#include <fstream>

namespace mininet_b::detail {

DownloadResult executeSingleStream(const std::string& effectiveUrl,
                                   TargetMode mode,
                                   const std::filesystem::path& destPath,
                                   DataCallback streamCb,
                                   const DownloadOptions& opts,
                                   const RequestOptions& baseReq,
                                   DownloadTaskState& state,
                                   std::mutex& cbMutex) {
    DownloadResult res;
    res.finalUrl = effectiveUrl;
    if (mode == TargetMode::File) {
        res.filePath = destPath;
    }

    state.totalChunks.store(1, std::memory_order_relaxed);
    state.activeChunks.store(1, std::memory_order_relaxed);
    state.completedChunks.store(0, std::memory_order_relaxed);

    std::ofstream outFile;
    if (mode == TargetMode::File) {
        if (opts.createParentDirs && destPath.has_parent_path()) {
            std::error_code ec;
            std::filesystem::create_directories(destPath.parent_path(), ec);
            if (ec) {
                state.activeChunks.store(0, std::memory_order_relaxed);
                res.error = "No se pudo crear el directorio destino: " + ec.message();
                return res;
            }
        }
        outFile.open(destPath, std::ios::binary | std::ios::trunc);
        if (!outFile.is_open()) {
            state.activeChunks.store(0, std::memory_order_relaxed);
            res.error = "No se pudo abrir archivo destino para escritura: " + destPath.string();
            return res;
        }
    }

    std::string sinkErr;
    DataCallback sink = [&](const char* data, size_t size) -> bool {
        if (checkCancel(opts, state)) return false;
        if (mode == TargetMode::File) {
            outFile.write(data, static_cast<std::streamsize>(size));
            if (!outFile.good()) {
                sinkErr = "Error escribiendo en disco";
                return false;
            }
        } else if (mode == TargetMode::Memory) {
            const auto* bytes = reinterpret_cast<const uint8_t*>(data);
            res.data.insert(res.data.end(), bytes, bytes + size);
        } else if (mode == TargetMode::Stream && streamCb) {
            if (!streamCb(data, size)) return false;
        }
        return true;
    };

    ProgressCallback progCb = [&](const TransferProgress& tp) {
        state.downloadedBytes.store(tp.downloadedBytes, std::memory_order_relaxed);
        if (tp.totalBytes > 0) {
            state.totalBytes.store(tp.totalBytes, std::memory_order_relaxed);
        }
        emitProgress(state, opts.onProgress, cbMutex);
    };

    HttpClient client(baseReq);
    Response resp = client.getStream(effectiveUrl, sink, progCb, &baseReq);
    if (outFile.is_open()) {
        outFile.close();
    }

    state.activeChunks.store(0, std::memory_order_relaxed);
    res.statusCode = resp.statusCode;
    res.finalUrl = resp.finalUrl;
    state.statusCode.store(resp.statusCode, std::memory_order_relaxed);

    auto cleanupPartialFile = [&]() {
        if (mode == TargetMode::File) {
            std::error_code ec;
            std::filesystem::remove(destPath, ec);
        }
    };

    if (checkCancel(opts, state)) {
        cleanupPartialFile();
        res.cancelled = true;
        res.error = "Descarga cancelada";
        return res;
    }

    if (!sinkErr.empty()) {
        cleanupPartialFile();
        res.error = sinkErr;
        return res;
    }

    if (!resp.ok()) {
        cleanupPartialFile();
        res.error = !resp.error.empty()
                        ? resp.error
                        : ("Error HTTP " + std::to_string(resp.statusCode) + " " + resp.statusText);
        return res;
    }

    res.success = true;
    res.totalBytes = state.downloadedBytes.load(std::memory_order_relaxed);
    if (state.totalBytes.load(std::memory_order_relaxed) == 0) {
        state.totalBytes.store(res.totalBytes, std::memory_order_relaxed);
    }
    state.completedChunks.store(1, std::memory_order_relaxed);
    emitProgress(state, opts.onProgress, cbMutex);
    return res;
}

} // namespace mininet_b::detail
