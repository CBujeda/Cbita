// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/core/terminal_session.hpp"

#include "cbitui/core/terminal.hpp"

#if defined(__linux__) || defined(__APPLE__)
    #include <termios.h>
    #include <unistd.h>
#endif

namespace cbitui {

struct TerminalSession::Impl {
#if defined(__linux__) || defined(__APPLE__)
    termios originalSettings{};
#endif
    bool active = false;
    bool alternateScreen = false;
    std::string error;

    void restore() {
        if (!active) {
            return;
        }
#if defined(__linux__) || defined(__APPLE__)
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &originalSettings);
#endif
        Terminal::resetStyle();
        if (alternateScreen) {
            Terminal::exitAlternateScreen();
        }
        Terminal::showCursor();
        active = false;
    }
};

TerminalSession::TerminalSession(bool useAlternateScreen)
    : impl_(std::make_unique<Impl>()) {
    impl_->alternateScreen = useAlternateScreen;

#if defined(__linux__) || defined(__APPLE__)
    if (!isatty(STDIN_FILENO)) {
        impl_->error = "La entrada estándar no está conectada a una terminal.";
        return;
    }
    if (tcgetattr(STDIN_FILENO, &impl_->originalSettings) == -1) {
        impl_->error = "No se pudo obtener la configuración de la terminal.";
        return;
    }

    termios newSettings = impl_->originalSettings;
    newSettings.c_lflag &= ~(ICANON | ECHO);
    newSettings.c_iflag &= ~(IXON | ICRNL);
    newSettings.c_cc[VMIN] = 1;
    newSettings.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &newSettings) == -1) {
        impl_->error = "No se pudo modificar la configuración de la terminal.";
        return;
    }

    impl_->active = true;
    if (impl_->alternateScreen) {
        Terminal::enterAlternateScreen();
    }
    Terminal::hideCursor();
    Terminal::clear();
#else
    impl_->error = "Sistema operativo no soportado por TerminalSession.";
#endif
}

TerminalSession::~TerminalSession() {
    if (impl_) {
        impl_->restore();
    }
}

TerminalSession::TerminalSession(TerminalSession&&) noexcept = default;

TerminalSession& TerminalSession::operator=(TerminalSession&& other) noexcept {
    if (this != &other) {
        if (impl_) {
            impl_->restore();
        }
        impl_ = std::move(other.impl_);
    }
    return *this;
}

bool TerminalSession::isActive() const {
    return impl_ && impl_->active;
}

const std::string& TerminalSession::getError() const {
    static const std::string empty;
    return impl_ ? impl_->error : empty;
}

} // namespace cbitui
