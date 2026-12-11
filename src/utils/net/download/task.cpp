// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "net/download/task.hpp"
#include "task_state.hpp"

#include <algorithm>

namespace mininet_b {

namespace detail {

DownloadTaskState::~DownloadTaskState() {
    cancelRequested.store(true, std::memory_order_relaxed);
    if (standaloneThread.joinable()) {
        if (standaloneThread.get_id() == std::this_thread::get_id()) {
            standaloneThread.detach();
        } else {
            standaloneThread.join();
        }
    }
}

DownloadProgress DownloadTaskState::snapshot() {
    DownloadProgress p;
    p.downloadedBytes = downloadedBytes.load(std::memory_order_relaxed);
    p.totalBytes = totalBytes.load(std::memory_order_relaxed);
    p.activeChunks = activeChunks.load(std::memory_order_relaxed);
    p.completedChunks = completedChunks.load(std::memory_order_relaxed);
    p.totalChunks = totalChunks.load(std::memory_order_relaxed);
    p.statusCode = statusCode.load(std::memory_order_relaxed);
    p.state = state.load(std::memory_order_relaxed);

    std::lock_guard<std::mutex> lock(mutex);
    p.error = error;
    if (started) {
        double elapsed = std::chrono::duration<double>(
            std::chrono::steady_clock::now() - startTime).count();
        if (elapsed > 0.001) {
            p.speedBytesPerSec = static_cast<double>(p.downloadedBytes) / elapsed;
        }
    }
    return p;
}

void DownloadTaskState::finish(DownloadResult res) {
    {
        std::lock_guard<std::mutex> lock(mutex);
        error = res.error;
        statusCode.store(res.statusCode, std::memory_order_relaxed);
        if (res.cancelled) {
            state.store(DownloadState::Cancelled, std::memory_order_relaxed);
        } else if (res.ok()) {
            state.store(DownloadState::Completed, std::memory_order_relaxed);
        } else {
            state.store(DownloadState::Failed, std::memory_order_relaxed);
        }
        result = std::move(res);
    }
    cv.notify_all();
}

bool checkCancel(const DownloadOptions& opts, DownloadTaskState& state) {
    if (state.cancelRequested.load(std::memory_order_relaxed)) {
        return true;
    }
    if (opts.request.cancelToken != nullptr &&
        opts.request.cancelToken->load(std::memory_order_relaxed)) {
        state.cancelRequested.store(true, std::memory_order_relaxed);
        return true;
    }
    return false;
}

void emitProgress(DownloadTaskState& state,
                  const DownloadProgressCallback& cb,
                  std::mutex& cbMutex) {
    if (!cb) return;
    DownloadProgress snap = state.snapshot();
    std::lock_guard<std::mutex> lock(cbMutex);
    cb(snap);
}

} // namespace detail

// --- DownloadState ---

std::string downloadStateToString(DownloadState state) {
    switch (state) {
        case DownloadState::Pending:   return "Pending";
        case DownloadState::Running:   return "Running";
        case DownloadState::Completed: return "Completed";
        case DownloadState::Failed:    return "Failed";
        case DownloadState::Cancelled: return "Cancelled";
    }
    return "Unknown";
}

// --- DownloadProgress ---

double DownloadProgress::percentage() const noexcept {
    if (totalBytes == 0) return -1.0;
    double pct = (static_cast<double>(downloadedBytes) * 100.0) / static_cast<double>(totalBytes);
    return std::min(100.0, std::max(0.0, pct));
}

double DownloadProgress::etaSeconds() const noexcept {
    if (totalBytes == 0 || downloadedBytes >= totalBytes || speedBytesPerSec <= 1.0) {
        return -1.0;
    }
    return static_cast<double>(totalBytes - downloadedBytes) / speedBytesPerSec;
}

// --- DownloadResult ---

std::string DownloadResult::asString() const {
    return std::string(data.begin(), data.end());
}

// --- DownloadTask ---

DownloadTask::DownloadTask(std::shared_ptr<detail::DownloadTaskState> state)
    : state_(std::move(state)) {}

DownloadProgress DownloadTask::progress() const {
    if (!state_) return {};
    return state_->snapshot();
}

DownloadState DownloadTask::state() const {
    if (!state_) return DownloadState::Failed;
    return state_->state.load(std::memory_order_relaxed);
}

bool DownloadTask::isDone() const {
    DownloadState s = state();
    return s == DownloadState::Completed || s == DownloadState::Failed || s == DownloadState::Cancelled;
}

void DownloadTask::cancel() {
    if (state_) {
        state_->cancelRequested.store(true, std::memory_order_relaxed);
    }
}

DownloadResult DownloadTask::wait() {
    if (!state_) {
        DownloadResult r;
        r.error = "Tarea de descarga invalida";
        return r;
    }
    std::unique_lock<std::mutex> lock(state_->mutex);
    state_->cv.wait(lock, [&]() { return state_->result.has_value(); });
    return *state_->result;
}

std::optional<DownloadResult> DownloadTask::tryGetResult() const {
    if (!state_) return std::nullopt;
    std::lock_guard<std::mutex> lock(state_->mutex);
    return state_->result;
}

} // namespace mininet_b
