// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef MININET_B_DOWNLOAD_MANAGER_HPP
#define MININET_B_DOWNLOAD_MANAGER_HPP

#include "net/download/task.hpp"
#include "net/download/types.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace mininet_b {

/// Gestor de múltiples descargas paralelas con cola, pool de hilos y consulta de progreso.
class DownloadManager {
public:
    using DownloadId = uint64_t;

    explicit DownloadManager(size_t maxConcurrentDownloads = 4);
    ~DownloadManager();

    DownloadManager(const DownloadManager&) = delete;
    DownloadManager& operator=(const DownloadManager&) = delete;

    DownloadId enqueueToFile(const std::string& url,
                             const std::filesystem::path& destPath,
                             const DownloadOptions& opts = {});

    DownloadId enqueueToMemory(const std::string& url,
                               const DownloadOptions& opts = {});

    DownloadId enqueueStream(const std::string& url,
                             DataCallback onChunk,
                             const DownloadOptions& opts = {});

    /// Consulta el progreso actual de una descarga específica.
    DownloadProgress getProgress(DownloadId id) const;

    /// Consulta el progreso de todas las descargas registradas.
    std::vector<std::pair<DownloadId, DownloadProgress>> getAllProgress() const;

    /// Devuelve un progreso agregado combinando todas las descargas del gestor.
    DownloadProgress getAggregateProgress() const;

    /// Devuelve el manejador DownloadTask asociado a un id.
    DownloadTask getTask(DownloadId id) const;

    void cancel(DownloadId id);
    void cancelAll();

    DownloadResult waitFor(DownloadId id);
    std::vector<DownloadResult> waitAll();

    size_t activeCount() const;
    size_t pendingCount() const;
    size_t completedCount() const;
    bool isIdle() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace mininet_b

#endif // MININET_B_DOWNLOAD_MANAGER_HPP
