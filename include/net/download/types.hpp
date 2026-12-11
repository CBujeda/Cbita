// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef MININET_B_DOWNLOAD_TYPES_HPP
#define MININET_B_DOWNLOAD_TYPES_HPP

#include "net/http/types.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace mininet_b {

enum class DownloadState {
    Pending = 0,
    Running = 1,
    Completed = 2,
    Failed = 3,
    Cancelled = 4
};

std::string downloadStateToString(DownloadState state);

/// Instantánea thread-safe del progreso de una descarga (individual o agregada).
struct DownloadProgress {
    uint64_t      downloadedBytes = 0;
    uint64_t      totalBytes = 0; // 0 si se desconoce el tamaño total
    double        speedBytesPerSec = 0.0;
    size_t        activeChunks = 0;
    size_t        completedChunks = 0;
    size_t        totalChunks = 0;
    DownloadState state = DownloadState::Pending;
    int           statusCode = 0;
    std::string   error;

    /// Porcentaje [0.0, 100.0], o -1.0 si totalBytes es desconocido.
    double percentage() const noexcept;

    /// Tiempo restante estimado en segundos, o -1.0 si no se puede calcular.
    double etaSeconds() const noexcept;
};

using DownloadProgressCallback = std::function<void(const DownloadProgress& progress)>;

struct DownloadOptions {
    RequestOptions           request;
    /// Si es true y el servidor soporta Range, archivos grandes se descargan en paralelo por trozos.
    bool                     enableChunkedParallel = true;
    /// Umbral mínimo (en bytes) para activar la descarga dividida por trozos (por defecto 2 MiB).
    uint64_t                 chunkThresholdBytes = 2 * 1024 * 1024;
    /// Número máximo de trozos paralelos para un mismo archivo grande.
    size_t                   parallelChunks = 4;
    /// Tamaño fijo de cada trozo en bytes (0 = calcular automáticamente según parallelChunks).
    uint64_t                 chunkSizeBytes = 0;
    /// Crea directorios padre automáticamente al descargar a disco.
    bool                     createParentDirs = true;
    /// Callback opcional invocado cuando se actualiza el progreso.
    DownloadProgressCallback onProgress;
};

struct DownloadResult {
    bool                  success = false;
    bool                  cancelled = false;
    int                   statusCode = 0;
    std::string           url;
    std::string           finalUrl;
    std::filesystem::path filePath;   // Rellenado en descargas a archivo
    std::vector<uint8_t>  data;       // Rellenado en descargas a memoria
    uint64_t              totalBytes = 0;
    std::string           error;

    bool ok() const noexcept { return success && !cancelled && error.empty(); }

    /// Convierte el buffer en memoria a std::string (útil para leer respuestas como variable).
    std::string asString() const;
};

} // namespace mininet_b

#endif // MININET_B_DOWNLOAD_TYPES_HPP
