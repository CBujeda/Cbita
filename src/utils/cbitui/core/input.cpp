// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/core/input.hpp"

#include <cerrno>
#include <cstdlib>
#include <poll.h>
#include <unistd.h>

namespace cbitui {

namespace {

constexpr int kEscapeTimeoutMs = 25;

std::size_t utf8ExpectedLength(unsigned char lead) {
    if ((lead & 0x80) == 0x00) return 1;
    if ((lead & 0xE0) == 0xC0) return 2;
    if ((lead & 0xF0) == 0xE0) return 3;
    if ((lead & 0xF8) == 0xF0) return 4;
    return 1;
}

} // namespace

KeyEvent Input::readKey() {
    char firstByte = '\0';
    if (!readByte(firstByte)) {
        return makeKey(Key::Unknown);
    }
    return decodeInitialByte(firstByte);
}

bool Input::pollKey(KeyEvent& outEvent, int timeoutMs) {
    char firstByte = '\0';
    if (!readByteWithTimeout(firstByte, timeoutMs)) {
        return false;
    }
    outEvent = decodeInitialByte(firstByte);
    return true;
}

KeyEvent Input::decodeInitialByte(char firstByte) {
    const unsigned char uch = static_cast<unsigned char>(firstByte);

    // Enter (CR o LF)
    if (uch == '\r' || uch == '\n') {
        return makeKey(Key::Enter);
    }

    // Tabulación
    if (uch == '\t') {
        return makeKey(Key::Tab);
    }

    // Backspace (DEL 127 o BS 8)
    if (uch == 0x7F || uch == 0x08) {
        return makeKey(Key::Backspace);
    }

    // Secuencia de escape o tecla Escape aislada
    if (uch == 0x1B) {
        char nextByte = '\0';
        if (!readByteWithTimeout(nextByte, kEscapeTimeoutMs)) {
            return makeKey(Key::Escape);
        }

        // Secuencia CSI: ESC [ ...
        if (nextByte == '[') {
            std::string sequence;
            char seqByte = '\0';
            while (readByteWithTimeout(seqByte, kEscapeTimeoutMs)) {
                sequence.push_back(seqByte);
                const unsigned char sb = static_cast<unsigned char>(seqByte);
                // Byte final de secuencia CSI: rango 0x40..0x7E
                if (sb >= 0x40 && sb <= 0x7E) {
                    break;
                }
                if (sequence.size() >= 32) {
                    break;
                }
            }
            return parseCSISequence(sequence);
        }

        // Secuencia SS3: ESC O <letra>
        if (nextByte == 'O') {
            char code = '\0';
            if (readByteWithTimeout(code, kEscapeTimeoutMs)) {
                return parseSS3Sequence(code);
            }
            return makeKey(Key::Escape);
        }

        // Alt + carácter imprimible
        const unsigned char nextUch = static_cast<unsigned char>(nextByte);
        if (nextUch >= 0x20 && nextUch <= 0x7E) {
            return makeChar(nextByte, false, true);
        }
        return makeKey(Key::Escape);
    }

    // Combinaciones Ctrl+A .. Ctrl+Z (1..26)
    if (uch >= 1 && uch <= 26) {
        const char letter = static_cast<char>('a' + (uch - 1));
        return makeChar(letter, true, false);
    }

    // Caracteres ASCII imprimibles
    if (uch >= 0x20 && uch <= 0x7E) {
        return makeChar(firstByte);
    }

    // Secuencia UTF-8 multibyte
    if ((uch & 0x80) != 0) {
        const std::size_t expected = utf8ExpectedLength(uch);
        std::string utf8(1, firstByte);
        for (std::size_t i = 1; i < expected; ++i) {
            char contByte = '\0';
            if (!readByteWithTimeout(contByte, kEscapeTimeoutMs)) {
                break;
            }
            utf8.push_back(contByte);
        }
        return makeUtf8Char(std::move(utf8));
    }

    return makeKey(Key::Unknown);
}

bool Input::readByte(char& byte) {
    while (true) {
        const ssize_t result = ::read(STDIN_FILENO, &byte, 1);
        if (result == 1) {
            return true;
        }
        if (result == -1 && errno == EINTR) {
            continue;
        }
        return false;
    }
}

bool Input::readByteWithTimeout(char& byte, int timeoutMs) {
    pollfd descriptor{};
    descriptor.fd = STDIN_FILENO;
    descriptor.events = POLLIN;

    while (true) {
        const int result = ::poll(&descriptor, 1, timeoutMs);
        if (result == 0) {
            return false;
        }
        if (result == -1) {
            if (errno == EINTR) {
                return false;
            }
            return false;
        }
        if ((descriptor.revents & POLLIN) != 0) {
            return readByte(byte);
        }
        return false;
    }
}

KeyEvent Input::makeKey(Key key, bool ctrl, bool alt) {
    KeyEvent ev;
    ev.key = key;
    ev.character = '\0';
    ev.ctrl = ctrl;
    ev.alt = alt;
    return ev;
}

KeyEvent Input::makeChar(char ch, bool ctrl, bool alt) {
    KeyEvent ev;
    ev.key = Key::Character;
    ev.character = ch;
    ev.text = std::string(1, ch);
    ev.ctrl = ctrl;
    ev.alt = alt;
    return ev;
}

KeyEvent Input::makeUtf8Char(std::string utf8, bool alt) {
    KeyEvent ev;
    ev.key = Key::Character;
    ev.character = (utf8.size() == 1) ? utf8[0] : '\0';
    ev.text = std::move(utf8);
    ev.alt = alt;
    return ev;
}

KeyEvent Input::parseCSISequence(const std::string& sequence) {
    if (sequence.empty()) {
        return makeKey(Key::Unknown);
    }

    // Shift + Tab (BackTab)
    if (sequence == "Z") {
        return makeKey(Key::BackTab);
    }

    // Detectar modificadores xterm (p. ej. "1;5A" -> Ctrl+Up, "1;3C" -> Alt+Right)
    bool ctrl = false;
    bool alt = false;
    std::string effective = sequence;
    const auto semicolonPos = sequence.find(';');
    if (semicolonPos != std::string::npos && semicolonPos + 1 < sequence.size()) {
        const char finalByte = sequence.back();
        const int modifierCode = std::atoi(sequence.substr(semicolonPos + 1).c_str());
        if (modifierCode > 0) {
            const int modBits = modifierCode - 1;
            alt = (modBits & 2) != 0;
            ctrl = (modBits & 4) != 0;
        }
        if (finalByte == '~') {
            effective = sequence.substr(0, semicolonPos) + "~";
        } else {
            effective = std::string(1, finalByte);
        }
    }

    // Flechas de dirección
    if (effective == "A") return makeKey(Key::ArrowUp, ctrl, alt);
    if (effective == "B") return makeKey(Key::ArrowDown, ctrl, alt);
    if (effective == "C") return makeKey(Key::ArrowRight, ctrl, alt);
    if (effective == "D") return makeKey(Key::ArrowLeft, ctrl, alt);

    // Home / End
    if (effective == "H" || effective == "1~" || effective == "7~") {
        return makeKey(Key::Home, ctrl, alt);
    }
    if (effective == "F" || effective == "4~" || effective == "8~") {
        return makeKey(Key::End, ctrl, alt);
    }

    // Page Up / Page Down
    if (effective == "5~") return makeKey(Key::PageUp, ctrl, alt);
    if (effective == "6~") return makeKey(Key::PageDown, ctrl, alt);

    // Delete
    if (effective == "3~") return makeKey(Key::Delete, ctrl, alt);

    return makeKey(Key::Unknown);
}

KeyEvent Input::parseSS3Sequence(char code) {
    switch (code) {
        case 'A': return makeKey(Key::ArrowUp);
        case 'B': return makeKey(Key::ArrowDown);
        case 'C': return makeKey(Key::ArrowRight);
        case 'D': return makeKey(Key::ArrowLeft);
        case 'H': return makeKey(Key::Home);
        case 'F': return makeKey(Key::End);
        default:  return makeKey(Key::Unknown);
    }
}

} // namespace cbitui
