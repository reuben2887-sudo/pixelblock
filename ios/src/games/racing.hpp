#pragma once

#include "audio.hpp"
#include "brand.hpp"
#include "core.hpp"
#include "renderer.hpp"

#include <algorithm>
#include <array>
#include <random>
#include <string>
#include <vector>

class RacingGame final : public Game {
public:
    static constexpr Bounds kPlayfield{32, 90, 480, 560};

    RacingGame() : rng_(randomSeed()) { reset(); }

    void reset() override {
        playerX_ = 240.0f;
        playerY_ = 470.0f;
        obstacles_.clear();
        elapsed_ = 0.0f;
        spawnTimer_ = 0.6f;
        starOffset_ = 0.0f;
        score_ = 0;
        started_ = false;
        paused_ = false;
        gameOver_ = false;
    }

    void update(float dt, const Input &input, Audio &audio) override {
        if (gameOver_) return;
        if (!started_) {
            if (input.confirmPressed()) started_ = true;
            return;
        }
        elapsed_ += dt;
        playerX_ += (input.right() - input.left()) * 285.0f * dt;
        playerY_ += (input.downKey() - input.up()) * 285.0f * dt;
        playerX_ = std::max(20.0f, std::min(460.0f, playerX_));
        playerY_ = std::max(210.0f, std::min(490.0f, playerY_));
        starOffset_ += obstacleSpeed() * 0.22f * dt;
        if (starOffset_ >= 32.0f) starOffset_ -= 32.0f;

        spawnTimer_ -= dt;
        if (spawnTimer_ <= 0.0f) {
            spawnRow();
            spawnTimer_ += std::max(0.46f, 0.9f - (level() - 1) * 0.045f);
        }
        for (auto &car : obstacles_) car.y += obstacleSpeed() * dt;
        obstacles_.erase(std::remove_if(obstacles_.begin(), obstacles_.end(),
                                        [](const Car &car) { return car.y > 620.0f; }),
                         obstacles_.end());

        const float left = playerX_ - 14.0f;
        const float top = playerY_ + 10.0f;
        for (auto &car : obstacles_) {
            if (left + 28.0f > car.x && left < car.x + 32.0f &&
                top + 28.0f > car.y && top < car.y + 48.0f) {
                gameOver_ = true;
                audio.play(Sfx::Crash);
                break;
            }
        }
        score_ = static_cast<int>(elapsed_ * 10.0f);
        best_ = std::max(best_, score_);
    }

    void render(Renderer &renderer) override {
        renderer.clear();
        drawBackdrop(renderer);
        renderer.text(brand::kGameTitles[3], 32, 20, 4, 0xf4e99b);
        renderer.text("8BIT", 635, 29, 2, 0x8994bd);

        constexpr int left = kPlayfield.left;
        constexpr int top = kPlayfield.top;
        renderer.rect(left - 6, top - 6, kPlayfield.width + 12, kPlayfield.height + 12, 0x5c668e);
        renderer.rect(left - 2, top - 2, kPlayfield.width + 4, kPlayfield.height + 4, 0x090b16);
        renderer.rect(left, top, kPlayfield.width, kPlayfield.height, 0x11162a);
        renderer.rect(left + 8, top, 4, kPlayfield.height, 0x252c4b);
        renderer.rect(left + kPlayfield.width - 12, top, 4, kPlayfield.height, 0x252c4b);
        for (int lane = 1; lane < 4; ++lane) {
            for (int y = -64; y < kPlayfield.height; y += 64) {
                const int stripeY = y + static_cast<int>(starOffset_ * 2.0f) % 64;
                if (stripeY >= 0 && stripeY + 28 <= kPlayfield.height) {
                    renderer.rect(left + lane * 120 - 2, top + stripeY, 4, 28, 0x5c668e);
                }
            }
        }
        for (const auto &car : obstacles_) {
            drawCar(renderer, left + static_cast<int>(car.x), top + static_cast<int>(car.y),
                    car.color, false);
        }
        drawCar(renderer, left + static_cast<int>(playerX_) - 16,
                top + static_cast<int>(playerY_), 0xe34b59, true);

        constexpr int side = 552;
        renderer.text("SCORE", side, 112, 2, 0x8994bd);
        renderer.text(std::to_string(score_), side, 140, 3, 0xf4f4f4);
        renderer.text("BEST", side, 196, 2, 0x8994bd);
        renderer.text(std::to_string(best_), side, 224, 3, 0xf4f4f4);
        renderer.text("SPEED", side, 280, 2, 0x8994bd);
        renderer.text(std::to_string(level()), side, 308, 3, 0xf4f4f4);
        renderer.text("ARROWS/WASD", side, 500, 2, 0xbec6df);
        renderer.text("DRIVE", side, 526, 2, 0xbec6df);

        if (!started_) renderer.overlay("READY", "PRESS SPACE", 0xf4e99b, kPlayfield);
        else if (gameOver_) renderer.overlay("GAME OVER", "PRESS R TO RESTART", 0xe34b59, kPlayfield);
    }

    Bounds playfield() const override { return kPlayfield; }
    bool paused() const override { return paused_; }
    void togglePause() override { if (started_ && !gameOver_) paused_ = !paused_; }
    bool gameOver() const override { return gameOver_; }

private:
    struct Car {
        float x;
        float y;
        Pixel color;
    };

    int level() const { return static_cast<int>(elapsed_ / 12.0f) + 1; }
    float obstacleSpeed() const { return std::min(310.0f, 150.0f + (level() - 1) * 18.0f); }

    static void drawBackdrop(Renderer &renderer) {
        for (int i = 0; i < 26; ++i) {
            renderer.rect((i * 149 + 17) % kScreenWidth, (i * 79 + 13) % kScreenHeight, 2, 2, 0x252c4b);
        }
    }

    static void drawCar(Renderer &renderer, int x, int y, Pixel body, bool player) {
        static constexpr const char *sprite[] = {
            "......#@@#......",
            "..############..",
            "......#@@#......",
            ".....#@@@@#.....",
            "..TB..#@@#..BT.",
            "..TB..#@@#..BT.",
            "......#@@#......",
            ".....#@@@@#.....",
            "....#@@YY@@#....",
            "...#W@@CC@@W#...",
            "..#W@@CCCC@@W#..",
            "..#W@@CCCC@@W#..",
            "....#@@@@@@#....",
            "..TB..#@@#..BT.",
            "..TB..#@@#..BT.",
            ".....#@@@@#.....",
            "....#@@@@@@#....",
            "....#@@@@@@#....",
            ".....#@@@@#.....",
            ".....#@@@@#.....",
            "....#@@@@@@#....",
            "......#@@#......",
            "....########....",
            "..############.."
        };
        for (int row = 0; row < 24; ++row) {
            for (int column = 0; column < 16; ++column) {
                const char pixel = sprite[row][column];
                if (pixel == '.') continue;
                Pixel color = body;
                if (pixel == '#' || pixel == 'W') color = player ? 0xf4f4f4 : 0xbec6df;
                if (pixel == 'T') color = 0x8994bd;
                if (pixel == 'B') color = player ? 0x4269e1 : 0x8994bd;
                if (pixel == 'C') color = 0x252c4b;
                if (pixel == 'Y') color = player ? 0xf1d34a : body;
                const int px = x + column * 2;
                const int py = y + row * 2;
                if (px < 32 || px + 2 > 512 || py < 90 || py + 2 > 650) continue;
                renderer.rect(px, py, 2, 2, color);
            }
        }
    }

    void spawnRow() {
        static constexpr Pixel colors[] = {0xe34b59, 0xf39c35, 0xf1d34a, 0x57c95b, 0x4269e1, 0xaa66d8};
        std::uniform_int_distribution<int> gapPick(0, 7);
        std::uniform_int_distribution<int> colorPick(0, 5);
        std::uniform_real_distribution<float> presence(0.0f, 1.0f);
        const int gapStart = gapPick(rng_);
        const Pixel color = colors[colorPick(rng_)];
        bool any = false;
        for (int column = 0; column < 10; ++column) {
            if (column >= gapStart && column < gapStart + 3) continue;
            if (presence(rng_) < 0.62f) {
                obstacles_.push_back({static_cast<float>(column * 48 + 8), -50.0f, color});
                any = true;
            }
        }
        if (!any) obstacles_.push_back({static_cast<float>((gapStart == 0 ? 9 : 0) * 48 + 8), -50.0f, color});
    }

    std::vector<Car> obstacles_;
    std::mt19937 rng_;
    float playerX_ = 240.0f;
    float playerY_ = 470.0f;
    float elapsed_ = 0.0f;
    float spawnTimer_ = 0.6f;
    float starOffset_ = 0.0f;
    int score_ = 0;
    int best_ = 0;
    bool started_ = false;
    bool paused_ = false;
    bool gameOver_ = false;
};
