#pragma once

#include "audio.hpp"
#include "brand.hpp"
#include "core.hpp"
#include "renderer.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <string>
#include <vector>

class RacingGame final : public Game {
public:
    static constexpr Bounds kPlayfield{32, 116, 480, 534};

    RacingGame() : rng_(randomSeed()) { reset(); }

    void reset() override {
        playerX_ = 240.0f;
        playerY_ = 470.0f;
        obstacles_.clear();
        particles_.clear();
        elapsed_ = 0.0f;
        spawnTimer_ = 1.8f;
        starOffset_ = 0.0f;
        score_ = 0;
        overtakes_ = 0;
        crashTimer_ = 0.0f;
        started_ = false;
        paused_ = false;
        gameOver_ = false;
        crashing_ = false;
        seedGrid();
    }

    void update(float dt, const Input &input, Audio &audio) override {
        if (gameOver_) return;
        if (!started_) {
            if (input.confirmPressed()) started_ = true;
            return;
        }
        if (crashing_) {
            updateCrash(dt);
            return;
        }

        elapsed_ += dt;
        playerX_ += (input.right() - input.left()) * 285.0f * dt;
        playerY_ += (input.downKey() - input.up()) * 285.0f * dt;
        playerX_ = std::max(20.0f, std::min(460.0f, playerX_));
        playerY_ = std::max(210.0f, std::min(486.0f, playerY_));
        starOffset_ += obstacleSpeed() * 0.22f * dt;
        if (starOffset_ >= 32.0f) starOffset_ -= 32.0f;

        spawnTimer_ -= dt;
        if (spawnTimer_ <= 0.0f) {
            spawnPack();
            spawnTimer_ += std::max(0.95f, 1.75f - (level() - 1) * 0.08f);
        }
        updateTraffic(dt);

        const float left = playerX_ - 14.0f;
        const float top = playerY_ + 10.0f;
        for (auto &car : obstacles_) {
            if (car.crashed) continue;
            if (left + 28.0f > car.x && left < car.x + 32.0f &&
                top + 28.0f > car.y && top < car.y + 48.0f) {
                beginCrash(car, audio);
                break;
            }
        }
        score_ = static_cast<int>(elapsed_ * 10.0f) + overtakes_ * 100;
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
            if (!car.crashed) {
                drawCar(renderer, left + static_cast<int>(car.x), top + static_cast<int>(car.y),
                        car.color, false);
            }
        }
        if (crashing_) {
            const int rotation = static_cast<int>(crashTimer_ * 12.0f) % 4;
            drawCar(renderer, left + static_cast<int>(crashOtherX_),
                    top + static_cast<int>(crashOtherY_), crashOtherColor_, false, rotation);
            drawCar(renderer, left + static_cast<int>(playerX_) - 16,
                    top + static_cast<int>(playerY_), 0xe34b59, true, (rotation + 1) % 4);
            for (const auto &particle : particles_) {
                renderer.rect(left + static_cast<int>(particle.x), top + static_cast<int>(particle.y),
                              3, 3, particle.color);
            }
        } else {
            drawCar(renderer, left + static_cast<int>(playerX_) - 16,
                    top + static_cast<int>(playerY_), 0xe34b59, true);
        }

        constexpr int side = 552;
        renderer.text("SCORE", side, 112, 2, 0x8994bd);
        renderer.text(std::to_string(score_), side, 140, 3, 0xf4f4f4);
        renderer.text("BEST", side, 196, 2, 0x8994bd);
        renderer.text(std::to_string(best_), side, 224, 3, 0xf4f4f4);
        renderer.text("SPEED", side, 280, 2, 0x8994bd);
        renderer.text(std::to_string(level()), side, 308, 3, 0xf4f4f4);
        renderer.text("POSITION", side, 364, 2, 0x8994bd);
        renderer.text(std::to_string(position()) + "/" + std::to_string(obstacles_.size() + 1),
                      side, 392, 3, 0xf4f4f4);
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
        float targetX;
        float speed;
        float laneTimer;
        Pixel color;
        bool counted = false;
        bool crashed = false;
    };

    struct Particle {
        float x;
        float y;
        float dx;
        float dy;
        float life;
        Pixel color;
    };

    int level() const { return static_cast<int>(elapsed_ / 12.0f) + 1; }
    float obstacleSpeed() const { return std::min(310.0f, 150.0f + (level() - 1) * 18.0f); }
    static float laneX(int lane) { return static_cast<float>(lane * 120 + 44); }

    int position() const {
        return 1 + static_cast<int>(std::count_if(obstacles_.begin(), obstacles_.end(),
            [this](const Car &car) { return !car.crashed && car.y < playerY_; }));
    }

    float trafficSpeed() {
        std::uniform_real_distribution<float> pick(0.88f, 1.05f);
        return obstacleSpeed() * pick(rng_);
    }

    float nextLaneChange() {
        std::uniform_real_distribution<float> pick(2.0f, 6.0f);
        return pick(rng_);
    }

    void seedGrid() {
        static constexpr Pixel colors[] = {0xe34b59, 0xf39c35, 0xf1d34a, 0x57c95b, 0x4269e1, 0xaa66d8};
        std::uniform_int_distribution<int> colorPick(0, 5);
        for (int index = 0; index < 16; ++index) {
            const int lane = index % 4;
            const float x = laneX(lane);
            const bool behind = index >= 8;
            const int row = behind ? (index - 8) / 4 : index / 4;
            const float y = behind ? 570.0f + row * 100.0f + (lane % 2) * 10.0f
                                   : 340.0f - row * 100.0f + (lane % 2) * 10.0f;
            const float speed = trafficSpeed() * (behind ? 0.90f : 1.0f);
            obstacles_.push_back({x, y, x, speed, nextLaneChange(), colors[colorPick(rng_)]});
        }
    }

    void spawnPack() {
        static constexpr Pixel colors[] = {0xe34b59, 0xf39c35, 0xf1d34a, 0x57c95b, 0x4269e1, 0xaa66d8};
        std::array<int, 4> lanes{0, 1, 2, 3};
        std::shuffle(lanes.begin(), lanes.end(), rng_);
        std::uniform_int_distribution<int> countPick(1, 3);
        std::uniform_int_distribution<int> colorPick(0, 5);
        const int count = countPick(rng_);
        for (int i = 0; i < count; ++i) {
            const float x = laneX(lanes[i]);
            obstacles_.push_back({x, 620.0f + i * 10.0f, x, trafficSpeed(), nextLaneChange(),
                                  colors[colorPick(rng_)]});
        }
    }

    bool laneAvailable(const Car &car, float targetX) const {
        for (const auto &other : obstacles_) {
            if (&other == &car || other.crashed) continue;
            if (std::fabs(other.y - car.y) < 64.0f &&
                (std::fabs(other.x - targetX) < 42.0f ||
                 std::fabs(other.targetX - targetX) < 42.0f)) {
                return false;
            }
        }
        return true;
    }

    void separateTraffic() {
        for (int pass = 0; pass < 4; ++pass) {
            for (std::size_t i = 0; i < obstacles_.size(); ++i) {
                for (std::size_t j = i + 1; j < obstacles_.size(); ++j) {
                    Car &first = obstacles_[i];
                    Car &second = obstacles_[j];
                    if (first.crashed || second.crashed) continue;
                    if (std::fabs(first.x - second.x) >= 34.0f ||
                        std::fabs(first.y - second.y) >= 52.0f) continue;
                    Car &ahead = first.y < second.y ? first : second;
                    Car &behind = first.y < second.y ? second : first;
                    behind.y = ahead.y + 52.0f;
                    behind.speed = std::min(behind.speed, ahead.speed);
                    behind.laneTimer = std::min(behind.laneTimer, 0.35f);
                }
            }
        }
    }

    void updateTraffic(float dt) {
        for (auto &car : obstacles_) {
            const float previousY = car.y;
            car.y -= car.speed * dt;
            if (car.x < car.targetX) car.x = std::min(car.targetX, car.x + 65.0f * dt);
            else if (car.x > car.targetX) car.x = std::max(car.targetX, car.x - 65.0f * dt);
            car.laneTimer -= dt;
            if (car.laneTimer <= 0.0f && car.y > -20.0f && car.y < 520.0f) {
                std::array<int, 4> lanes{0, 1, 2, 3};
                std::shuffle(lanes.begin(), lanes.end(), rng_);
                car.targetX = car.x;
                for (int lane : lanes) {
                    const float candidate = laneX(lane);
                    if (laneAvailable(car, candidate)) {
                        car.targetX = candidate;
                        break;
                    }
                }
                car.laneTimer = nextLaneChange();
            }
            if (!car.counted && previousY <= playerY_ + 56.0f && car.y > playerY_ + 56.0f) {
                car.counted = true;
                ++overtakes_;
            }
        }
        separateTraffic();
        obstacles_.erase(std::remove_if(obstacles_.begin(), obstacles_.end(),
                                        [](const Car &car) { return car.y < -80.0f; }),
                         obstacles_.end());
    }

    void beginCrash(Car &car, Audio &audio) {
        crashing_ = true;
        crashTimer_ = 0.0f;
        crashDirection_ = playerX_ < car.x + 16.0f ? -1.0f : 1.0f;
        crashOtherX_ = car.x;
        crashOtherY_ = car.y;
        crashOtherColor_ = car.color;
        car.crashed = true;
        audio.play(Sfx::Crash);
        std::uniform_real_distribution<float> velocity(-125.0f, 125.0f);
        for (int i = 0; i < 24; ++i) {
            const Pixel color = i % 3 == 0 ? 0xf39c35 : (i % 2 == 0 ? 0x8994bd : 0x5c668e);
            particles_.push_back({playerX_, playerY_ + 20.0f, velocity(rng_), velocity(rng_),
                                  0.5f + (i % 5) * 0.1f, color});
        }
    }

    void updateCrash(float dt) {
        crashTimer_ += dt;
        starOffset_ += obstacleSpeed() * 0.12f * dt;
        if (starOffset_ >= 32.0f) starOffset_ -= 32.0f;
        playerX_ += crashDirection_ * 125.0f * dt;
        playerY_ += 85.0f * dt;
        crashOtherX_ -= crashDirection_ * 90.0f * dt;
        crashOtherY_ += 70.0f * dt;
        for (auto &particle : particles_) {
            particle.x += particle.dx * dt;
            particle.y += particle.dy * dt;
            particle.life -= dt;
        }
        particles_.erase(std::remove_if(particles_.begin(), particles_.end(),
                                        [](const Particle &particle) { return particle.life <= 0.0f; }),
                         particles_.end());
        if (crashTimer_ >= 1.1f) gameOver_ = true;
    }

    static void drawBackdrop(Renderer &renderer) {
        for (int i = 0; i < 26; ++i) {
            renderer.rect((i * 149 + 17) % kScreenWidth, (i * 79 + 13) % kScreenHeight, 2, 2, 0x252c4b);
        }
    }

    static void drawCar(Renderer &renderer, int x, int y, Pixel body, bool player, int rotation = 0) {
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
                int dx = column * 2;
                int dy = row * 2;
                if (rotation == 1) { dx = (23 - row) * 2; dy = column * 2; }
                else if (rotation == 2) { dx = (15 - column) * 2; dy = (23 - row) * 2; }
                else if (rotation == 3) { dx = row * 2; dy = (15 - column) * 2; }
                const int px = x + dx;
                const int py = y + dy;
                if (px < 32 || px + 2 > 512 || py < kPlayfield.top ||
                    py + 2 > kPlayfield.top + kPlayfield.height) continue;
                renderer.rect(px, py, 2, 2, color);
            }
        }
    }

    std::vector<Car> obstacles_;
    std::vector<Particle> particles_;
    std::mt19937 rng_;
    float playerX_ = 240.0f;
    float playerY_ = 470.0f;
    float elapsed_ = 0.0f;
    float spawnTimer_ = 1.8f;
    float starOffset_ = 0.0f;
    float crashTimer_ = 0.0f;
    float crashDirection_ = 1.0f;
    float crashOtherX_ = 0.0f;
    float crashOtherY_ = 0.0f;
    Pixel crashOtherColor_ = 0xbec6df;
    int score_ = 0;
    int best_ = 0;
    int overtakes_ = 0;
    bool started_ = false;
    bool paused_ = false;
    bool gameOver_ = false;
    bool crashing_ = false;
};
