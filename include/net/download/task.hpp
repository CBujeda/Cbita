// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef MININET_B_DOWNLOAD_TASK_HPP
#define MININET_B_DOWNLOAD_TASK_HPP

#include "net/download/types.hpp"

#include <memory>
#include <optional>

namespace mininet_b {

namespace detail {
struct DownloadTaskState;
} // namespace detail

/// Manejador thread-safe de una descarga en segundo plano.
/// Permite consultar progreso en cualquier momento, cancelar o esperar el resultado.
class DownloadTask {
public:
    DownloadTask() = default;
    explicit DownloadTask(std::shared_ptr<detail::DownloadTaskState> state);

    bool valid() const noexcept { return state_ != nullptr; }

    DownloadProgress progress() const;
    DownloadState state() const;
    bool isDone() const;

    void cancel();
    DownloadResult wait();
    std::optional<DownloadResult> tryGetResult() const;

private:
    std::shared_ptr<detail::DownloadTaskState> state_;
};

} // namespace mininet_b

#endif // MININET_B_DOWNLOAD_TASK_HPP
