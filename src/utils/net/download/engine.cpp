// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "net/download/strategies.hpp"
#include "net/http/client.hpp"
#include "task_state.hpp"

#include <chrono>
#include <mutex>
#include <thread>

namespace mininet_b {

namespace detail {

DownloadResult executeDownload(const std::string& url,
                               TargetMode mode,
                               const std::filesystem::path& destPath,
                               DataCallback streamCb,
                               const DownloadOptions& opts,
                               DownloadTaskState& state) {
    DownloadResult res;
    res.url = url;
    res.finalUrl = url;
    if (mode == TargetMode::File) {
        res.filePath = destPath;
    }

    if (checkCancel(opts, state)) {
        res.cancelled = true;
        res.error = "Descarga cancelada";
        return res;
    }

    {
        std::lock_guard<std::mutex> lock(state.mutex);
        state.startTime = std::chrono::steady_clock::now();
        state.started = true;
    }
    state.state.store(DownloadState::Running, std::memory_order_relaxed);

    RequestOptions baseReq = opts.request;
    baseReq.cancelToken = &state.cancelRequested;

    std::mutex cbMutex;
    std::string effectiveUrl = url;

    bool canTryChunked = opts.enableChunkedParallel &&
                         mode != TargetMode::Stream &&
                         opts.parallelChunks > 1;

    if (canTryChunked) {
        HttpClient client(baseReq);
        Response headResp = client.head(url, &baseReq);
        if (checkCancel(opts, state)) {
            res.cancelled = true;
            res.error = "Descarga cancelada";
            return res;
        }

        if (headResp.ok()) {
            effectiveUrl = headResp.finalUrl;
            auto lenOpt = headResp.contentLength();
            if (lenOpt.has_value() && *lenOpt >= opts.chunkThresholdBytes && headResp.acceptsRanges()) {
                ChunkedAttempt attempt = executeChunkedParallel(
                    effectiveUrl, *lenOpt, mode, destPath, opts, baseReq, state, cbMutex);
                if (!attempt.fallbackToStream) {
                    attempt.result.url = url;
                    return attempt.result;
                }
            }
        }
    }

    DownloadResult streamRes = executeSingleStream(
        effectiveUrl, mode, destPath, std::move(streamCb), opts, baseReq, state, cbMutex);
    streamRes.url = url;
    return streamRes;
}

} // namespace detail

// --- Funciones síncronas ---

DownloadResult downloadToFile(const std::string& url,
                              const std::filesystem::path& destPath,
                              const DownloadOptions& opts) {
    detail::DownloadTaskState state;
    DownloadResult res = detail::executeDownload(url, detail::TargetMode::File, destPath, nullptr, opts, state);
    state.finish(res);
    return res;
}

DownloadResult downloadToMemory(const std::string& url,
                                const DownloadOptions& opts) {
    detail::DownloadTaskState state;
    DownloadResult res = detail::executeDownload(url, detail::TargetMode::Memory, {}, nullptr, opts, state);
    state.finish(res);
    return res;
}

DownloadResult downloadStream(const std::string& url,
                              DataCallback onChunk,
                              const DownloadOptions& opts) {
    detail::DownloadTaskState state;
    DownloadResult res = detail::executeDownload(url, detail::TargetMode::Stream, {}, std::move(onChunk), opts, state);
    state.finish(res);
    return res;
}

// --- Funciones asíncronas ---

DownloadTask downloadToFileAsync(const std::string& url,
                                 const std::filesystem::path& destPath,
                                 const DownloadOptions& opts) {
    auto state = std::make_shared<detail::DownloadTaskState>();
    detail::DownloadTaskState* rawState = state.get();
    state->standaloneThread = std::thread([url, destPath, opts, rawState]() {
        DownloadResult res = detail::executeDownload(
            url, detail::TargetMode::File, destPath, nullptr, opts, *rawState);
        rawState->finish(std::move(res));
    });
    return DownloadTask(std::move(state));
}

DownloadTask downloadToMemoryAsync(const std::string& url,
                                   const DownloadOptions& opts) {
    auto state = std::make_shared<detail::DownloadTaskState>();
    detail::DownloadTaskState* rawState = state.get();
    state->standaloneThread = std::thread([url, opts, rawState]() {
        DownloadResult res = detail::executeDownload(
            url, detail::TargetMode::Memory, {}, nullptr, opts, *rawState);
        rawState->finish(std::move(res));
    });
    return DownloadTask(std::move(state));
}

} // namespace mininet_b
