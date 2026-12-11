// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GAME_MARCIANOS_HPP
#define CBITA_GAME_MARCIANOS_HPP

#include <cbitui/cbitui.hpp>

#include <random>
#include <vector>

namespace cbita::games {

/**
 * @brief Estados posibles de una partida de Marcianos (Space Invaders).
 */
enum class MarcianosState {
    Title,
    Playing,
    Paused,
    WaveCleared,
    GameOver
};

/**
 * @brief Motor lógico y renderizado de Space Invaders ("Marcianos") sobre CbitUI.
 */
class MarcianosGame {
public:
    static constexpr int kPlayWidth = 60;
    static constexpr int kPlayHeight = 18;
    static constexpr int kMinTermWidth = kPlayWidth + 2;   // 62
    static constexpr int kMinTermHeight = kPlayHeight + 6; // 24

    MarcianosGame();

    /**
     * @brief Reinicia completamente la partida (puntuación, vidas, oleada 1).
     */
    void reset();

    /**
     * @brief Procesa un evento de teclado de CbitUI.
     */
    void handleKey(const cbitui::KeyEvent& keyEvent);

    /**
     * @brief Avanza la simulación física y lógica del juego en dt segundos.
     */
    void update(double dt);

    /**
     * @brief Dibuja el estado completo del juego sobre un Screen de CbitUI.
     */
    void draw(cbitui::Screen& screen) const;

    MarcianosState state() const { return state_; }
    bool shouldQuit() const { return quit_; }
    int score() const { return score_; }
    int highScore() const { return highScore_; }
    int lives() const { return lives_; }
    int wave() const { return wave_; }
    int aliveAliens() const;
    int playerX() const { return playerX_; }

private:
    struct Alien {
        int x = 0;
        int y = 0;
        int row = 0;
        int points = 10;
        bool alive = true;
    };

    struct Bullet {
        double x = 0.0;
        double y = 0.0;
        double vy = 0.0;
        bool fromPlayer = true;
        bool active = true;
    };

    struct Explosion {
        int x = 0;
        int y = 0;
        double timer = 0.0;
        cbitui::Color color = cbitui::Color::BrightYellow();
    };

    struct Ufo {
        double x = 0.0;
        int dir = 1;
        bool active = false;
        int points = 100;
    };

    struct BunkerCell {
        int x = 0;
        int y = 0;
        int hp = 3;
    };

    void startWave(int waveNumber);
    void spawnAliens();
    void spawnBunkers();
    void firePlayerBullet();
    void fireEnemyBullet();
    void updateAliens(double dt);
    void updateBullets(double dt);
    void updateUfo(double dt);
    void updateExplosions(double dt);
    void damagePlayer();
    void addExplosion(int x, int y, cbitui::Color color);
    void addScore(int points);

    void drawHud(cbitui::Screen& screen, int originX, int originY) const;
    void drawPlayfield(cbitui::Screen& screen, int fieldX, int fieldY) const;
    void drawFooter(cbitui::Screen& screen, int originX, int originY) const;
    void drawOverlay(cbitui::Screen& screen, int fieldX, int fieldY) const;

    MarcianosState state_ = MarcianosState::Title;
    bool quit_ = false;

    int score_ = 0;
    int highScore_ = 0;
    int lives_ = 3;
    int wave_ = 1;

    // Nave del jugador
    int playerX_ = (kPlayWidth - 5) / 2;
    static constexpr int kPlayerWidth = 5;
    static constexpr int kPlayerY = kPlayHeight - 1;
    double fireCooldown_ = 0.0;
    double invulnerableTimer_ = 0.0;

    // Oleada de marcianos
    std::vector<Alien> aliens_;
    int alienDir_ = 1;
    double alienMoveTimer_ = 0.0;
    double enemyFireTimer_ = 1.0;
    bool animFrame_ = false;

    // OVNI bonus
    Ufo ufo_{};
    double ufoSpawnTimer_ = 12.0;

    // Proyectiles, escudos y explosiones
    std::vector<Bullet> bullets_;
    std::vector<BunkerCell> bunkers_;
    std::vector<Explosion> explosions_;

    double stateBannerTimer_ = 0.0;
    std::mt19937 rng_;
};

/**
 * @brief Inicia la sesión interactiva de terminal con CbitUI y ejecuta Marcianos.
 *
 * @return 0 si terminó correctamente, 1 si no hay terminal interactiva.
 */
int runMarcianos();

} // namespace cbita::games

#endif
