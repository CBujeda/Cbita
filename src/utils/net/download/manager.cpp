// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "net/download/manager.hpp"
#include "task_state.hpp"

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <queue>
#include <thread>
#include <unordered_map>

namespace mininet_b {

struct DownloadManager::Impl {
    struct Job {
        DownloadId                                 id = 0;
        std::string                                url;
        detail::TargetMode                         mode = detail::TargetMode::Memory;
        std::filesystem::path                      destPath;
        DataCallback                               streamCb;
        DownloadOptions                            opts;
        std::shared_ptr<detail::DownloadTaskState> state;
    };

    mutable std::mutex                                                         mutex;
    std::condition_variable                                                    cv;
    bool                                                                       stopping = false;
    DownloadId                                                                 nextId = 1;
    std::queue<Job>                                                            queue;
    std::unordered_map<DownloadId, std::shared_ptr<detail::DownloadTaskState>> tasks;
    std::vector<DownloadId>                                                    order;
    std::vector<std::thread>                                                   workers;
    std::atomic<size_t>                                                        active{0};

    explicit Impl(size_t maxConcurrent) {
        size_t count = std::max<size_t>(1, maxConcurrent);
        workers.reserve(count);
        for (size_t i = 0; i < count; ++i) {
            workers.emplace_back([this]() { workerLoop(); });
        }
    }

    ~Impl() {
        {
            std::lock_guard<std::mutex> lock(mutex);
            stopping = true;
            for (auto& [id, st] : tasks) {
                st->cancelRequested.store(true, std::memory_order_relaxed);
            }
        }
        cv.notify_all();
        for (auto& w : workers) {
            if (w.joinable()) w.join();
        }
    }

    void workerLoop() {
        while (true) {
            Job job;
            {
                std::unique_lock<std::mutex> lock(mutex);
                cv.wait(lock, [this]() { return stopping || !queue.empty(); });
                if (stopping && queue.empty()) return;
                job = std::move(queue.front());
                queue.pop();
            }

            active.fetch_add(1, std::memory_order_relaxed);
            DownloadResult res = detail::executeDownload(
                job.url, job.mode, job.destPath, std::move(job.streamCb), job.opts, *job.state);
            job.state->finish(std::move(res));
            active.fetch_sub(1, std::memory_order_relaxed);
        }
    }

    DownloadId enqueue(const std::string& url,
                       detail::TargetMode mode,
                       const std::filesystem::path& destPath,
                       DataCallback streamCb,
                       const DownloadOptions& opts) {
        auto state = std::make_shared<detail::DownloadTaskState>();
        DownloadId id = 0;
        {
            std::lock_guard<std::mutex> lock(mutex);
            id = nextId++;
            tasks[id] = state;
            order.push_back(id);
            queue.push(Job{id, url, mode, destPath, std::move(streamCb), opts, state});
        }
        cv.notify_one();
        return id;
    }
};

DownloadManager::DownloadManager(size_t maxConcurrentDownloads)
    : impl_(std::make_unique<Impl>(maxConcurrentDownloads)) {}

DownloadManager::~DownloadManager() = default;

DownloadManager::DownloadId DownloadManager::enqueueToFile(const std::string& url,
                                                           const std::filesystem::path& destPath,
                                                           const DownloadOptions& opts) {
    return impl_->enqueue(url, detail::TargetMode::File, destPath, nullptr, opts);
}

DownloadManager::DownloadId DownloadManager::enqueueToMemory(const std::string& url,
                                                             const DownloadOptions& opts) {
    return impl_->enqueue(url, detail::TargetMode::Memory, {}, nullptr, opts);
}

DownloadManager::DownloadId DownloadManager::enqueueStream(const std::string& url,
                                                           DataCallback onChunk,
                                                           const DownloadOptions& opts) {
    return impl_->enqueue(url, detail::TargetMode::Stream, {}, std::move(onChunk), opts);
}

DownloadProgress DownloadManager::getProgress(DownloadId id) const {
    std::shared_ptr<detail::DownloadTaskState> st;
    {
        std::lock_guard<std::mutex> lock(impl_->mutex);
        auto it = impl_->tasks.find(id);
        if (it != impl_->tasks.end()) st = it->second;
    }
    return st ? st->snapshot() : DownloadProgress{};
}

std::vector<std::pair<DownloadManager::DownloadId, DownloadProgress>> DownloadManager::getAllProgress() const {
    std::vector<std::pair<DownloadId, std::shared_ptr<detail::DownloadTaskState>>> snap;
    {
        std::lock_guard<std::mutex> lock(impl_->mutex);
        snap.reserve(impl_->order.size());
        for (DownloadId id : impl_->order) {
            auto it = impl_->tasks.find(id);
            if (it != impl_->tasks.end()) {
                snap.emplace_back(id, it->second);
            }
        }
    }
    std::vector<std::pair<DownloadId, DownloadProgress>> out;
    out.reserve(snap.size());
    for (const auto& [id, st] : snap) {
        out.emplace_back(id, st->snapshot());
    }
    return out;
}

DownloadProgress DownloadManager::getAggregateProgress() const {
    auto all = getAllProgress();
    DownloadProgress agg;
    bool anyRunning = false;
    bool anyPending = false;
    bool anyFailed = false;
    bool anyCancelled = false;

    for (const auto& [id, p] : all) {
        agg.downloadedBytes += p.downloadedBytes;
        agg.totalBytes += p.totalBytes;
        agg.speedBytesPerSec += (p.state == DownloadState::Running) ? p.speedBytesPerSec : 0.0;
        agg.activeChunks += p.activeChunks;
        agg.completedChunks += p.completedChunks;
        agg.totalChunks += p.totalChunks;

        switch (p.state) {
            case DownloadState::Running:   anyRunning = true; break;
            case DownloadState::Pending:   anyPending = true; break;
            case DownloadState::Failed:    anyFailed = true; break;
            case DownloadState::Cancelled: anyCancelled = true; break;
            case DownloadState::Completed: break;
        }
    }

    if (all.empty()) {
        agg.state = DownloadState::Completed;
    } else if (anyRunning) {
        agg.state = DownloadState::Running;
    } else if (anyPending) {
        agg.state = DownloadState::Pending;
    } else if (anyFailed) {
        agg.state = DownloadState::Failed;
    } else if (anyCancelled) {
        agg.state = DownloadState::Cancelled;
    } else {
        agg.state = DownloadState::Completed;
    }

    return agg;
}

DownloadTask DownloadManager::getTask(DownloadId id) const {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    auto it = impl_->tasks.find(id);
    if (it == impl_->tasks.end()) return DownloadTask{};
    return DownloadTask(it->second);
}

void DownloadManager::cancel(DownloadId id) {
    DownloadTask t = getTask(id);
    if (t.valid()) t.cancel();
}

void DownloadManager::cancelAll() {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    for (auto& [id, st] : impl_->tasks) {
        st->cancelRequested.store(true, std::memory_order_relaxed);
    }
}

DownloadResult DownloadManager::waitFor(DownloadId id) {
    DownloadTask t = getTask(id);
    if (!t.valid()) {
        DownloadResult r;
        r.error = "DownloadId no encontrado";
        return r;
    }
    return t.wait();
}

std::vector<DownloadResult> DownloadManager::waitAll() {
    std::vector<DownloadTask> allTasks;
    {
        std::lock_guard<std::mutex> lock(impl_->mutex);
        allTasks.reserve(impl_->order.size());
        for (DownloadId id : impl_->order) {
            auto it = impl_->tasks.find(id);
            if (it != impl_->tasks.end()) {
                allTasks.emplace_back(it->second);
            }
        }
    }
    std::vector<DownloadResult> results;
    results.reserve(allTasks.size());
    for (auto& task : allTasks) {
        results.push_back(task.wait());
    }
    return results;
}

size_t DownloadManager::activeCount() const {
    return impl_->active.load(std::memory_order_relaxed);
}

size_t DownloadManager::pendingCount() const {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    return impl_->queue.size();
}

size_t DownloadManager::completedCount() const {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    size_t count = 0;
    for (const auto& [id, st] : impl_->tasks) {
        DownloadState s = st->state.load(std::memory_order_relaxed);
        if (s == DownloadState::Completed || s == DownloadState::Failed || s == DownloadState::Cancelled) {
            ++count;
        }
    }
    return count;
}

bool DownloadManager::isIdle() const {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    return impl_->queue.empty() && impl_->active.load(std::memory_order_relaxed) == 0;
}

} // namespace mininet_b
