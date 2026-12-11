// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "config/rc_manager.hpp"

#include <fstream>
#include <sstream>
#include <system_error>

namespace fs = std::filesystem;

namespace cb::config {

namespace {

bool readAllText(const fs::path& filePath, std::string& out) {
    std::ifstream in(filePath, std::ios::binary);
    if (!in.is_open()) {
        return false;
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return !in.bad();
}

bool atomicWriteWithBackup(const fs::path& targetPath,
                           const std::string& newContent,
                           fs::path& outBackupPath,
                           std::string& outError) {
    std::error_code ec;
    const bool existed = fs::exists(targetPath, ec);
    if (ec) {
        outError = "No se pudo comprobar el archivo: " + ec.message();
        return false;
    }

    if (!targetPath.parent_path().empty()) {
        fs::create_directories(targetPath.parent_path(), ec);
        if (ec) {
            outError = "No se pudo crear el directorio padre: " + ec.message();
            return false;
        }
    }

    fs::perms originalPerms = fs::perms::owner_read | fs::perms::owner_write |
                              fs::perms::group_read | fs::perms::others_read;

    // 1. Creamos copia de seguridad antes de tocar un archivo crítico del sistema
    if (existed) {
        originalPerms = fs::status(targetPath, ec).permissions();
        fs::path backup = targetPath;
        backup += ".cbita.bak";
        fs::copy_file(targetPath, backup, fs::copy_options::overwrite_existing, ec);
        if (ec) {
            outError = "No se pudo crear copia de seguridad (" + backup.string() + "): " + ec.message();
            return false;
        }
        outBackupPath = backup;
    }

    // 2. Escritura atómica en archivo temporal + rename
    fs::path tempPath = targetPath;
    tempPath += ".cbita.tmp";
    {
        std::ofstream out(tempPath, std::ios::binary | std::ios::trunc);
        if (!out.is_open()) {
            outError = "No se pudo abrir archivo temporal para escritura segura.";
            return false;
        }
        out.write(newContent.data(), static_cast<std::streamsize>(newContent.size()));
        out.flush();
        if (!out.good()) {
            out.close();
            fs::remove(tempPath, ec);
            outError = "Error al escribir el contenido temporal; archivo original intacto.";
            return false;
        }
    }

    fs::permissions(tempPath, originalPerms, ec);
    ec.clear();
    fs::rename(tempPath, targetPath, ec);
    if (ec) {
        std::error_code rmEc;
        fs::remove(tempPath, rmEc);
        outError = "No se pudo reemplazar de forma atómica: " + ec.message();
        return false;
    }

    return true;
}

bool stripManagedBlock(const std::string& content,
                       std::string& outStripped,
                       bool& outHadBlock,
                       std::string& outError) {
    outHadBlock = false;
    const std::size_t startPos = content.find(kCbitaBlockStart);
    const std::size_t endPos = content.find(kCbitaBlockEnd);

    if (startPos == std::string::npos && endPos == std::string::npos) {
        outStripped = content;
        return true;
    }
    if (startPos == std::string::npos || endPos == std::string::npos || endPos < startPos) {
        outError = "Marcadores '# >>> Cbita >>>' incompletos; se aborta para proteger el archivo.";
        return false;
    }

    std::size_t cutStart = startPos;
    while (cutStart > 0 && content[cutStart - 1] == '\n') {
        // Conservamos como máximo un salto de línea previo
        if (cutStart >= 2 && content[cutStart - 2] == '\n') {
            --cutStart;
        } else {
            break;
        }
    }

    std::size_t cutEnd = endPos + kCbitaBlockEnd.size();
    if (cutEnd < content.size() && content[cutEnd] == '\r') {
        ++cutEnd;
    }
    if (cutEnd < content.size() && content[cutEnd] == '\n') {
        ++cutEnd;
    }

    outStripped = content.substr(0, cutStart) + content.substr(cutEnd);
    outHadBlock = true;
    return true;
}

bool containsPathOutsideBlock(const std::string& strippedContent,
                              const fs::path& binDir,
                              const fs::path& homeDir) {
    const std::string shellBinPath = formatPathForShell(binDir, homeDir);
    const std::string absBinPath = binDir.generic_string();
    return (strippedContent.find(shellBinPath) != std::string::npos) ||
           (strippedContent.find(absBinPath) != std::string::npos);
}

std::string buildManagedBlock(Utils::ShellType shell,
                              bool includePath,
                              bool includeCompletion,
                              const std::string& shellBinPath,
                              const std::string& shellCompPath) {
    if (!includePath && !includeCompletion) {
        return "";
    }

    std::ostringstream oss;
    oss << kCbitaBlockStart << "\n"
        << "# Configuración gestionada automáticamente por 'cb config'\n";

    if (shell == Utils::ShellType::Fish) {
        if (includePath) {
            oss << "if test -d \"" << shellBinPath << "\"\n"
                << "    fish_add_path \"" << shellBinPath << "\"\n"
                << "end\n";
        }
        if (includeCompletion && !shellCompPath.empty()) {
            oss << "if test -f \"" << shellCompPath << "\"\n"
                << "    source \"" << shellCompPath << "\"\n"
                << "end\n";
        }
    } else {
        if (includePath) {
            oss << "if [ -d \"" << shellBinPath << "\" ]; then\n"
                << "    case \":$PATH:\" in\n"
                << "        *:\"" << shellBinPath << "\":*) ;;\n"
                << "        *) export PATH=\"" << shellBinPath << ":$PATH\" ;;\n"
                << "    esac\n"
                << "fi\n";
        }
        if (includeCompletion && !shellCompPath.empty()) {
            oss << "if [ -f \"" << shellCompPath << "\" ]; then\n"
                << "    source \"" << shellCompPath << "\"\n"
                << "fi\n";
        }
    }

    oss << kCbitaBlockEnd << "\n";
    return oss.str();
}

} // namespace

RcOperationResult applyToRcFile(const RcFileInfo& rc, const RcApplyOptions& opts) {
    RcOperationResult result;

    std::string original;
    std::error_code ec;
    const bool existed = fs::exists(rc.path, ec);
    if (existed && !readAllText(rc.path, original)) {
        result.ok = false;
        result.message = "No se pudo leer " + rc.displayName + " (revisa permisos).";
        return result;
    }

    std::string stripped;
    bool hadBlock = false;
    std::string err;
    if (!stripManagedBlock(original, stripped, hadBlock, err)) {
        result.ok = false;
        result.message = rc.displayName + ": " + err;
        return result;
    }

    const bool manualPathAlreadyExists = containsPathOutsideBlock(stripped, opts.binDir, opts.homeDir);
    const bool writePathLine = opts.addPath && !manualPathAlreadyExists;
    const bool writeCompletionLine = opts.addCompletion && !opts.completionFile.empty();

    const std::string shellBinPath = formatPathForShell(opts.binDir, opts.homeDir);
    const std::string shellCompPath = writeCompletionLine
        ? formatPathForShell(opts.completionFile, opts.homeDir)
        : "";

    const std::string block = buildManagedBlock(
        rc.shell, writePathLine, writeCompletionLine, shellBinPath, shellCompPath);

    std::string updated = stripped;
    if (!block.empty()) {
        if (!updated.empty() && updated.back() != '\n') {
            updated.push_back('\n');
        }
        if (!updated.empty() && updated.size() >= 2 &&
            !(updated[updated.size() - 1] == '\n' && updated[updated.size() - 2] == '\n')) {
            updated.push_back('\n');
        }
        updated += block;
    }

    if (existed && updated == original) {
        result.ok = true;
        result.modified = false;
        result.message = rc.displayName + ": ya estaba actualizado (sin cambios).";
        return result;
    }

    if (!atomicWriteWithBackup(rc.path, updated, result.backupPath, err)) {
        result.ok = false;
        result.message = rc.displayName + ": " + err;
        return result;
    }

    result.ok = true;
    result.modified = true;
    result.message = rc.displayName + ": actualizado de forma segura";
    if (!result.backupPath.empty()) {
        result.message += " (backup: " + result.backupPath.filename().string() + ")";
    }
    return result;
}

RcOperationResult removeFromRcFile(const RcFileInfo& rc) {
    RcOperationResult result;

    std::error_code ec;
    if (!fs::exists(rc.path, ec)) {
        result.ok = true;
        result.modified = false;
        result.message = rc.displayName + ": no existe.";
        return result;
    }

    std::string original;
    if (!readAllText(rc.path, original)) {
        result.ok = false;
        result.message = "No se pudo leer " + rc.displayName + ".";
        return result;
    }

    std::string stripped;
    bool hadBlock = false;
    std::string err;
    if (!stripManagedBlock(original, stripped, hadBlock, err)) {
        result.ok = false;
        result.message = rc.displayName + ": " + err;
        return result;
    }

    if (!hadBlock) {
        result.ok = true;
        result.modified = false;
        result.message = rc.displayName + ": no tenía bloque de Cbita.";
        return result;
    }

    if (!atomicWriteWithBackup(rc.path, stripped, result.backupPath, err)) {
        result.ok = false;
        result.message = rc.displayName + ": " + err;
        return result;
    }

    result.ok = true;
    result.modified = true;
    result.message = rc.displayName + ": bloque de Cbita eliminado con backup.";
    return result;
}

} // namespace cb::config
