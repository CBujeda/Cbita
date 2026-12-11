// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "games/pong/pong.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <iostream>
#include <string>

namespace cbita::games {

namespace {

constexpr double kBaseBallSpeed = 28.0;
constexpr double kMaxBallSpeed = 54.0;
constexpr double kSpeedStepPerHit = 1.8;
constexpr double kPaddleStep = 2.0;
constexpr double kServeDelay = 0.65;

void printPongHelp() {
    std::cout << "Uso: game pong [modo]\n\n"
              << "Modos opcionales:\n"
              << "  (sin argumentos)  Abre el menu inicial de Pong\n"
              << "  1p                Inicia directamente 1 Jugador vs CPU\n"
              << "  2p                Inicia directamente 2 Jugadores local\n"
              << "  help              Muestra esta ayuda\n";
}

} // namespace

PongGame::PongGame(PongMode initialMode, PongDifficulty initialDifficulty)
    : mode_(initialMode),
      difficulty_(initialDifficulty),
      rng_(static_cast<unsigned int>(
          std::chrono::steady_clock::now().time_since_epoch().count())) {}

const char* PongGame::difficultyName(PongDifficulty diff) {
    switch (diff) {
        case PongDifficulty::Easy:   return "Facil";
        case PongDifficulty::Normal: return "Normal";
        case PongDifficulty::Hard:   return "Dificil";
    }
    return "Normal";
}

void PongGame::startMatch() {
    leftScore_ = 0;
    rightScore_ = 0;
    rally_ = 0;
    lastScorer_ = 0;
    flashTimer_ = 0.0;
    leftPaddleY_ = (kPlayHeight - kPaddleHeight) / 2.0;
    rightPaddleY_ = (kPlayHeight - kPaddleHeight) / 2.0;

    std::uniform_int_distribution<int> dirDist(0, 1);
    prepareServe(dirDist(rng_) == 0 ? -1 : 1);
}

void PongGame::prepareServe(int direction) {
    ballX_ = (kPlayWidth - 1) / 2.0;
    ballY_ = (kPlayHeight - 1) / 2.0;
    ballVx_ = 0.0;
    ballVy_ = 0.0;
    ballSpeed_ = kBaseBallSpeed;
    rally_ = 0;
    serveDirection_ = direction;
    serveTimer_ = kServeDelay;
    trail_.clear();
    state_ = PongState::Serving;
}

void PongGame::launchBall() {
    std::uniform_real_distribution<double> angleDist(-0.48, 0.48);
    const double angle = angleDist(rng_);
    ballVx_ = serveDirection_ * ballSpeed_ * std::cos(angle);
    ballVy_ = ballSpeed_ * std::sin(angle) * 0.65;

    std::uniform_real_distribution<double> offsetDist(-1.2, 1.2);
    cpuAimOffset_ = offsetDist(rng_);
    state_ = PongState::Playing;
}

void PongGame::handleKey(const cbitui::KeyEvent& ke) {
    // Ctrl+C sale siempre
    if (ke.key == cbitui::Key::Character && ke.ctrl && ke.character == 'c') {
        quit_ = true;
        return;
    }

    const char ch = (ke.key == cbitui::Key::Character && !ke.ctrl && !ke.alt)
        ? static_cast<char>(std::tolower(static_cast<unsigned char>(ke.character)))
        : '\0';

    if (ke.key == cbitui::Key::Escape || ch == 'q') {
        quit_ = true;
        return;
    }

    if (state_ == PongState::Title) {
        if (ke.key == cbitui::Key::ArrowLeft || ke.key == cbitui::Key::ArrowRight || ch == '1' || ch == '2') {
            if (ch == '1') {
                mode_ = PongMode::VsCpu;
            } else if (ch == '2') {
                mode_ = PongMode::TwoPlayers;
            } else {
                mode_ = (mode_ == PongMode::VsCpu) ? PongMode::TwoPlayers : PongMode::VsCpu;
            }
            return;
        }
        if (mode_ == PongMode::VsCpu &&
            (ke.key == cbitui::Key::ArrowUp || ke.key == cbitui::Key::ArrowDown || ch == 'w' || ch == 's')) {
            const int current = static_cast<int>(difficulty_);
            const int delta = (ke.key == cbitui::Key::ArrowUp || ch == 'w') ? 2 : 1;
            difficulty_ = static_cast<PongDifficulty>((current + delta) % 3);
            return;
        }
        if (ke.key == cbitui::Key::Enter || ch == ' ') {
            startMatch();
        }
        return;
    }

    if (state_ == PongState::GameOver) {
        if (ke.key == cbitui::Key::Enter || ch == 'r' || ch == ' ') {
            startMatch();
        } else if (ch == 'm') {
            state_ = PongState::Title;
        }
        return;
    }

    if (ch == 'p') {
        if (state_ == PongState::Playing) {
            state_ = PongState::Paused;
        } else if (state_ == PongState::Paused) {
            state_ = PongState::Playing;
        }
        return;
    }

    if (ch == 'r') {
        startMatch();
        return;
    }

    if (ch == 'm') {
        state_ = PongState::Title;
        return;
    }

    if (state_ != PongState::Playing && state_ != PongState::Serving) {
        return;
    }

    const double maxPaddleY = static_cast<double>(kPlayHeight - kPaddleHeight);

    // Controles de palas
    if (mode_ == PongMode::VsCpu) {
        if (ch == 'w' || ke.key == cbitui::Key::ArrowUp) {
            leftPaddleY_ = std::max(0.0, leftPaddleY_ - kPaddleStep);
        } else if (ch == 's' || ke.key == cbitui::Key::ArrowDown) {
            leftPaddleY_ = std::min(maxPaddleY, leftPaddleY_ + kPaddleStep);
        }
    } else {
        // 2 Jugadores: J1 = W/S, J2 = Flechas Arriba/Abajo
        if (ch == 'w') {
            leftPaddleY_ = std::max(0.0, leftPaddleY_ - kPaddleStep);
        } else if (ch == 's') {
            leftPaddleY_ = std::min(maxPaddleY, leftPaddleY_ + kPaddleStep);
        } else if (ke.key == cbitui::Key::ArrowUp) {
            rightPaddleY_ = std::max(0.0, rightPaddleY_ - kPaddleStep);
        } else if (ke.key == cbitui::Key::ArrowDown) {
            rightPaddleY_ = std::min(maxPaddleY, rightPaddleY_ + kPaddleStep);
        }
    }
}

void PongGame::update(double dt) {
    if (flashTimer_ > 0.0) {
        flashTimer_ = std::max(0.0, flashTimer_ - dt);
    }

    if (state_ == PongState::Serving) {
        if (mode_ == PongMode::VsCpu) {
            updateCpu(dt);
        }
        serveTimer_ -= dt;
        if (serveTimer_ <= 0.0) {
            launchBall();
        }
        return;
    }

    if (state_ != PongState::Playing) {
        return;
    }

    if (mode_ == PongMode::VsCpu) {
        updateCpu(dt);
    }
    updateBall(dt);
}

void PongGame::updateCpu(double dt) {
    double maxSpeed = 14.0;
    double deadZone = 0.7;
    if (difficulty_ == PongDifficulty::Easy) {
        maxSpeed = 9.5;
        deadZone = 1.15;
    } else if (difficulty_ == PongDifficulty::Hard) {
        maxSpeed = 21.0;
        deadZone = 0.35;
    }

    const double paddleCenter = rightPaddleY_ + (kPaddleHeight - 1) / 2.0;
    double targetY = (kPlayHeight - 1) / 2.0;
    if (ballVx_ > 0.0) {
        targetY = ballY_ + cpuAimOffset_;
    }

    const double diff = targetY - paddleCenter;
    if (std::abs(diff) > deadZone) {
        const double step = std::min(std::abs(diff), maxSpeed * dt);
        rightPaddleY_ += (diff > 0.0) ? step : -step;
        rightPaddleY_ = std::clamp(rightPaddleY_, 0.0, static_cast<double>(kPlayHeight - kPaddleHeight));
    }
}

void PongGame::updateBall(double dt) {
    const int oldBx = static_cast<int>(std::round(ballX_));
    const int oldBy = static_cast<int>(std::round(ballY_));

    const double prevX = ballX_;
    ballX_ += ballVx_ * dt;
    ballY_ += ballVy_ * dt;

    // Rebote en techo y suelo
    if (ballY_ < 0.0) {
        ballY_ = -ballY_;
        ballVy_ = std::abs(ballVy_);
    } else if (ballY_ > static_cast<double>(kPlayHeight - 1)) {
        ballY_ = 2.0 * (kPlayHeight - 1) - ballY_;
        ballVy_ = -std::abs(ballVy_);
    }

    checkPaddleCollision(prevX, ballX_);

    const int newBx = static_cast<int>(std::round(ballX_));
    const int newBy = static_cast<int>(std::round(ballY_));
    if (newBx != oldBx || newBy != oldBy) {
        trail_.push_front({oldBx, oldBy});
        while (trail_.size() > 3) {
            trail_.pop_back();
        }
    }

    // Comprobar si algún jugador anota
    if (ballX_ < 0.0) {
        scorePoint(false);
    } else if (ballX_ > static_cast<double>(kPlayWidth - 1)) {
        scorePoint(true);
    }
}

void PongGame::checkPaddleCollision(double prevX, double nextX) {
    // Pala izquierda
    if (ballVx_ < 0.0 && prevX >= kLeftPaddleX && nextX <= kLeftPaddleX + 0.6) {
        if (ballY_ >= leftPaddleY_ - 0.6 && ballY_ <= leftPaddleY_ + kPaddleHeight - 0.4) {
            ballX_ = static_cast<double>(kLeftPaddleX + 1);
            ballSpeed_ = std::min(kMaxBallSpeed, ballSpeed_ + kSpeedStepPerHit);

            const double center = leftPaddleY_ + (kPaddleHeight - 1) / 2.0;
            const double rel = std::clamp((ballY_ - center) / (kPaddleHeight / 2.0), -1.0, 1.0);
            const double angle = rel * 0.95; // ~54 grados máx

            ballVx_ = std::abs(ballSpeed_ * std::cos(angle));
            ballVy_ = ballSpeed_ * std::sin(angle) * 0.65;
            ++rally_;
            bestRally_ = std::max(bestRally_, rally_);
            flashTimer_ = 0.08;

            // Variar ligeramente el objetivo de la CPU tras cada golpe
            double jitterRange = 1.0;
            if (difficulty_ == PongDifficulty::Easy) jitterRange = 1.9;
            else if (difficulty_ == PongDifficulty::Hard) jitterRange = 0.45;
            std::uniform_real_distribution<double> offsetDist(-jitterRange, jitterRange);
            cpuAimOffset_ = offsetDist(rng_);
        }
    }

    // Pala derecha
    if (ballVx_ > 0.0 && prevX <= kRightPaddleX && nextX >= kRightPaddleX - 0.6) {
        if (ballY_ >= rightPaddleY_ - 0.6 && ballY_ <= rightPaddleY_ + kPaddleHeight - 0.4) {
            ballX_ = static_cast<double>(kRightPaddleX - 1);
            ballSpeed_ = std::min(kMaxBallSpeed, ballSpeed_ + kSpeedStepPerHit);

            const double center = rightPaddleY_ + (kPaddleHeight - 1) / 2.0;
            const double rel = std::clamp((ballY_ - center) / (kPaddleHeight / 2.0), -1.0, 1.0);
            const double angle = rel * 0.95;

            ballVx_ = -std::abs(ballSpeed_ * std::cos(angle));
            ballVy_ = ballSpeed_ * std::sin(angle) * 0.65;
            ++rally_;
            bestRally_ = std::max(bestRally_, rally_);
            flashTimer_ = 0.08;
        }
    }
}

void PongGame::scorePoint(bool leftScored) {
    if (leftScored) {
        ++leftScore_;
        lastScorer_ = 1;
    } else {
        ++rightScore_;
        lastScorer_ = 2;
    }
    flashTimer_ = 0.25;

    if (leftScore_ >= kWinScore || rightScore_ >= kWinScore) {
        state_ = PongState::GameOver;
        trail_.clear();
        return;
    }

    prepareServe(leftScored ? 1 : -1);
}

void PongGame::draw(cbitui::Screen& screen) const {
    using namespace cbitui;

    if (screen.width() < kMinTermWidth || screen.height() < kMinTermHeight) {
        const int cy = std::max(0, screen.height() / 2 - 1);
        Drawing::drawText(screen, {0, cy, screen.width(), 1},
                          "Terminal demasiado pequeña para Pong",
                          Style{}.withForeground(Color::BrightYellow()).withBold(), Alignment::Center);
        Drawing::drawText(screen, {0, cy + 1, screen.width(), 1},
                          "Mínimo: " + std::to_string(kMinTermWidth) + "x" +
                              std::to_string(kMinTermHeight) +
                              "  (Actual: " + std::to_string(screen.width()) + "x" +
                              std::to_string(screen.height()) + ")",
                          Style{}.withForeground(Color::White()), Alignment::Center);
        Drawing::drawText(screen, {0, cy + 2, screen.width(), 1},
                          "Redimensiona la ventana o pulsa Q para salir",
                          Style{}.withForeground(Color::Cyan()), Alignment::Center);
        return;
    }

    const int originX = (screen.width() - kMinTermWidth) / 2;
    const int originY = (screen.height() - kMinTermHeight) / 2;
    const Rect frame{originX, originY, kMinTermWidth, kMinTermHeight};

    const Style borderStyle = (flashTimer_ > 0.1)
        ? Style{}.withForeground(Color::BrightYellow()).withBold()
        : Style{}.withForeground(Color::Cyan());
    const Style titleStyle = Style{}.withForeground(Color::BrightYellow()).withBold();
    Drawing::drawBox(screen, frame, BorderStyle::Rounded, borderStyle, "P O N G", titleStyle);

    // Separadores internos (HUD arriba, controles abajo)
    screen.putText(originX, originY + 2, "├", borderStyle, 1);
    Drawing::drawHorizontalLine(screen, originX + 1, originY + 2, kPlayWidth, "─", borderStyle);
    screen.putText(originX + kMinTermWidth - 1, originY + 2, "┤", borderStyle, 1);

    screen.putText(originX, originY + kMinTermHeight - 3, "├", borderStyle, 1);
    Drawing::drawHorizontalLine(screen, originX + 1, originY + kMinTermHeight - 3, kPlayWidth, "─", borderStyle);
    screen.putText(originX + kMinTermWidth - 1, originY + kMinTermHeight - 3, "┤", borderStyle, 1);

    drawHud(screen, originX + 1, originY + 1);
    drawPlayfield(screen, originX + 1, originY + 3);
    drawFooter(screen, originX + 1, originY + kMinTermHeight - 2);

    if (state_ == PongState::Title || state_ == PongState::Paused || state_ == PongState::GameOver) {
        drawOverlay(screen, originX + 1, originY + 3);
    }
}

void PongGame::drawHud(cbitui::Screen& screen, int x, int y) const {
    using namespace cbitui;

    const std::string rightLabel = (mode_ == PongMode::VsCpu)
        ? (std::string("CPU (") + difficultyName(difficulty_) + ")")
        : "JUGADOR 2";

    const Style p1Style = Style{}.withForeground(Color::BrightCyan()).withBold();
    const Style p2Style = Style{}.withForeground(Color::BrightMagenta()).withBold();
    const Style scoreStyle = Style{}.withForeground(Color::BrightWhite()).withBold();
    const Style dimStyle = Style{}.withForeground(Color::BrightBlack());

    screen.putText(x + 2, y, "JUGADOR 1", p1Style);

    const std::string scoreStr = std::to_string(leftScore_) + "  -  " + std::to_string(rightScore_);
    Drawing::drawText(screen, {x, y, kPlayWidth, 1}, scoreStr, scoreStyle, Alignment::Center);

    if (rally_ > 0) {
        screen.putText(x + 14, y, "R:" + std::to_string(rally_),
                       Style{}.withForeground(Color::Yellow()));
    } else {
        screen.putText(x + 14, y, "A " + std::to_string(kWinScore), dimStyle);
    }

    Drawing::drawText(screen, {x, y, kPlayWidth - 2, 1}, rightLabel, p2Style, Alignment::Right);
}

void PongGame::drawPlayfield(cbitui::Screen& screen, int fieldX, int fieldY) const {
    using namespace cbitui;

    // Red central punteada
    const int netX = fieldX + kPlayWidth / 2;
    const Style netStyle = Style{}.withForeground(Color::BrightBlack()).withDim();
    for (int row = 0; row < kPlayHeight; ++row) {
        if (row % 2 == 0) {
            screen.putText(netX, fieldY + row, "│", netStyle, 1);
        }
    }

    // Estela suave de la pelota
    const Style trailStyle = Style{}.withForeground(Color::Yellow()).withDim();
    for (const auto& pt : trail_) {
        if (pt.x >= 0 && pt.x < kPlayWidth && pt.y >= 0 && pt.y < kPlayHeight) {
            screen.putChar(fieldX + pt.x, fieldY + pt.y, '.', trailStyle);
        }
    }

    // Pala izquierda (J1)
    const int leftY = static_cast<int>(std::round(leftPaddleY_));
    const Style leftStyle = Style{}.withForeground(Color::BrightCyan()).withBold();
    for (int dy = 0; dy < kPaddleHeight; ++dy) {
        const int py = leftY + dy;
        if (py >= 0 && py < kPlayHeight) {
            screen.putText(fieldX + kLeftPaddleX, fieldY + py, "█", leftStyle, 1);
        }
    }

    // Pala derecha (CPU / J2)
    const int rightY = static_cast<int>(std::round(rightPaddleY_));
    const Style rightStyle = Style{}.withForeground(Color::BrightMagenta()).withBold();
    for (int dy = 0; dy < kPaddleHeight; ++dy) {
        const int py = rightY + dy;
        if (py >= 0 && py < kPlayHeight) {
            screen.putText(fieldX + kRightPaddleX, fieldY + py, "█", rightStyle, 1);
        }
    }

    // Pelota
    const int bx = static_cast<int>(std::round(ballX_));
    const int by = static_cast<int>(std::round(ballY_));
    if (bx >= 0 && bx < kPlayWidth && by >= 0 && by < kPlayHeight) {
        const Style ballStyle = Style{}.withForeground(Color::BrightYellow()).withBold();
        screen.putText(fieldX + bx, fieldY + by, "●", ballStyle, 1);
    }

    // Indicador de saque
    if (state_ == PongState::Serving) {
        const std::string arrow = (serveDirection_ > 0) ? "→" : "←";
        const int ax = std::clamp(bx + serveDirection_ * 2, 1, kPlayWidth - 2);
        screen.putText(fieldX + ax, fieldY + by, arrow,
                       Style{}.withForeground(Color::BrightGreen()).withBold(), 1);
    }
}

void PongGame::drawFooter(cbitui::Screen& screen, int x, int y) const {
    using namespace cbitui;

    const std::string help = (mode_ == PongMode::VsCpu)
        ? "[W/S o ↑/↓] Mover  [P] Pausa  [R] Reiniciar  [M] Menú  [Q] Salir"
        : "[W/S] J1  [↑/↓] J2  [P] Pausa  [R] Reiniciar  [M] Menú  [Q] Salir";
    Drawing::drawText(screen, {x, y, kPlayWidth, 1}, help,
                      Style{}.withForeground(Color::BrightBlack()), Alignment::Center);
}

void PongGame::drawOverlay(cbitui::Screen& screen, int fieldX, int fieldY) const {
    using namespace cbitui;

    const Rect box{fieldX + 7, fieldY + 2, kPlayWidth - 14, 13};
    const Style bgStyle = Style{}.withBackground(Color::Black());
    const Style borderStyle = Style{}.withForeground(Color::BrightYellow()).withBackground(Color::Black());
    Drawing::fillRect(screen, box, " ", bgStyle);
    Drawing::drawBox(screen, box, BorderStyle::Double, borderStyle);

    const Rect inner = box.inset(1);

    if (state_ == PongState::Title) {
        Drawing::drawText(screen, {inner.x, inner.y + 1, inner.width, 1},
                          "★   P  O  N  G   ★",
                          Style{}.withForeground(Color::BrightYellow()).withBackground(Color::Black()).withBold(),
                          Alignment::Center);

        const std::string modeLine = (mode_ == PongMode::VsCpu)
            ? "Modo: < 1 Jugador vs CPU >"
            : "Modo: < 2 Jugadores Local >";
        Drawing::drawText(screen, {inner.x, inner.y + 3, inner.width, 1},
                          modeLine,
                          Style{}.withForeground(Color::BrightCyan()).withBackground(Color::Black()).withBold(),
                          Alignment::Center);

        if (mode_ == PongMode::VsCpu) {
            Drawing::drawText(screen, {inner.x, inner.y + 5, inner.width, 1},
                              std::string("Dificultad CPU: < ") + difficultyName(difficulty_) + " >",
                              Style{}.withForeground(Color::BrightMagenta()).withBackground(Color::Black()).withBold(),
                              Alignment::Center);
            Drawing::drawText(screen, {inner.x, inner.y + 6, inner.width, 1},
                              "[←/→] Cambiar modo   [↑/↓] Dificultad",
                              Style{}.withForeground(Color::White()).withBackground(Color::Black()).withDim(),
                              Alignment::Center);
        } else {
            Drawing::drawText(screen, {inner.x, inner.y + 5, inner.width, 1},
                              "J1: W / S    |    J2: ↑ / ↓",
                              Style{}.withForeground(Color::BrightWhite()).withBackground(Color::Black()),
                              Alignment::Center);
            Drawing::drawText(screen, {inner.x, inner.y + 6, inner.width, 1},
                              "[←/→] Cambiar modo",
                              Style{}.withForeground(Color::White()).withBackground(Color::Black()).withDim(),
                              Alignment::Center);
        }

        Drawing::drawText(screen, {inner.x, inner.y + 8, inner.width, 1},
                          "Pulsa [ENTER] o [ESPACIO] para jugar",
                          Style{}.withForeground(Color::BrightGreen()).withBackground(Color::Black()).withBold(),
                          Alignment::Center);
        Drawing::drawText(screen, {inner.x, inner.y + 9, inner.width, 1},
                          "Primero en llegar a " + std::to_string(kWinScore) + " puntos gana  |  [Q] Salir",
                          Style{}.withForeground(Color::White()).withBackground(Color::Black()).withDim(),
                          Alignment::Center);
    } else if (state_ == PongState::Paused) {
        Drawing::drawText(screen, {inner.x, inner.y + 3, inner.width, 1},
                          "JUEGO EN PAUSA",
                          Style{}.withForeground(Color::BrightYellow()).withBackground(Color::Black()).withBold(),
                          Alignment::Center);
        Drawing::drawText(screen, {inner.x, inner.y + 5, inner.width, 1},
                          "Pulsa [P] para continuar",
                          Style{}.withForeground(Color::BrightGreen()).withBackground(Color::Black()),
                          Alignment::Center);
        Drawing::drawText(screen, {inner.x, inner.y + 6, inner.width, 1},
                          "[R] Reiniciar  |  [M] Menú  |  [Q] Salir",
                          Style{}.withForeground(Color::White()).withBackground(Color::Black()),
                          Alignment::Center);
    } else if (state_ == PongState::GameOver) {
        const bool p1Won = (leftScore_ >= kWinScore);
        const std::string winner = p1Won
            ? "¡GANA JUGADOR 1!"
            : (mode_ == PongMode::VsCpu ? "¡GANA LA CPU!" : "¡GANA JUGADOR 2!");

        Drawing::drawText(screen, {inner.x, inner.y + 2, inner.width, 1},
                          winner,
                          Style{}.withForeground(p1Won ? Color::BrightCyan() : Color::BrightMagenta())
                              .withBackground(Color::Black())
                              .withBold(),
                          Alignment::Center);
        Drawing::drawText(screen, {inner.x, inner.y + 4, inner.width, 1},
                          "Marcador final: " + std::to_string(leftScore_) + " - " + std::to_string(rightScore_),
                          Style{}.withForeground(Color::BrightWhite()).withBackground(Color::Black()).withBold(),
                          Alignment::Center);
        Drawing::drawText(screen, {inner.x, inner.y + 5, inner.width, 1},
                          "Mejor intercambio (rally): " + std::to_string(bestRally_) + " golpes",
                          Style{}.withForeground(Color::BrightYellow()).withBackground(Color::Black()),
                          Alignment::Center);
        Drawing::drawText(screen, {inner.x, inner.y + 7, inner.width, 1},
                          "Pulsa [ENTER] o [R] para revancha",
                          Style{}.withForeground(Color::BrightGreen()).withBackground(Color::Black()).withBold(),
                          Alignment::Center);
        Drawing::drawText(screen, {inner.x, inner.y + 8, inner.width, 1},
                          "[M] Cambiar modo   |   [Q] Salir",
                          Style{}.withForeground(Color::White()).withBackground(Color::Black()).withDim(),
                          Alignment::Center);
    }
}

int runPong(const std::vector<std::string_view>& args) {
    PongMode initialMode = PongMode::VsCpu;
    bool quickStart = false;

    if (!args.empty()) {
        const std::string_view arg = args[0];
        if (arg == "help" || arg == "-h" || arg == "--help") {
            printPongHelp();
            return 0;
        }
        if (arg == "1p") {
            initialMode = PongMode::VsCpu;
            quickStart = true;
        } else if (arg == "2p") {
            initialMode = PongMode::TwoPlayers;
            quickStart = true;
        } else {
            std::cerr << "Opción desconocida para pong: '" << arg << "'.\n";
            printPongHelp();
            return 1;
        }
    }

    cbitui::TerminalSession session(true);
    if (!session.isActive()) {
        std::cerr << "Error al iniciar la terminal: " << session.getError() << '\n';
        return 1;
    }

    cbitui::Input input;
    cbitui::Size termSize = cbitui::Terminal::getSize();
    cbitui::Screen screen(termSize.width, termSize.height);
    cbitui::Renderer renderer;

    PongGame game(initialMode);
    if (quickStart) {
        game.startMatch();
    }

    // Primer fotograma inmediato
    screen.clear();
    game.draw(screen);
    renderer.render(screen);

    using Clock = std::chrono::steady_clock;
    constexpr auto kFrameStep = std::chrono::milliseconds(16); // ~60 FPS
    auto lastTick = Clock::now();

    while (!game.shouldQuit()) {
        const auto now = Clock::now();
        const auto elapsed = now - lastTick;
        int waitMs = static_cast<int>(
            std::chrono::duration_cast<std::chrono::milliseconds>(kFrameStep - elapsed).count());
        if (waitMs < 0) {
            waitMs = 0;
        }

        bool inputReceived = false;
        cbitui::KeyEvent keyEvent;
        if (input.pollKey(keyEvent, waitMs)) {
            game.handleKey(keyEvent);
            inputReceived = true;
            for (int i = 0; i < 8 && !game.shouldQuit() && input.pollKey(keyEvent, 0); ++i) {
                game.handleKey(keyEvent);
            }
        }

        if (game.shouldQuit()) {
            break;
        }

        const auto tickNow = Clock::now();
        const double dt = std::chrono::duration<double>(tickNow - lastTick).count();

        if (dt >= 0.012 || inputReceived) {
            if (dt >= 0.012) {
                lastTick = tickNow;
                game.update(std::min(dt, 0.08));
            }

            const cbitui::Size currentSize = cbitui::Terminal::getSize();
            if (currentSize != screen.size()) {
                screen.resize(currentSize.width, currentSize.height);
                renderer.invalidate();
            }

            screen.clear();
            game.draw(screen);
            renderer.render(screen);
        }
    }

    return 0;
}

} // namespace cbita::games
