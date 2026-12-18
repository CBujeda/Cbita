// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "pkg/local_cleaner.hpp"

#include <array>
#include <cstdlib>
#include <sstream>
#include <string_view>
#include <system_error>

#ifndef _WIN32
    #include <fcntl.h>
    #include <limits.h>
    #include <sys/types.h>
    #include <sys/wait.h>
    #include <unistd.h>
#endif

#include "config/completion_setup.hpp"
#include "utils/cliCompletion.hpp"

namespace fs = std::filesystem;

namespace cb::pkg {

namespace {

fs::path normalizePath(const fs::path& p) {
    std::error_code ec;
    fs::path canonical = fs::weakly_canonical(p, ec);
    return ec ? p.lexically_normal() : canonical;
}

bool pathsEqual(const fs::path& a, const fs::path& b) {
    if (a.empty() || b.empty()) {
        return false;
    }
    return normalizePath(a) == normalizePath(b);
}

bool isExecutableFile(const fs::path& p) {
    std::error_code ec;
    if (!fs::is_regular_file(p, ec) || ec) {
        return false;
    }
#ifdef _WIN32
    return true;
#else
    return ::access(p.c_str(), X_OK) == 0;
#endif
}

#ifndef _WIN32
struct CommandOutput {
    bool launched = false;
    int exitCode = -1;
    std::string stdoutText;
};

CommandOutput runCommandCapture(const std::vector<std::string>& argv) {
    CommandOutput out;
    if (argv.empty()) {
        return out;
    }

    int pipefd[2];
    if (::pipe(pipefd) != 0) {
        return out;
    }

    pid_t pid = ::fork();
    if (pid < 0) {
        ::close(pipefd[0]);
        ::close(pipefd[1]);
        return out;
    }

    if (pid == 0) {
        ::close(pipefd[0]);
        ::dup2(pipefd[1], STDOUT_FILENO);
        ::close(pipefd[1]);

        int devNull = ::open("/dev/null", O_WRONLY);
        if (devNull >= 0) {
            ::dup2(devNull, STDERR_FILENO);
            ::close(devNull);
        }

        std::vector<char*> cArgs;
        cArgs.reserve(argv.size() + 1);
        for (const std::string& arg : argv) {
            cArgs.push_back(const_cast<char*>(arg.c_str()));
        }
        cArgs.push_back(nullptr);

        ::execvp(cArgs[0], cArgs.data());
        ::_exit(127);
    }

    ::close(pipefd[1]);
    std::array<char, 512> buf{};
    constexpr std::size_t kMaxBytes = 8192;
    while (out.stdoutText.size() < kMaxBytes) {
        ssize_t n = ::read(pipefd[0], buf.data(), buf.size());
        if (n <= 0) {
            break;
        }
        out.stdoutText.append(buf.data(), static_cast<std::size_t>(n));
    }
    ::close(pipefd[0]);

    int status = 0;
    if (::waitpid(pid, &status, 0) > 0 && WIFEXITED(status)) {
        out.launched = (WEXITSTATUS(status) != 127);
        out.exitCode = WEXITSTATUS(status);
    }
    return out;
}
#endif

fs::path findSystemExecutable(const std::string& appName, const fs::path& localBinDir) {
    const char* pathEnv = std::getenv("PATH");
    if (pathEnv == nullptr || *pathEnv == '\0') {
        return {};
    }

    const fs::path normLocal = normalizePath(localBinDir);
#ifdef _WIN32
    constexpr char kSep = ';';
#else
    constexpr char kSep = ':';
#endif

    std::stringstream ss(pathEnv);
    std::string dir;
    while (std::getline(ss, dir, kSep)) {
        if (dir.empty()) {
            continue;
        }
        fs::path dirPath(dir);
        if (normalizePath(dirPath) == normLocal) {
            continue;
        }
        fs::path candidate = dirPath / appName;
        if (isExecutableFile(candidate)) {
            return candidate;
        }
    }
    return {};
}

std::string detectDebianPackage(const std::string& appName) {
#ifdef _WIN32
    (void)appName;
    return {};
#else
    const std::string pkgName = "cbita-" + appName;
    const CommandOutput res = runCommandCapture(
        {"dpkg-query", "-W", "-f=${Status}", pkgName});
    if (res.launched && res.exitCode == 0 &&
        res.stdoutText.find("install ok installed") != std::string::npos) {
        return pkgName;
    }
    return {};
#endif
}

bool isCbitaBinaryByVersion(const fs::path& systemBin) {
#ifdef _WIN32
    (void)systemBin;
    return false;
#else
    const CommandOutput res = runCommandCapture({systemBin.string(), "--version"});
    return res.launched && res.exitCode == 0 &&
           res.stdoutText.find("Cbita") != std::string::npos;
#endif
}

void refreshExistingCompletions(const fs::path& localBinDir, LocalCleanResult& result) {
    const std::array<Utils::ShellType, 3> shells = {
        Utils::ShellType::Bash,
        Utils::ShellType::Zsh,
        Utils::ShellType::Fish,
    };

    for (Utils::ShellType shell : shells) {
        const fs::path compPath = cb::config::completionFilePath(localBinDir, shell);
        std::error_code ec;
        if (!fs::exists(compPath, ec) || ec) {
            continue;
        }
        auto genRes = cb::config::generateCompletionFile(localBinDir, shell);
        if (genRes.ok) {
            result.refreshedCompletions.push_back(compPath.string());
        }
    }
}

} // namespace

bool isSystemBinDir(const fs::path& binDir) {
#ifdef _WIN32
    (void)binDir;
    return false;
#else
    const fs::path norm = normalizePath(binDir);
    const std::array<std::string_view, 6> protectedDirs = {
        "/bin", "/sbin", "/usr/bin", "/usr/sbin", "/usr/local/bin", "/usr/local/sbin"
    };
    for (std::string_view dir : protectedDirs) {
        if (norm == normalizePath(fs::path(dir))) {
            return true;
        }
    }
    return false;
#endif
}

fs::path currentExecutablePath() {
#ifdef __linux__
    std::array<char, PATH_MAX> buf{};
    ssize_t count = ::readlink("/proc/self/exe", buf.data(), buf.size());
    if (count > 0) {
        return fs::path(std::string(buf.data(), static_cast<std::size_t>(count)));
    }
#endif
    return {};
}

std::vector<LocalAppStatus> inspectLocalApps(const fs::path& localBinDir,
                                             const fs::path& selfExe) {
    std::vector<LocalAppStatus> statuses;
    const std::vector<std::string> localApps = cb::config::discoverCbitaExecutables(localBinDir);
    statuses.reserve(localApps.size());

    for (const std::string& appName : localApps) {
        LocalAppStatus st;
        st.name = appName;
        st.localPath = localBinDir / appName;
        st.isSelf = pathsEqual(st.localPath, selfExe);
        st.systemPath = findSystemExecutable(appName, localBinDir);
        st.hasSystemBinary = !st.systemPath.empty();

        if (st.hasSystemBinary) {
            st.packageName = detectDebianPackage(appName);
            if (!st.packageName.empty()) {
                st.isCbitaSystemApp = true;
            } else if (isCbitaBinaryByVersion(st.systemPath)) {
                st.isCbitaSystemApp = true;
                st.packageName = "manual (Cbita)";
            } else {
                st.isCbitaSystemApp = false;
                st.packageName = "externo";
            }
        }

        statuses.push_back(std::move(st));
    }

    return statuses;
}

LocalCleanResult cleanLocalDuplicates(const fs::path& localBinDir,
                                      const std::vector<LocalAppStatus>& apps,
                                      const LocalCleanOptions& opts) {
    LocalCleanResult res;
    if (isSystemBinDir(localBinDir)) {
        res.ok = false;
        res.errorMessage = "Abortado por seguridad: '" + localBinDir.string() +
                           "' es un directorio de binarios del sistema.";
        return res;
    }

    for (const LocalAppStatus& app : apps) {
        if (!app.hasSystemBinary) {
            continue;
        }
        if (app.isSelf) {
            res.skippedSelf.push_back(app.name);
            continue;
        }
        if (!app.isCbitaSystemApp) {
            res.skippedForeign.push_back(app.name);
            continue;
        }

        if (opts.dryRun) {
            res.removedBinaries.push_back(app.localPath.string());
        } else {
            std::error_code ec;
            fs::remove(app.localPath, ec);
            if (ec) {
                res.ok = false;
                res.errorMessage = "No se pudo eliminar '" + app.localPath.string() +
                                   "': " + ec.message();
                continue;
            }
            res.removedBinaries.push_back(app.localPath.string());
        }

        if (opts.withAssets) {
            const fs::path assetsDir = localBinDir / "assets" / app.name;
            std::error_code ec;
            if (fs::exists(assetsDir, ec) && !ec) {
                if (!opts.dryRun) {
                    fs::remove_all(assetsDir, ec);
                    if (ec) {
                        res.ok = false;
                        res.errorMessage = "No se pudo eliminar '" + assetsDir.string() +
                                           "': " + ec.message();
                        continue;
                    }
                }
                res.removedAssets.push_back(assetsDir.string());
            }
        }
    }

    if (!opts.dryRun && !res.removedBinaries.empty()) {
        refreshExistingCompletions(localBinDir, res);
    }

    return res;
}

} // namespace cb::pkg
