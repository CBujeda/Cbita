// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "games/marcianos/marcianos.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace cbita::games {

namespace {

std::string formatNumber(int value, int digits) {
    std::ostringstream oss;
    oss << std::setw(digits) << std::setfill('0') << std::max(0, value);
    return oss.str();
}

} // namespace

MarcianosGame::MarcianosGame()
    : rng_(static_cast<unsigned int>(
          std::chrono::steady_clock::now().time_since_epoch().count())) {
    spawnAliens();
    spawnBunkers();
}

void MarcianosGame::reset() {
    score_ = 0;
    lives_ = 3;
    wave_ = 1;
    quit_ = false;
    state_ = MarcianosState::Playing;
    invulnerableTimer_ = 0.0;
    fireCooldown_ = 0.0;
    spawnBunkers();
    startWave(1);
}

void MarcianosGame::startWave(int waveNumber) {
    wave_ = waveNumber;
    playerX_ = (kPlayWidth - kPlayerWidth) / 2;
    bullets_.clear();
    explosions_.clear();
    ufo_.active = false;
    ufoSpawnTimer_ = 11.0;
    alienDir_ = 1;
    alienMoveTimer_ = 0.0;
    enemyFireTimer_ = std::max(0.35, 1.15 - 0.1 * (wave_ - 1));
    animFrame_ = false;
    spawnAliens();
}

void MarcianosGame::spawnAliens() {
    aliens_.clear();
    constexpr int kRows = 5;
    constexpr int kCols = 11;
    constexpr int kStartX = 4;
    constexpr int kStartY = 2;
    constexpr int kSpacingX = 4;

    for (int r = 0; r < kRows; ++r) {
        int pts = 10;
        if (r == 0) pts = 30;
        else if (r <= 2) pts = 20;

        for (int c = 0; c < kCols; ++c) {
            Alien a;
            a.x = kStartX + c * kSpacingX;
            a.y = kStartY + r;
            a.row = r;
            a.points = pts;
            a.alive = true;
            aliens_.push_back(a);
        }
    }
}

void MarcianosGame::spawnBunkers() {
    bunkers_.clear();
    constexpr int kBunkerCount = 4;
    constexpr int kBunkerWidth = 6;
    constexpr int kBunkerY = kPlayHeight - 4; // filas 14 y 15
    constexpr int positions[kBunkerCount] = {7, 20, 34, 47};

    for (int i = 0; i < kBunkerCount; ++i) {
        const int bx = positions[i];
        // Fila superior del búnker (4 bloques centrados)
        for (int dx = 1; dx < kBunkerWidth - 1; ++dx) {
            bunkers_.push_back({bx + dx, kBunkerY, 3});
        }
        // Fila inferior del búnker (con arco central hueco)
        for (int dx = 0; dx < kBunkerWidth; ++dx) {
            if (dx == 2 || dx == 3) {
                continue;
            }
            bunkers_.push_back({bx + dx, kBunkerY + 1, 3});
        }
    }
}

int MarcianosGame::aliveAliens() const {
    int count = 0;
    for (const auto& a : aliens_) {
        if (a.alive) {
            ++count;
        }
    }
    return count;
}

void MarcianosGame::addScore(int points) {
    score_ += points;
    if (score_ > highScore_) {
        highScore_ = score_;
    }
}

void MarcianosGame::addExplosion(int x, int y, cbitui::Color color) {
    explosions_.push_back({x, y, 0.22, color});
}

void MarcianosGame::firePlayerBullet() {
    if (fireCooldown_ > 0.0) {
        return;
    }

    // Limitar a 2 disparos simultáneos del jugador en pantalla
    int activePlayerBullets = 0;
    for (const auto& b : bullets_) {
        if (b.active && b.fromPlayer) {
            ++activePlayerBullets;
        }
    }
    if (activePlayerBullets >= 2) {
        return;
    }

    Bullet b;
    b.x = static_cast<double>(playerX_ + kPlayerWidth / 2);
    b.y = static_cast<double>(kPlayerY - 1);
    b.vy = -26.0;
    b.fromPlayer = true;
    b.active = true;
    bullets_.push_back(b);
    fireCooldown_ = 0.22;
}

void MarcianosGame::fireEnemyBullet() {
    // Seleccionar marcianos vivos que estén en la parte más baja de su columna
    std::vector<const Alien*> shooters;
    for (const auto& candidate : aliens_) {
        if (!candidate.alive) {
            continue;
        }
        bool blockedBelow = false;
        for (const auto& other : aliens_) {
            if (other.alive && other.x == candidate.x && other.y > candidate.y) {
                blockedBelow = true;
                break;
            }
        }
        if (!blockedBelow) {
            shooters.push_back(&candidate);
        }
    }

    if (shooters.empty()) {
        return;
    }

    std::uniform_int_distribution<std::size_t> dist(0, shooters.size() - 1);
    const Alien* shooter = shooters[dist(rng_)];

    Bullet b;
    b.x = static_cast<double>(shooter->x + 1);
    b.y = static_cast<double>(shooter->y + 1);
    b.vy = 11.5 + std::min(7.0, 1.1 * (wave_ - 1));
    b.fromPlayer = false;
    b.active = true;
    bullets_.push_back(b);
}

void MarcianosGame::damagePlayer() {
    if (invulnerableTimer_ > 0.0) {
        return;
    }
    addExplosion(playerX_ + 2, kPlayerY, cbitui::Color::BrightRed());
    --lives_;
    if (lives_ <= 0) {
        lives_ = 0;
        state_ = MarcianosState::GameOver;
    } else {
        invulnerableTimer_ = 1.6;
        playerX_ = (kPlayWidth - kPlayerWidth) / 2;
    }
}

void MarcianosGame::handleKey(const cbitui::KeyEvent& ke) {
    // Ctrl+C siempre sale inmediatamente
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

    if (state_ == MarcianosState::Title) {
        if (ke.key == cbitui::Key::Enter || ch == ' ') {
            reset();
        }
        return;
    }

    if (state_ == MarcianosState::GameOver) {
        if (ke.key == cbitui::Key::Enter || ch == 'r' || ch == ' ') {
            reset();
        }
        return;
    }

    if (ch == 'p') {
        if (state_ == MarcianosState::Playing) {
            state_ = MarcianosState::Paused;
        } else if (state_ == MarcianosState::Paused) {
            state_ = MarcianosState::Playing;
        }
        return;
    }

    if (ch == 'r') {
        reset();
        return;
    }

    if (state_ != MarcianosState::Playing) {
        return;
    }

    if (ke.key == cbitui::Key::ArrowLeft || ch == 'a') {
        playerX_ = std::max(0, playerX_ - 2);
    } else if (ke.key == cbitui::Key::ArrowRight || ch == 'd') {
        playerX_ = std::min(kPlayWidth - kPlayerWidth, playerX_ + 2);
    } else if (ch == ' ' || ke.key == cbitui::Key::ArrowUp || ch == 'w') {
        firePlayerBullet();
    }
}

void MarcianosGame::update(double dt) {
    if (state_ == MarcianosState::WaveCleared) {
        stateBannerTimer_ -= dt;
        updateExplosions(dt);
        if (stateBannerTimer_ <= 0.0) {
            state_ = MarcianosState::Playing;
            startWave(wave_ + 1);
        }
        return;
    }

    if (state_ != MarcianosState::Playing) {
        return;
    }

    if (fireCooldown_ > 0.0) {
        fireCooldown_ = std::max(0.0, fireCooldown_ - dt);
    }
    if (invulnerableTimer_ > 0.0) {
        invulnerableTimer_ = std::max(0.0, invulnerableTimer_ - dt);
    }

    updateBullets(dt);
    updateAliens(dt);
    updateUfo(dt);
    updateExplosions(dt);

    if (state_ == MarcianosState::Playing && aliveAliens() == 0) {
        addScore(100 * wave_);
        if (lives_ < 5) {
            ++lives_;
        }
        state_ = MarcianosState::WaveCleared;
        stateBannerTimer_ = 1.6;
    }
}

void MarcianosGame::updateAliens(double dt) {
    const int alive = aliveAliens();
    if (alive == 0) {
        return;
    }

    // Aceleración clásica: cuantos menos marcianos quedan, más rápido avanzan
    const double ratio = static_cast<double>(alive) / 55.0;
    const double waveSpeedFactor = std::max(0.45, 1.0 - 0.08 * (wave_ - 1));
    const double stepInterval = std::max(0.07, (0.08 + 0.52 * ratio) * waveSpeedFactor);

    alienMoveTimer_ += dt;
    if (alienMoveTimer_ >= stepInterval) {
        alienMoveTimer_ -= stepInterval;
        animFrame_ = !animFrame_;

        bool hitEdge = false;
        for (const auto& a : aliens_) {
            if (!a.alive) continue;
            const int nextX = a.x + alienDir_;
            if (nextX < 0 || nextX + 3 > kPlayWidth) {
                hitEdge = true;
                break;
            }
        }

        if (hitEdge) {
            alienDir_ = -alienDir_;
            for (auto& a : aliens_) {
                if (!a.alive) continue;
                a.y += 1;
                // Destruir bloques de búnker que los marcianos alcancen al bajar
                for (auto& cell : bunkers_) {
                    if (cell.hp > 0 && cell.y == a.y && cell.x >= a.x && cell.x < a.x + 3) {
                        cell.hp = 0;
                    }
                }
                if (a.y >= kPlayerY) {
                    lives_ = 0;
                    state_ = MarcianosState::GameOver;
                    return;
                }
            }
        } else {
            for (auto& a : aliens_) {
                if (a.alive) {
                    a.x += alienDir_;
                }
            }
        }
    }

    // Disparo enemigo
    enemyFireTimer_ -= dt;
    if (enemyFireTimer_ <= 0.0) {
        fireEnemyBullet();
        std::uniform_real_distribution<double> delayDist(0.45, 1.25);
        const double waveFactor = std::max(0.45, 1.0 - 0.07 * (wave_ - 1));
        enemyFireTimer_ = delayDist(rng_) * waveFactor;
    }
}

void MarcianosGame::updateBullets(double dt) {
    for (auto& b : bullets_) {
        if (!b.active) continue;

        b.y += b.vy * dt;
        const int bx = static_cast<int>(std::round(b.x));
        const int by = static_cast<int>(std::round(b.y));

        if (by < 0 || by >= kPlayHeight || bx < 0 || bx >= kPlayWidth) {
            b.active = false;
            continue;
        }

        // Colisión con búnkeres destructibles
        bool hitBunker = false;
        for (auto& cell : bunkers_) {
            if (cell.hp > 0 && cell.x == bx && cell.y == by) {
                --cell.hp;
                b.active = false;
                hitBunker = true;
                break;
            }
        }
        if (hitBunker) {
            continue;
        }

        if (b.fromPlayer) {
            // Colisión con el OVNI bonus
            if (ufo_.active && by == 0) {
                const int ux = static_cast<int>(std::round(ufo_.x));
                if (bx >= ux && bx < ux + 5) {
                    ufo_.active = false;
                    b.active = false;
                    addScore(ufo_.points);
                    addExplosion(ux + 2, 0, cbitui::Color::BrightYellow());
                    continue;
                }
            }

            // Colisión con marcianos
            for (auto& a : aliens_) {
                if (a.alive && by == a.y && bx >= a.x && bx < a.x + 3) {
                    a.alive = false;
                    b.active = false;
                    addScore(a.points);
                    addExplosion(a.x + 1, a.y, cbitui::Color::BrightYellow());
                    break;
                }
            }
        } else {
            // Colisión de proyectil enemigo con la nave del jugador
            if (by == kPlayerY && bx >= playerX_ && bx < playerX_ + kPlayerWidth) {
                b.active = false;
                damagePlayer();
            }
        }
    }

    // Colisión proyectil contra proyectil
    for (std::size_t i = 0; i < bullets_.size(); ++i) {
        if (!bullets_[i].active || !bullets_[i].fromPlayer) continue;
        for (std::size_t j = 0; j < bullets_.size(); ++j) {
            if (!bullets_[j].active || bullets_[j].fromPlayer) continue;
            if (std::abs(bullets_[i].x - bullets_[j].x) < 0.7 &&
                std::abs(bullets_[i].y - bullets_[j].y) < 0.9) {
                bullets_[i].active = false;
                bullets_[j].active = false;
                addExplosion(static_cast<int>(std::round(bullets_[i].x)),
                             static_cast<int>(std::round(bullets_[i].y)),
                             cbitui::Color::White());
            }
        }
    }

    bullets_.erase(
        std::remove_if(bullets_.begin(), bullets_.end(),
                       [](const Bullet& b) { return !b.active; }),
        bullets_.end());
}

void MarcianosGame::updateUfo(double dt) {
    if (!ufo_.active) {
        ufoSpawnTimer_ -= dt;
        if (ufoSpawnTimer_ <= 0.0) {
            std::uniform_int_distribution<int> dirDist(0, 1);
            std::uniform_int_distribution<int> ptsDist(1, 3);
            ufo_.dir = (dirDist(rng_) == 0) ? 1 : -1;
            ufo_.x = (ufo_.dir == 1) ? 0.0 : static_cast<double>(kPlayWidth - 5);
            ufo_.points = ptsDist(rng_) * 50;
            ufo_.active = true;
            ufoSpawnTimer_ = 16.0;
        }
        return;
    }

    ufo_.x += ufo_.dir * 12.0 * dt;
    if (ufo_.x < -5.0 || ufo_.x > kPlayWidth) {
        ufo_.active = false;
    }
}

void MarcianosGame::updateExplosions(double dt) {
    for (auto& e : explosions_) {
        e.timer -= dt;
    }
    explosions_.erase(
        std::remove_if(explosions_.begin(), explosions_.end(),
                       [](const Explosion& e) { return e.timer <= 0.0; }),
        explosions_.end());
}

void MarcianosGame::draw(cbitui::Screen& screen) const {
    using namespace cbitui;

    if (screen.width() < kMinTermWidth || screen.height() < kMinTermHeight) {
        const std::string msg1 = "Terminal demasiado pequeña para Marcianos";
        const std::string msg2 = "Mínimo: " + std::to_string(kMinTermWidth) + "x" +
                                 std::to_string(kMinTermHeight) +
                                 "  (Actual: " + std::to_string(screen.width()) + "x" +
                                 std::to_string(screen.height()) + ")";
        const std::string msg3 = "Redimensiona la ventana o pulsa Q para salir";
        const int cy = std::max(0, screen.height() / 2 - 1);
        Drawing::drawText(screen, {0, cy, screen.width(), 1}, msg1,
                          Style{}.withForeground(Color::BrightYellow()).withBold(), Alignment::Center);
        Drawing::drawText(screen, {0, cy + 1, screen.width(), 1}, msg2,
                          Style{}.withForeground(Color::White()), Alignment::Center);
        Drawing::drawText(screen, {0, cy + 2, screen.width(), 1}, msg3,
                          Style{}.withForeground(Color::Cyan()), Alignment::Center);
        return;
    }

    const int originX = (screen.width() - kMinTermWidth) / 2;
    const int originY = (screen.height() - kMinTermHeight) / 2;
    const Rect frame{originX, originY, kMinTermWidth, kMinTermHeight};

    const Style borderStyle = Style{}.withForeground(Color::Cyan());
    const Style titleStyle = Style{}.withForeground(Color::BrightYellow()).withBold();
    Drawing::drawBox(screen, frame, BorderStyle::Rounded, borderStyle, "MARCIANOS", titleStyle);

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

    if (state_ != MarcianosState::Playing) {
        drawOverlay(screen, originX + 1, originY + 3);
    }
}

void MarcianosGame::drawHud(cbitui::Screen& screen, int x, int y) const {
    using namespace cbitui;

    const Style labelStyle = Style{}.withForeground(Color::BrightBlack()).withBold();
    const Style valueStyle = Style{}.withForeground(Color::BrightWhite()).withBold();
    const Style lifeStyle = Style{}.withForeground(Color::BrightGreen()).withBold();

    screen.putText(x + 1, y, "SCORE:", labelStyle);
    screen.putText(x + 8, y, formatNumber(score_, 5), valueStyle);

    screen.putText(x + 16, y, "MAX:", labelStyle);
    screen.putText(x + 21, y, formatNumber(highScore_, 5), Style{}.withForeground(Color::BrightYellow()).withBold());

    screen.putText(x + 29, y, "OLEADA:", labelStyle);
    screen.putText(x + 37, y, formatNumber(wave_, 2), Style{}.withForeground(Color::BrightCyan()).withBold());

    screen.putText(x + 42, y, "VIDAS:", labelStyle);
    std::string hearts;
    for (int i = 0; i < lives_; ++i) {
        hearts += "▲ ";
    }
    screen.putText(x + 49, y, hearts, lifeStyle, 10);
}

void MarcianosGame::drawPlayfield(cbitui::Screen& screen, int fieldX, int fieldY) const {
    using namespace cbitui;

    // Fondo estrellado sutil y determinista
    const Style starStyle = Style{}.withForeground(Color::BrightBlack()).withDim();
    for (int i = 0; i < 16; ++i) {
        const int sx = (i * 19 + 7) % kPlayWidth;
        const int sy = (i * 11 + 3) % (kPlayHeight - 2);
        screen.putChar(fieldX + sx, fieldY + sy, '.', starStyle);
    }

    // OVNI bonus
    if (ufo_.active) {
        const int ux = static_cast<int>(std::round(ufo_.x));
        if (ux >= 0 && ux + 5 <= kPlayWidth) {
            screen.putText(fieldX + ux, fieldY, "<=O=>",
                           Style{}.withForeground(Color::BrightRed()).withBold(), 5);
        }
    }

    // Marcianos con animación de 2 fotogramas
    for (const auto& a : aliens_) {
        if (!a.alive) continue;
        std::string sprite;
        Color color = Color::BrightGreen();

        if (a.row == 0) {
            sprite = animFrame_ ? "^O^" : "^o^";
            color = Color::BrightMagenta();
        } else if (a.row <= 2) {
            sprite = animFrame_ ? ">o<" : "<o>";
            color = (a.row == 1) ? Color::BrightCyan() : Color::Cyan();
        } else {
            sprite = animFrame_ ? "\\o/" : "/o\\";
            color = (a.row == 3) ? Color::BrightGreen() : Color::Green();
        }

        screen.putText(fieldX + a.x, fieldY + a.y, sprite, Style{}.withForeground(color).withBold(), 3);
    }

    // Búnkeres destructibles
    for (const auto& cell : bunkers_) {
        if (cell.hp <= 0) continue;
        std::string glyph = "█";
        Color color = Color::Green();
        if (cell.hp == 2) {
            glyph = "▓";
            color = Color::Yellow();
        } else if (cell.hp == 1) {
            glyph = "░";
            color = Color::Red();
        }
        screen.putText(fieldX + cell.x, fieldY + cell.y, glyph, Style{}.withForeground(color), 1);
    }

    // Proyectiles
    for (const auto& b : bullets_) {
        if (!b.active) continue;
        const int bx = static_cast<int>(std::round(b.x));
        const int by = static_cast<int>(std::round(b.y));
        if (bx >= 0 && bx < kPlayWidth && by >= 0 && by < kPlayHeight) {
            if (b.fromPlayer) {
                screen.putText(fieldX + bx, fieldY + by, "│",
                               Style{}.withForeground(Color::BrightYellow()).withBold(), 1);
            } else {
                screen.putText(fieldX + bx, fieldY + by, "▼",
                               Style{}.withForeground(Color::BrightRed()).withBold(), 1);
            }
        }
    }

    // Explosiones
    for (const auto& e : explosions_) {
        if (e.x >= 0 && e.x < kPlayWidth && e.y >= 0 && e.y < kPlayHeight) {
            const std::string glyph = (e.timer > 0.11) ? "*" : "+";
            screen.putText(fieldX + e.x, fieldY + e.y, glyph,
                           Style{}.withForeground(e.color).withBold(), 1);
        }
    }

    // Nave del jugador (parpadea brevemente cuando es invulnerable)
    const bool blinkHide = (invulnerableTimer_ > 0.0) &&
                           (static_cast<int>(invulnerableTimer_ * 12.0) % 2 == 0);
    if (lives_ > 0 && !blinkHide) {
        screen.putText(fieldX + playerX_, fieldY + kPlayerY, " /▲\\ ",
                       Style{}.withForeground(Color::BrightWhite()).withBold(), kPlayerWidth);
    }
}

void MarcianosGame::drawFooter(cbitui::Screen& screen, int x, int y) const {
    using namespace cbitui;
    const std::string help = "[←/→ o A/D] Mover  [Espacio] Disparo  [P] Pausa  [Q] Salir";
    Drawing::drawText(screen, {x, y, kPlayWidth, 1}, help,
                      Style{}.withForeground(Color::BrightBlack()), Alignment::Center);
}

void MarcianosGame::drawOverlay(cbitui::Screen& screen, int fieldX, int fieldY) const {
    using namespace cbitui;

    const Rect box{fieldX + 8, fieldY + 3, kPlayWidth - 16, 11};
    const Style bgStyle = Style{}.withBackground(Color::Black());
    const Style borderStyle = Style{}.withForeground(Color::BrightYellow()).withBackground(Color::Black());
    Drawing::fillRect(screen, box, " ", bgStyle);
    Drawing::drawBox(screen, box, BorderStyle::Double, borderStyle);

    const Rect inner = box.inset(1);

    if (state_ == MarcianosState::Title) {
        Drawing::drawText(screen, {inner.x, inner.y + 1, inner.width, 1},
                          "★  M A R C I A N O S  ★",
                          Style{}.withForeground(Color::BrightYellow()).withBackground(Color::Black()).withBold(),
                          Alignment::Center);
        Drawing::drawText(screen, {inner.x, inner.y + 3, inner.width, 1},
                          "^o^ = 30 pts   <o> = 20 pts   /o\\ = 10 pts",
                          Style{}.withForeground(Color::BrightCyan()).withBackground(Color::Black()),
                          Alignment::Center);
        Drawing::drawText(screen, {inner.x, inner.y + 4, inner.width, 1},
                          "<=O=> OVNI Misterioso = 50-150 pts",
                          Style{}.withForeground(Color::BrightRed()).withBackground(Color::Black()),
                          Alignment::Center);
        Drawing::drawText(screen, {inner.x, inner.y + 6, inner.width, 1},
                          "Pulsa [ENTER] o [ESPACIO] para empezar",
                          Style{}.withForeground(Color::BrightGreen()).withBackground(Color::Black()).withBold(),
                          Alignment::Center);
        Drawing::drawText(screen, {inner.x, inner.y + 7, inner.width, 1},
                          "Pulsa [Q] o [ESC] para salir",
                          Style{}.withForeground(Color::White()).withBackground(Color::Black()).withDim(),
                          Alignment::Center);
    } else if (state_ == MarcianosState::Paused) {
        Drawing::drawText(screen, {inner.x, inner.y + 2, inner.width, 1},
                          "JUEGO EN PAUSA",
                          Style{}.withForeground(Color::BrightYellow()).withBackground(Color::Black()).withBold(),
                          Alignment::Center);
        Drawing::drawText(screen, {inner.x, inner.y + 4, inner.width, 1},
                          "Pulsa [P] para continuar",
                          Style{}.withForeground(Color::BrightGreen()).withBackground(Color::Black()),
                          Alignment::Center);
        Drawing::drawText(screen, {inner.x, inner.y + 5, inner.width, 1},
                          "Pulsa [R] para reiniciar  |  [Q] para salir",
                          Style{}.withForeground(Color::White()).withBackground(Color::Black()),
                          Alignment::Center);
    } else if (state_ == MarcianosState::WaveCleared) {
        Drawing::drawText(screen, {inner.x, inner.y + 3, inner.width, 1},
                          "¡OLEADA " + std::to_string(wave_) + " COMPLETADA!",
                          Style{}.withForeground(Color::BrightGreen()).withBackground(Color::Black()).withBold(),
                          Alignment::Center);
        Drawing::drawText(screen, {inner.x, inner.y + 5, inner.width, 1},
                          "Preparando oleada " + std::to_string(wave_ + 1) + "...",
                          Style{}.withForeground(Color::BrightCyan()).withBackground(Color::Black()),
                          Alignment::Center);
    } else if (state_ == MarcianosState::GameOver) {
        Drawing::drawText(screen, {inner.x, inner.y + 1, inner.width, 1},
                          "G A M E   O V E R",
                          Style{}.withForeground(Color::BrightRed()).withBackground(Color::Black()).withBold(),
                          Alignment::Center);
        Drawing::drawText(screen, {inner.x, inner.y + 3, inner.width, 1},
                          "Puntuación final: " + std::to_string(score_) +
                              "   (Oleada " + std::to_string(wave_) + ")",
                          Style{}.withForeground(Color::BrightWhite()).withBackground(Color::Black()).withBold(),
                          Alignment::Center);
        Drawing::drawText(screen, {inner.x, inner.y + 4, inner.width, 1},
                          "Mejor puntuación: " + std::to_string(highScore_),
                          Style{}.withForeground(Color::BrightYellow()).withBackground(Color::Black()),
                          Alignment::Center);
        Drawing::drawText(screen, {inner.x, inner.y + 6, inner.width, 1},
                          "Pulsa [ENTER] o [R] para volver a jugar",
                          Style{}.withForeground(Color::BrightGreen()).withBackground(Color::Black()).withBold(),
                          Alignment::Center);
        Drawing::drawText(screen, {inner.x, inner.y + 7, inner.width, 1},
                          "Pulsa [Q] o [ESC] para salir",
                          Style{}.withForeground(Color::White()).withBackground(Color::Black()).withDim(),
                          Alignment::Center);
    }
}

int runMarcianos() {
    cbitui::TerminalSession session(true);
    if (!session.isActive()) {
        std::cerr << "Error al iniciar la terminal: " << session.getError() << '\n';
        return 1;
    }

    cbitui::Input input;
    cbitui::Size termSize = cbitui::Terminal::getSize();
    cbitui::Screen screen(termSize.width, termSize.height);
    cbitui::Renderer renderer;

    MarcianosGame game;

    // Primer fotograma inmediato
    screen.clear();
    game.draw(screen);
    renderer.render(screen);

    using Clock = std::chrono::steady_clock;
    constexpr auto kFrameStep = std::chrono::milliseconds(33); // ~30 FPS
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

        if (dt >= 0.016 || inputReceived) {
            if (dt >= 0.016) {
                lastTick = tickNow;
                game.update(std::min(dt, 0.1));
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
