#pragma once

#include "audio.hpp"
#include "brand.hpp"
#include "core.hpp"
#include "renderer.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

class BreakoutGame final : public Game {
public:
    static constexpr Bounds kPlayfield{32, 116, 480, 534};

    BreakoutGame() { reset(); }

    void reset() override {
        score_ = 0;
        level_ = 1;
        lives_ = 3;
        paused_ = false;
        gameOver_ = false;
        won_ = false;
        paddleX_ = 240.0f;
        setupBricks();
        resetBall();
    }

    void update(float dt, const Input &input, Audio &audio) override {
        if (gameOver_ || won_) {
            if (input.confirmPressed()) reset();
            return;
        }
        if (!launched_) {
            if (input.confirmPressed()) {
                launched_ = true;
                ballDX_ = 160.0f;
                ballDY_ = -std::min(300.0f, 220.0f + level_ * 6.0f);
            }
            resetBallPosition();
            return;
        }

        paddleX_ += (input.right() - input.left()) * 350.0f * dt;
        paddleX_ = std::max(47.0f, std::min(433.0f, paddleX_));

        const float previousX = ballX_;
        const float previousY = ballY_;
        ballX_ += ballDX_ * dt;
        ballY_ += ballDY_ * dt;

        if (ballX_ <= 0.0f) { ballX_ = 0.0f; ballDX_ = std::abs(ballDX_); }
        if (ballX_ + 10.0f >= 480.0f) { ballX_ = 470.0f; ballDX_ = -std::abs(ballDX_); }
        if (ballY_ <= 0.0f) { ballY_ = 0.0f; ballDY_ = std::abs(ballDY_); }

        const float paddleLeft = paddleX_ - 41.0f;
        if (ballDY_ > 0.0f && previousY + 10.0f <= 500.0f && ballY_ + 10.0f >= 500.0f &&
            ballX_ + 10.0f >= paddleLeft && ballX_ <= paddleLeft + 82.0f) {
            ballY_ = 490.0f;
            float offset = (ballX_ + 5.0f - paddleX_) / 41.0f;
            offset = std::max(-0.88f, std::min(0.88f, offset));
            const float speed = std::min(410.0f, __builtin_sqrtf(ballDX_ * ballDX_ + ballDY_ * ballDY_) * 1.012f);
            ballDX_ = offset * speed * 0.9f;
            if (std::abs(ballDX_) < 45.0f) ballDX_ = ballDX_ < 0.0f ? -45.0f : 45.0f;
            ballDY_ = -__builtin_sqrtf(std::max(1.0f, speed * speed - ballDX_ * ballDX_));
        }

        for (auto &brick : bricks_) {
            if (!brick.alive || ballX_ + 10.0f < brick.x || ballX_ > brick.x + brick.width ||
                ballY_ + 10.0f < brick.y || ballY_ > brick.y + brick.height) continue;
            brick.alive = false;
            --remaining_;
            score_ += brick.points;
            best_ = std::max(best_, score_);
            audio.play(Sfx::BrickHit);
            if (previousY + 10.0f <= brick.y && ballDY_ > 0.0f) ballDY_ = -std::abs(ballDY_);
            else if (previousY >= brick.y + brick.height && ballDY_ < 0.0f) ballDY_ = std::abs(ballDY_);
            else if (previousX + 10.0f <= brick.x && ballDX_ > 0.0f) ballDX_ = -std::abs(ballDX_);
            else if (previousX >= brick.x + brick.width && ballDX_ < 0.0f) ballDX_ = std::abs(ballDX_);
            else ballDY_ = -ballDY_;
            break;
        }

        if (remaining_ == 0) {
            if (level_ == kLevelCount) {
                won_ = true;
            } else {
                ++level_;
                setupBricks();
                resetBall();
            }
            return;
        }

        if (ballY_ > 534.0f) {
            --lives_;
            if (lives_ <= 0) {
                gameOver_ = true;
                audio.play(Sfx::GameOver);
            }
            resetBall();
        }
    }

    void render(Renderer &renderer) override {
        renderer.clear();
        drawBackdrop(renderer);
        renderer.text(brand::kGameTitles[1], 32, 20, 4, 0xf4e99b);
        renderer.text("8BIT", 635, 29, 2, 0x8994bd);

        constexpr int left = kPlayfield.left;
        constexpr int top = kPlayfield.top;
        renderer.rect(left - 6, top - 6, kPlayfield.width + 12, kPlayfield.height + 12, 0x5c668e);
        renderer.rect(left - 2, top - 2, kPlayfield.width + 4, kPlayfield.height + 4, 0x090b16);
        renderer.rect(left, top, kPlayfield.width, kPlayfield.height, 0x11162a);
        for (int y = 32; y < kPlayfield.height; y += 32) renderer.rect(left, top + y, kPlayfield.width, 1, 0x171d33);

        for (const auto &brick : bricks_) {
            if (brick.alive) renderer.block(left + static_cast<int>(brick.x), top + static_cast<int>(brick.y),
                                            brick.width, brick.height, brick.color);
        }
        renderer.block(left + static_cast<int>(paddleX_) - 41, top + 500, 82, 12, 0xf1d34a);
        renderer.block(left + static_cast<int>(ballX_), top + static_cast<int>(ballY_), 10, 10, 0xf4f4f4);

        constexpr int side = 552;
        renderer.text("SCORE", side, 112, 2, 0x8994bd);
        renderer.text(std::to_string(score_), side, 140, 3, 0xf4f4f4);
        renderer.text("BEST", side, 188, 2, 0x8994bd);
        renderer.text(std::to_string(best_), side, 216, 3, 0xf4f4f4);
        renderer.text("LIVES", side, 264, 2, 0x8994bd);
        renderer.text(std::to_string(lives_), side, 292, 3, 0xf4f4f4);
        renderer.text("LEVEL", side, 340, 2, 0x8994bd);
        renderer.text(std::to_string(level_) + "/" + std::to_string(kLevelCount), side, 368, 3, 0xf4f4f4);
        renderer.text("BRICKS", side, 416, 2, 0x8994bd);
        renderer.text(std::to_string(remaining_), side, 444, 3, 0xf4f4f4);
        renderer.text("ARROWS MOVE", side, 512, 2, 0xbec6df);
        renderer.text("SPACE LAUNCH", side, 540, 2, 0xbec6df);

        if (gameOver_) renderer.overlay("GAME OVER", "PRESS R TO RESTART", 0xe34b59, kPlayfield);
        else if (won_) renderer.overlay("ALL 12 CLEAR", "PRESS R TO PLAY AGAIN", 0xf4e99b, kPlayfield);
        else if (!launched_) renderer.overlay("LEVEL " + std::to_string(level_), "PRESS SPACE", 0xf4e99b, kPlayfield);
    }

    Bounds playfield() const override { return kPlayfield; }
    bool paused() const override { return paused_; }
    void togglePause() override { if (!gameOver_ && !won_) paused_ = !paused_; }
    bool gameOver() const override { return gameOver_; }

private:
    struct Brick {
        float x;
        float y;
        int width;
        int height;
        int points;
        Pixel color;
        bool alive;
    };

    static void drawBackdrop(Renderer &renderer) {
        for (int i = 0; i < 26; ++i) {
            renderer.rect((i * 149 + 17) % kScreenWidth, (i * 79 + 13) % kScreenHeight, 2, 2, 0x252c4b);
        }
    }

    void setupBricks() {
        static constexpr Pixel colors[] = {0xe34b59, 0xf39c35, 0xf1d34a, 0x57c95b, 0x22c7d6, 0xaa66d8};
        bricks_.clear();
        remaining_ = 0;
        const int rows = std::min(10, 3 + (level_ + 1) / 2);
        for (int row = 0; row < rows; ++row) {
            for (int column = 0; column < 8; ++column) {
                bool present = true;
                switch (level_) {
                    case 2:
                        present = !((row == 0 || row == rows - 1) && (column == 0 || column == 7));
                        break;
                    case 3:
                        present = (row + column) % 5 != 0;
                        break;
                    case 4:
                        present = column % 3 != 0;
                        break;
                    case 5:
                        present = row < 4 ? (column >= row && column < 8 - row) : true;
                        break;
                    case 6:
                        present = (row + column) % 2 == 0;
                        break;
                    case 8:
                        present = row % 2 == 0 || (column > 0 && column < 7);
                        break;
                    case 9:
                        present = row >= 4 || (column >= 2 && column <= 5);
                        break;
                    case 10: {
                        const int dx = column < 4 ? 3 - column : column - 4;
                        const int dy = row < 4 ? 4 - row : row - 4;
                        present = dx * dx + dy * dy <= 16;
                        break;
                    }
                    case 11:
                        present = (row + column) % 4 != 0;
                        break;
                    default:
                        break;
                }
                if (!present) continue;
                bricks_.push_back({static_cast<float>(18 + column * 56), static_cast<float>(44 + row * 24),
                                   52, 18, (rows - row) * 10, colors[row], true});
                ++remaining_;
            }
        }
    }

    void resetBallPosition() {
        ballX_ = paddleX_ - 5.0f;
        ballY_ = 487.0f;
    }

    void resetBall() {
        launched_ = false;
        ballDX_ = 0.0f;
        ballDY_ = 0.0f;
        resetBallPosition();
    }

    static constexpr int kLevelCount = 12;

    std::vector<Brick> bricks_;
    float paddleX_ = 240.0f;
    float ballX_ = 235.0f;
    float ballY_ = 513.0f;
    float ballDX_ = 0.0f;
    float ballDY_ = 0.0f;
    int score_ = 0;
    int best_ = 0;
    int lives_ = 3;
    int level_ = 1;
    int remaining_ = 0;
    bool launched_ = false;
    bool paused_ = false;
    bool gameOver_ = false;
    bool won_ = false;
};
