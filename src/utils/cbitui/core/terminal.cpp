// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/core/terminal.hpp"

#include <iostream>
#include <string>

#if defined(__linux__) || defined(__APPLE__)
    #include <sys/ioctl.h>
    #include <unistd.h>
#endif

namespace cbitui {

void Terminal::clear() {
    std::cout << "\033[2J\033[H";
    std::cout.flush();
}

void Terminal::setCursorPosition(int row, int column) {
    if (row < 1 || column < 1) {
        return;
    }
    std::cout << "\033[" << row << ";" << column << "H";
    std::cout.flush();
}

void Terminal::hideCursor() {
    std::cout << "\033[?25l";
    std::cout.flush();
}

void Terminal::showCursor() {
    std::cout << "\033[?25h";
    std::cout.flush();
}

void Terminal::enterAlternateScreen() {
    std::cout << "\033[?1049h";
    std::cout.flush();
}

void Terminal::exitAlternateScreen() {
    std::cout << "\033[?1049l";
    std::cout.flush();
}

void Terminal::resetStyle() {
    std::cout << "\033[0m";
    std::cout.flush();
}

void Terminal::write(std::string_view text) {
    if (text.empty()) {
        return;
    }
    std::cout.write(text.data(), static_cast<std::streamsize>(text.size()));
    std::cout.flush();
}

void Terminal::flush() {
    std::cout.flush();
}

Size Terminal::getSize() {
#if defined(__linux__) || defined(__APPLE__)
    winsize ws{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0 && ws.ws_row > 0) {
        return {static_cast<int>(ws.ws_col), static_cast<int>(ws.ws_row)};
    }
#endif
    return {80, 24};
}

bool Terminal::isInteractive() {
#if defined(__linux__) || defined(__APPLE__)
    return isatty(STDIN_FILENO) != 0 && isatty(STDOUT_FILENO) != 0;
#else
    return false;
#endif
}

} // namespace cbitui
