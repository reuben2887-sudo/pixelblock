#pragma once

#include "aircraft.hpp"
#include "audio.hpp"
#include "brand.hpp"
#include "core.hpp"
#include "renderer.hpp"

#include <algorithm>
#include <array>
#include <random>
#include <string>
#include <vector>

class AirfightGame final : public Game {
public:
    static constexpr Bounds kPlayfield{32, 116, 480, 534};

    AirfightGame() : rng_(randomSeed()) { reset(); }

    void reset() override {
        bullets_.clear();
        enemies_.clear();
        particles_.clear();
        playerX_ = 240.0f;
        playerY_ = 460.0f;
        elapsed_ = 0.0f;
        shootTimer_ = 0.0f;
        spawnTimer_ = 0.8f;
        starts_ = 3;
        kills_ = 0;
        score_ = 0;
        invulnerable_ = 0.0f;
        starOffset_ = 0.0f;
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
        invulnerable_ = std::max(0.0f, invulnerable_ - dt);
        playerX_ += (input.right() - input.left()) * 290.0f * dt;
        playerY_ += (input.downKey() - input.up()) * 290.0f * dt;
        playerX_ = std::max(20.0f, std::min(460.0f, playerX_));
        playerY_ = std::max(240.0f, std::min(470.0f, playerY_));
        starOffset_ += 40.0f * dt;
        if (starOffset_ >= 32.0f) starOffset_ -= 32.0f;

        shootTimer_ -= dt;
        if (shootTimer_ <= 0.0f) {
            bullets_.push_back({playerX_ - 2.0f, playerY_ - 4.0f, -390.0f, false, true});
            shootTimer_ += 0.27f;
        }
        spawnTimer_ -= dt;
        if (spawnTimer_ <= 0.0f) {
            spawnEnemies();
            spawnTimer_ += std::max(0.62f, 1.38f - (level() - 1) * 0.07f);
        }

        for (auto &enemy : enemies_) {
            enemy.y += (68.0f + (level() - 1) * 11.0f) * dt;
            enemy.x += enemy.vx * dt;
            if (enemy.x < 4.0f || enemy.x > 412.0f) enemy.vx = -enemy.vx;
            enemy.x = std::max(4.0f, std::min(412.0f, enemy.x));
            enemy.shootTimer -= dt;
            if (enemy.shootTimer <= 0.0f && enemy.y > 30.0f && enemy.y < 440.0f) {
                bullets_.push_back({enemy.x + 14.0f, enemy.y + 48.0f,
                                    165.0f + (level() - 1) * 10.0f, true, true});
                std::uniform_real_distribution<float> nextShot(1.7f, 3.0f);
                enemy.shootTimer = nextShot(rng_);
            }
        }
        for (auto &bullet : bullets_) bullet.y += bullet.vy * dt;
        for (auto &particle : particles_) {
            particle.x += particle.dx * dt;
            particle.y += particle.dy * dt;
            particle.life -= dt;
        }

        for (auto &bullet : bullets_) {
            if (bullet.enemy || !bullet.alive) continue;
            for (auto &enemy : enemies_) {
                if (!enemy.alive) continue;
                if (bullet.x + 4.0f > enemy.x && bullet.x < enemy.x + 32.0f &&
                    bullet.y + 10.0f > enemy.y && bullet.y < enemy.y + 32.0f) {
                    bullet.alive = false;
                    enemy.alive = false;
                    ++kills_;
                    score_ = kills_ * 100 + static_cast<int>(elapsed_ * 5.0f);
                    best_ = std::max(best_, score_);
                    explode(enemy.x + 16.0f, enemy.y + 16.0f, enemy.color);
                    audio.play(Sfx::BrickHit);
                    break;
                }
            }
        }

        if (invulnerable_ <= 0.0f) {
            for (auto &enemy : enemies_) {
                if (enemy.alive && overlaps(enemy.x, enemy.y, 32.0f, 32.0f)) {
                    enemy.alive = false;
                    hitPlayer(audio);
                    break;
                }
            }
            if (invulnerable_ <= 0.0f) {
                for (auto &bullet : bullets_) {
                    if (bullet.enemy && bullet.alive && overlaps(bullet.x, bullet.y, 5.0f, 10.0f)) {
                        bullet.alive = false;
                        hitPlayer(audio);
                        break;
                    }
                }
            }
        }

        for (auto &enemy : enemies_) {
            if (enemy.alive && enemy.y > kPlayfield.height) {
                enemy.alive = false;
                loseLife(audio);
            }
        }

        bullets_.erase(std::remove_if(bullets_.begin(), bullets_.end(), [](const Bullet &bullet) {
            return !bullet.alive || bullet.y < -20.0f || bullet.y > kPlayfield.height + 20.0f;
        }), bullets_.end());
        enemies_.erase(std::remove_if(enemies_.begin(), enemies_.end(), [](const Enemy &enemy) {
            return !enemy.alive || enemy.y > 600.0f;
        }), enemies_.end());
        particles_.erase(std::remove_if(particles_.begin(), particles_.end(),
                                        [](const Particle &particle) { return particle.life <= 0.0f; }),
                         particles_.end());
        score_ = kills_ * 100 + static_cast<int>(elapsed_ * 5.0f);
        best_ = std::max(best_, score_);
    }

    void render(Renderer &renderer) override {
        renderer.clear();
        drawBackdrop(renderer);
        renderer.text(brand::kGameTitles[5], 32, 20, 4, 0xf4e99b);
        renderer.text("8BIT", 635, 29, 2, 0x8994bd);

        constexpr int left = kPlayfield.left;
        constexpr int top = kPlayfield.top;
        renderer.rect(left - 6, top - 6, kPlayfield.width + 12, kPlayfield.height + 12, 0x5c668e);
        renderer.rect(left - 2, top - 2, kPlayfield.width + 4, kPlayfield.height + 4, 0x090b16);
        renderer.rect(left, top, kPlayfield.width, kPlayfield.height, 0x11162a);
        for (int i = 0; i < 32; ++i) {
            const int x = (i * 137 + 29) % kPlayfield.width;
            const int baseY = (i * 67 + 11) % kPlayfield.height;
            const int y = (baseY + static_cast<int>(starOffset_)) % kPlayfield.height;
            renderer.rect(left + x, top + y, i % 3 == 0 ? 3 : 2, 2,
                          i % 4 == 0 ? 0x5c668e : 0x252c4b);
        }
        for (const auto &bullet : bullets_) {
            const int x = left + static_cast<int>(bullet.x);
            const int y = top + static_cast<int>(bullet.y);
            if (y < top || y + 10 > top + kPlayfield.height) continue;
            renderer.rect(x, y, bullet.enemy ? 5 : 4, 10, bullet.enemy ? 0xf39c35 : 0xf1d34a);
            renderer.rect(x + 1, y, 2, 6, bullet.enemy ? 0xf1d34a : 0xf4f4f4);
        }
        for (const auto &enemy : enemies_) {
            drawPlane(renderer, left + static_cast<int>(enemy.x), top + static_cast<int>(enemy.y),
                      enemy.color, true);
        }
        for (const auto &particle : particles_) {
            renderer.rect(left + static_cast<int>(particle.x), top + static_cast<int>(particle.y),
                          3, 3, particle.color);
        }
        if (invulnerable_ <= 0.0f || static_cast<int>(invulnerable_ * 12.0f) % 2 == 0) {
            drawPlane(renderer, left + static_cast<int>(playerX_) - 16,
                      top + static_cast<int>(playerY_), 0xe34b59, false);
        }

        constexpr int side = 552;
        renderer.text("SCORE", side, 112, 2, 0x8994bd);
        renderer.text(std::to_string(score_), side, 140, 3, 0xf4f4f4);
        renderer.text("BEST", side, 188, 2, 0x8994bd);
        renderer.text(std::to_string(best_), side, 216, 3, 0xf4f4f4);
        renderer.text("LIVES", side, 264, 2, 0x8994bd);
        renderer.text(std::to_string(starts_), side, 292, 3, 0xf4f4f4);
        renderer.text("LEVEL", side, 340, 2, 0x8994bd);
        renderer.text(std::to_string(level()), side, 368, 3, 0xf4f4f4);
        renderer.text("ARROWS/WASD", side, 500, 2, 0xbec6df);
        renderer.text("AUTO FIRE", side, 526, 2, 0xbec6df);

        if (!started_) renderer.overlay("READY", "PRESS SPACE", 0xf4e99b, kPlayfield);
        else if (gameOver_) renderer.overlay("GAME OVER", "PRESS R TO RESTART", 0xe34b59, kPlayfield);
    }

    Bounds playfield() const override { return kPlayfield; }
    bool paused() const override { return paused_; }
    void togglePause() override { if (started_ && !gameOver_) paused_ = !paused_; }
    bool gameOver() const override { return gameOver_; }

private:
    struct Bullet {
        float x;
        float y;
        float vy;
        bool enemy;
        bool alive;
    };

    struct Enemy {
        float x;
        float y;
        float vx;
        Pixel color;
        float shootTimer;
        bool alive;
    };

    struct Particle {
        float x;
        float y;
        float dx;
        float dy;
        float life;
        Pixel color;
    };

    int level() const { return static_cast<int>(elapsed_ / 20.0f) + 1; }

    static void drawBackdrop(Renderer &renderer) {
        for (int i = 0; i < 26; ++i) {
            renderer.rect((i * 149 + 17) % kScreenWidth, (i * 79 + 13) % kScreenHeight, 2, 2, 0x252c4b);
        }
    }

    static void drawPlane(Renderer &renderer, int x, int y, Pixel body, bool enemy) {
        if (enemy) {
            for (int row = 0; row < aircraft::kF14Height; ++row) {
                const int sourceRow = aircraft::kF14Height - 1 - row;
                for (int column = 0; column < aircraft::kF14Width; ++column) {
                    const char pixel = aircraft::kF14[sourceRow][column];
                    if (pixel == '.') continue;
                    Pixel color = 0xc8c8c7;
                    if (pixel == 'D') color = 0x8f8c88;
                    if (pixel == 'W') color = 0xd4d4d4;
                    if (pixel == 'C') color = body;
                    if (pixel == 'X') color = 0x080a14;
                    const int px = x + column * 2;
                    const int py = y + row * 2;
                    if (px < 32 || px + 2 > 512 || py < kPlayfield.top ||
                        py + 2 > kPlayfield.top + kPlayfield.height) continue;
                    renderer.rect(px, py, 2, 2, color);
                }
            }
        } else {
            for (int row = 0; row < aircraft::kHeight; ++row) {
                for (int column = 0; column < aircraft::kWidth; ++column) {
                    const char pixel = aircraft::kJ16[row][column];
                    if (pixel == '.') continue;
                    Pixel color = 0xb83240;
                    if (pixel == 'D') color = 0x5b2230;
                    if (pixel == 'W') color = 0xc83e4a;
                    if (pixel == 'C') color = 0xd6ad46;
                    const int px = x + column * 2;
                    const int py = y + row * 2;
                    if (px < 32 || px + 2 > 512 || py < kPlayfield.top ||
                        py + 2 > kPlayfield.top + kPlayfield.height) continue;
                    renderer.rect(px, py, 2, 2, color);
                }
            }
        }
    }

    bool overlaps(float x, float y, float width, float height) const {
        const float left = playerX_ - 14.0f;
        const float top = playerY_ + 10.0f;
        return left + 28.0f > x && left < x + width && top + 28.0f > y && top < y + height;
    }

    void loseLife(Audio &audio) {
        if (gameOver_) return;
        --starts_;
        audio.play(Sfx::Crash);
        if (starts_ <= 0) {
            gameOver_ = true;
            audio.play(Sfx::GameOver);
        }
    }

    void hitPlayer(Audio &audio) {
        invulnerable_ = 1.4f;
        explode(playerX_, playerY_ + 14.0f, 0x22c7d6);
        loseLife(audio);
    }

    void explode(float x, float y, Pixel color) {
        std::uniform_real_distribution<float> velocity(-85.0f, 85.0f);
        for (int i = 0; i < 10; ++i) {
            particles_.push_back({x, y, velocity(rng_), velocity(rng_), 0.32f, color});
        }
    }

    void spawnEnemies() {
        static constexpr Pixel colors[] = {0xce5861, 0xdb9c4c, 0x68b570, 0x597bc7, 0xa272c1};
        std::array<int, 6> columns{0, 1, 2, 3, 4, 5};
        std::shuffle(columns.begin(), columns.end(), rng_);
        const int maxCount = level() < 3 ? 1 : (level() < 5 ? 2 : 3);
        std::uniform_int_distribution<int> countPick(1, maxCount);
        std::uniform_int_distribution<int> colorPick(0, 4);
        std::uniform_real_distribution<float> drift(-20.0f, 20.0f);
        std::uniform_real_distribution<float> shot(1.7f, 3.0f);
        const int count = countPick(rng_);
        for (int i = 0; i < count; ++i) {
            enemies_.push_back({static_cast<float>(columns[i] * 80 + 8),
                                static_cast<float>(-68 - i * 68),
                                drift(rng_), colors[colorPick(rng_)], shot(rng_), true});
        }
    }

    std::vector<Bullet> bullets_;
    std::vector<Enemy> enemies_;
    std::vector<Particle> particles_;
    std::mt19937 rng_;
    float playerX_ = 240.0f;
    float playerY_ = 478.0f;
    float elapsed_ = 0.0f;
    float shootTimer_ = 0.0f;
    float spawnTimer_ = 0.8f;
    float invulnerable_ = 0.0f;
    float starOffset_ = 0.0f;
    int starts_ = 3;
    int kills_ = 0;
    int score_ = 0;
    int best_ = 0;
    bool started_ = false;
    bool paused_ = false;
    bool gameOver_ = false;
};
