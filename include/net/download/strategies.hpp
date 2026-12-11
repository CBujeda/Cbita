// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef MININET_B_DOWNLOAD_STRATEGIES_HPP
#define MININET_B_DOWNLOAD_STRATEGIES_HPP

#include "net/download/task.hpp"
#include "net/download/types.hpp"

#include <filesystem>
#include <string>

namespace mininet_b {

// --- Descargas síncronas ---

/// Descarga una URL a un archivo en disco (usando descarga por trozos en paralelo si aplica).
DownloadResult downloadToFile(const std::string& url,
                              const std::filesystem::path& destPath,
                              const DownloadOptions& opts = {});

/// Descarga una URL a memoria (variable DownloadResult::data / asString()),
/// usando trozos en paralelo si supera chunkThresholdBytes y el servidor soporta Range.
DownloadResult downloadToMemory(const std::string& url,
                                const DownloadOptions& opts = {});

/// Descarga una URL en streaming entregando cada bloque a onChunk conforme llega.
DownloadResult downloadStream(const std::string& url,
                              DataCallback onChunk,
                              const DownloadOptions& opts = {});

// --- Descargas asíncronas (ejecutan en hilo de fondo y permiten consultar progreso) ---

DownloadTask downloadToFileAsync(const std::string& url,
                                 const std::filesystem::path& destPath,
                                 const DownloadOptions& opts = {});

DownloadTask downloadToMemoryAsync(const std::string& url,
                                   const DownloadOptions& opts = {});

} // namespace mininet_b

#endif // MININET_B_DOWNLOAD_STRATEGIES_HPP
