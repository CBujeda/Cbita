// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef MININET_B_INTERNAL_DOWNLOAD_TASK_STATE_HPP
#define MININET_B_INTERNAL_DOWNLOAD_TASK_STATE_HPP

#include "net/download/types.hpp"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

namespace mininet_b::detail {

enum class TargetMode {
    File,
    Memory,
    Stream
};

struct DownloadTaskState {
    std::mutex                            mutex;
    std::condition_variable               cv;
    std::atomic<bool>                     cancelRequested{false};
    std::atomic<uint64_t>                 downloadedBytes{0};
    std::atomic<uint64_t>                 totalBytes{0};
    std::atomic<size_t>                   activeChunks{0};
    std::atomic<size_t>                   completedChunks{0};
    std::atomic<size_t>                   totalChunks{0};
    std::atomic<int>                      statusCode{0};
    std::atomic<DownloadState>            state{DownloadState::Pending};
    std::chrono::steady_clock::time_point startTime{};
    bool                                  started = false;
    std::string                           error;
    std::optional<DownloadResult>         result;
    std::thread                           standaloneThread;

    ~DownloadTaskState();

    DownloadProgress snapshot();
    void finish(DownloadResult res);
};

bool checkCancel(const DownloadOptions& opts, DownloadTaskState& state);

void emitProgress(DownloadTaskState& state,
                  const DownloadProgressCallback& cb,
                  std::mutex& cbMutex);

/// Resultado interno de la estrategia paralela por trozos.
struct ChunkedAttempt {
    DownloadResult result;
    bool           fallbackToStream = false;
};

ChunkedAttempt executeChunkedParallel(const std::string& effectiveUrl,
                                      uint64_t totalSize,
                                      TargetMode mode,
                                      const std::filesystem::path& destPath,
                                      const DownloadOptions& opts,
                                      const RequestOptions& baseReq,
                                      DownloadTaskState& state,
                                      std::mutex& cbMutex);

DownloadResult executeSingleStream(const std::string& effectiveUrl,
                                   TargetMode mode,
                                   const std::filesystem::path& destPath,
                                   DataCallback streamCb,
                                   const DownloadOptions& opts,
                                   const RequestOptions& baseReq,
                                   DownloadTaskState& state,
                                   std::mutex& cbMutex);

DownloadResult executeDownload(const std::string& url,
                               TargetMode mode,
                               const std::filesystem::path& destPath,
                               DataCallback streamCb,
                               const DownloadOptions& opts,
                               DownloadTaskState& state);

} // namespace mininet_b::detail

#endif // MININET_B_INTERNAL_DOWNLOAD_TASK_STATE_HPP
