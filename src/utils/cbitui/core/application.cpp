// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "cbitui/core/application.hpp"

#include "cbitui/core/terminal.hpp"

#include <algorithm>
#include <csignal>

namespace cbitui {

namespace {

volatile std::sig_atomic_t gResizeFlag = 0;

void handleWinchSignal(int) {
    gResizeFlag = 1;
}

} // namespace

Application::Application() = default;

Application::~Application() {
    session_.reset();
}

bool Application::init(bool useAlternateScreen) {
    if (initialized_) {
        return true;
    }

    session_ = std::make_unique<TerminalSession>(useAlternateScreen);
    if (!session_->isActive()) {
        lastError_ = session_->getError();
        session_.reset();
        return false;
    }

#ifdef SIGWINCH
    std::signal(SIGWINCH, handleWinchSignal);
#endif

    const Size termSize = Terminal::getSize();
    screen_.resize(termSize.width, termSize.height);
    renderer_.invalidate();
    initialized_ = true;
    needsRedraw_ = true;
    refreshFocusables();
    return true;
}

void Application::setRoot(Widget* root) {
    if (focused_ != nullptr) {
        focused_->setFocused(false);
        focused_ = nullptr;
    }
    root_ = root;
    refreshFocusables();
    requestRedraw();
}

void Application::setRoot(Widget& root) {
    setRoot(&root);
}

void Application::quit() {
    running_ = false;
}

void Application::requestRedraw() {
    needsRedraw_ = true;
}

void Application::refreshFocusables() {
    focusables_.clear();
    if (root_ != nullptr) {
        root_->collectFocusable(focusables_);
    }

    if (focusables_.empty()) {
        if (focused_ != nullptr) {
            focused_->setFocused(false);
            focused_ = nullptr;
        }
        return;
    }

    auto it = std::find(focusables_.begin(), focusables_.end(), focused_);
    if (it == focusables_.end()) {
        setFocus(focusables_.front());
    }
}

void Application::setFocus(Widget* widget) {
    if (focused_ == widget) {
        return;
    }
    if (focused_ != nullptr) {
        focused_->setFocused(false);
    }
    focused_ = widget;
    if (focused_ != nullptr) {
        focused_->setFocused(true);
    }
    requestRedraw();
}

void Application::focusNext() {
    refreshFocusables();
    if (focusables_.empty()) {
        return;
    }
    auto it = std::find(focusables_.begin(), focusables_.end(), focused_);
    if (it == focusables_.end()) {
        setFocus(focusables_.front());
        return;
    }
    const std::size_t idx = static_cast<std::size_t>(std::distance(focusables_.begin(), it));
    setFocus(focusables_[(idx + 1) % focusables_.size()]);
}

void Application::focusPrevious() {
    refreshFocusables();
    if (focusables_.empty()) {
        return;
    }
    auto it = std::find(focusables_.begin(), focusables_.end(), focused_);
    if (it == focusables_.end()) {
        setFocus(focusables_.back());
        return;
    }
    const std::size_t idx = static_cast<std::size_t>(std::distance(focusables_.begin(), it));
    setFocus(focusables_[(idx + focusables_.size() - 1) % focusables_.size()]);
}

bool Application::handleEvent(const Event& event) {
    if (event.type == EventType::None) {
        return false;
    }

    if (event.type == EventType::Resize) {
        applyResize(event.resize.width, event.resize.height);
        if (globalEventHandler_) {
            globalEventHandler_(event);
        }
        return true;
    }

    if (event.type == EventType::Key) {
        // Ctrl+C cierra la aplicación de forma ordenada
        if (event.key.key == Key::Character && event.key.ctrl && event.key.character == 'c') {
            quit();
            return true;
        }

        if (globalEventHandler_ && globalEventHandler_(event)) {
            requestRedraw();
            return true;
        }

        // Navegación de foco con Tab / Shift+Tab
        if (event.key.key == Key::Tab) {
            focusNext();
            return true;
        }
        if (event.key.key == Key::BackTab) {
            focusPrevious();
            return true;
        }

        // Entregar evento primero al widget enfocado
        if (focused_ != nullptr && focused_->isVisible() && focused_->isEnabled()) {
            if (focused_->handleEvent(event)) {
                requestRedraw();
                return true;
            }
        }

        // Respaldo: entregar al árbol raíz
        if (root_ != nullptr && root_ != focused_) {
            if (root_->handleEvent(event)) {
                requestRedraw();
                return true;
            }
        }
    }

    return false;
}

void Application::renderTo(Screen& targetScreen) {
    targetScreen.clear();
    if (root_ != nullptr) {
        root_->setBounds(targetScreen.bounds());
        root_->draw(targetScreen);
    }
}

void Application::applyResize(int width, int height) {
    screen_.resize(width, height);
    renderer_.invalidate();
    requestRedraw();
}

int Application::run() {
    if (!initialized_ && !init()) {
        return 1;
    }

    running_ = true;
    needsRedraw_ = true;
    refreshFocusables();

    while (running_) {
        if (gResizeFlag != 0) {
            gResizeFlag = 0;
            const Size newSize = Terminal::getSize();
            handleEvent(Event::fromResize(newSize.width, newSize.height));
        }

        if (needsRedraw_) {
            renderTo(screen_);
            renderer_.render(screen_);
            needsRedraw_ = false;
        }

        KeyEvent keyEvent;
        if (input_.pollKey(keyEvent, 50)) {
            handleEvent(Event::fromKey(keyEvent));
        }
    }

    // Restaurar la terminal al terminar run()
    session_.reset();
    initialized_ = false;
    return 0;
}

} // namespace cbitui
