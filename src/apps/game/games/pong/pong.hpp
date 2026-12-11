// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#ifndef CBITA_GAME_PONG_HPP
#define CBITA_GAME_PONG_HPP

#include <cbitui/cbitui.hpp>

#include <deque>
#include <random>
#include <string_view>
#include <vector>

namespace cbita::games {

/**
 * @brief Estados posibles de una partida de Pong.
 */
enum class PongState {
    Title,
    Serving,
    Playing,
    Paused,
    GameOver
};

/**
 * @brief Modo de juego de Pong.
 */
enum class PongMode {
    VsCpu,
    TwoPlayers
};

/**
 * @brief Dificultad de la CPU en modo 1 jugador.
 */
enum class PongDifficulty {
    Easy = 0,
    Normal = 1,
    Hard = 2
};

/**
 * @brief Motor lógico y renderizado de Pong clásico sobre CbitUI.
 */
class PongGame {
public:
    static constexpr int kPlayWidth = 60;
    static constexpr int kPlayHeight = 18;
    static constexpr int kMinTermWidth = kPlayWidth + 2;   // 62
    static constexpr int kMinTermHeight = kPlayHeight + 6; // 24
    static constexpr int kPaddleHeight = 4;
    static constexpr int kWinScore = 7;

    explicit PongGame(PongMode initialMode = PongMode::VsCpu,
                      PongDifficulty initialDifficulty = PongDifficulty::Normal);

    /**
     * @brief Inicia una nueva partida con el modo y dificultad actuales.
     */
    void startMatch();

    /**
     * @brief Procesa un evento de teclado de CbitUI.
     */
    void handleKey(const cbitui::KeyEvent& keyEvent);

    /**
     * @brief Avanza la física y lógica de la partida en dt segundos.
     */
    void update(double dt);

    /**
     * @brief Dibuja el estado completo del juego sobre un Screen de CbitUI.
     */
    void draw(cbitui::Screen& screen) const;

    PongState state() const { return state_; }
    PongMode mode() const { return mode_; }
    PongDifficulty difficulty() const { return difficulty_; }
    bool shouldQuit() const { return quit_; }

    int leftScore() const { return leftScore_; }
    int rightScore() const { return rightScore_; }
    int rally() const { return rally_; }
    int bestRally() const { return bestRally_; }
    double leftPaddleY() const { return leftPaddleY_; }
    double rightPaddleY() const { return rightPaddleY_; }
    double ballX() const { return ballX_; }
    double ballY() const { return ballY_; }

private:
    struct TrailPoint {
        int x = 0;
        int y = 0;
    };

    void prepareServe(int direction);
    void launchBall();
    void updateCpu(double dt);
    void updateBall(double dt);
    void checkPaddleCollision(double prevX, double nextX);
    void scorePoint(bool leftScored);

    void drawHud(cbitui::Screen& screen, int x, int y) const;
    void drawPlayfield(cbitui::Screen& screen, int fieldX, int fieldY) const;
    void drawFooter(cbitui::Screen& screen, int x, int y) const;
    void drawOverlay(cbitui::Screen& screen, int fieldX, int fieldY) const;

    static const char* difficultyName(PongDifficulty diff);

    PongState state_ = PongState::Title;
    PongMode mode_ = PongMode::VsCpu;
    PongDifficulty difficulty_ = PongDifficulty::Normal;
    bool quit_ = false;

    int leftScore_ = 0;
    int rightScore_ = 0;
    int rally_ = 0;
    int bestRally_ = 0;
    int lastScorer_ = 0; // 1 = izquierda, 2 = derecha

    static constexpr int kLeftPaddleX = 2;
    static constexpr int kRightPaddleX = kPlayWidth - 3;

    double leftPaddleY_ = (kPlayHeight - kPaddleHeight) / 2.0;
    double rightPaddleY_ = (kPlayHeight - kPaddleHeight) / 2.0;

    double ballX_ = kPlayWidth / 2.0;
    double ballY_ = kPlayHeight / 2.0;
    double ballVx_ = 0.0;
    double ballVy_ = 0.0;
    double ballSpeed_ = 28.0;
    int serveDirection_ = 1;
    double serveTimer_ = 0.0;

    double cpuAimOffset_ = 0.0;
    double flashTimer_ = 0.0;
    std::deque<TrailPoint> trail_;
    std::mt19937 rng_;
};

/**
 * @brief Punto de entrada CLI del subcomando `game pong [1p|2p|help]`.
 */
int runPong(const std::vector<std::string_view>& args);

} // namespace cbita::games

#endif
