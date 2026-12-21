#pragma once

#include "audio.hpp"
#include "brand.hpp"
#include "core.hpp"
#include "renderer.hpp"

#include <algorithm>
#include <deque>
#include <random>
#include <string>

#include <cstdio>

class SnakeGame final : public Game {
public:
    static constexpr Bounds kPlayfield{32, 116, 480, 480};

    SnakeGame() : rng_(randomSeed()) { reset(); }

    void reset() override {
        snake_.clear();
        for (int i = 0; i < 4; ++i) snake_.push_back({8 - i, 10});
        direction_ = {1, 0};
        pending_ = direction_;
        score_ = 0;
        apples_ = 0;
        paused_ = false;
        started_ = true;
        moving_ = true;
        gameOver_ = false;
        stepTimer_ = 0.0f;
        spawnFood();
    }

    void update(float dt, const Input &input, Audio &audio) override {
#ifdef PIXELBOY_INPUT_DEBUG
        debugInput_ = input;
        if (input.leftPressed()) debugLastKey_ = VK_LEFT;
        if (input.rightPressed()) debugLastKey_ = VK_RIGHT;
        if (input.upPressed()) debugLastKey_ = VK_UP;
        if (input.downPressed()) debugLastKey_ = VK_DOWN;
#endif
        if (gameOver_) return;

        // Only touch pending_ when a direction was actually pressed, otherwise
        // a short tap would be overwritten by the current direction before the
        // next step.
        const bool any = input.leftPressed() || input.rightPressed() ||
                         input.upPressed() || input.downPressed();
        if (any) {
            Point requested = direction_;
            if (input.leftPressed()) requested = {-1, 0};
            if (input.rightPressed()) requested = {1, 0};
            if (input.upPressed()) requested = {0, -1};
            if (input.downPressed()) requested = {0, 1};
            // Filter only the exact 180-degree reversal, which would move the
            // head straight into the neck. Other self-collisions are gameplay.
            if (requested.x != -direction_.x || requested.y != -direction_.y) {
                pending_ = requested;
            }
        }

        stepTimer_ += dt;
        const float step = std::max(0.09f, 0.24f - (level() - 1) * 0.014f);
        if (stepTimer_ < step) return;
        stepTimer_ = 0.0f;
        direction_ = pending_;
        Point head = snake_.front();
        head.x += direction_.x;
        head.y += direction_.y;
        if (head.x < 0 || head.x >= 20 || head.y < 0 || head.y >= 20) {
            gameOver_ = true;
            audio.play(Sfx::GameOver);
            return;
        }
        const bool growing = head == food_;
        const std::size_t collisionCells = snake_.size() - (growing ? 0 : 1);
        for (std::size_t i = 0; i < collisionCells; ++i) {
            if (snake_[i] == head) {
                gameOver_ = true;
                audio.play(Sfx::GameOver);
                return;
            }
        }
        snake_.push_front(head);
        if (growing) {
            score_ += 10;
            best_ = std::max(best_, score_);
            ++apples_;
            audio.play(Sfx::Apple);
            spawnFood();
        } else {
            snake_.pop_back();
        }
    }

    void render(Renderer &renderer) override {
        renderer.clear();
        drawBackdrop(renderer);
        renderer.text(brand::kGameTitles[2], 32, 20, 4, 0xf4e99b);
        renderer.text("8BIT", 635, 29, 2, 0x8994bd);

        constexpr int left = kPlayfield.left;
        constexpr int top = kPlayfield.top;
        constexpr int cell = 24;
        renderer.rect(left - 6, top - 6, kPlayfield.width + 12, kPlayfield.height + 12, 0x5c668e);
        renderer.rect(left - 2, top - 2, kPlayfield.width + 4, kPlayfield.height + 4, 0x090b16);
        renderer.rect(left, top, kPlayfield.width, kPlayfield.height, 0x11162a);
        for (int x = 1; x < 20; ++x) renderer.rect(left + x * cell, top, 1, kPlayfield.height, 0x202842);
        for (int y = 1; y < 20; ++y) renderer.rect(left, top + y * cell, kPlayfield.width, 1, 0x202842);

        renderer.block(left + food_.x * cell, top + food_.y * cell, cell, cell, 0xe34b59);
        renderer.rect(left + food_.x * cell + 11, top + food_.y * cell + 2, 3, 6, 0x57c95b);
        for (std::size_t i = snake_.size(); i-- > 1;) {
            renderer.block(left + snake_[i].x * cell, top + snake_[i].y * cell, cell, cell,
                           i % 2 == 0 ? 0x57c95b : 0x48b84f);
        }
        const Point head = snake_.front();
        const int hx = left + head.x * cell;
        const int hy = top + head.y * cell;
        renderer.block(hx, hy, cell, cell, 0x70d97c);
        if (direction_.x != 0) {
            const int eyeX = direction_.x > 0 ? 15 : 4;
            for (int eyeY : {5, 13}) {
                renderer.rect(hx + eyeX, hy + eyeY, 4, 4, 0xf4f4f4);
                renderer.rect(hx + eyeX + (direction_.x > 0 ? 2 : 0), hy + eyeY, 2, 2, 0x080a14);
            }
        } else {
            const int eyeY = direction_.y > 0 ? 15 : 4;
            for (int eyeX : {5, 13}) {
                renderer.rect(hx + eyeX, hy + eyeY, 4, 4, 0xf4f4f4);
                renderer.rect(hx + eyeX, hy + eyeY + (direction_.y > 0 ? 2 : 0), 2, 2, 0x080a14);
            }
        }

        constexpr int side = 552;
        renderer.text("SCORE", side, 112, 2, 0x8994bd);
        renderer.text(std::to_string(score_), side, 140, 3, 0xf4f4f4);
        renderer.text("BEST", side, 196, 2, 0x8994bd);
        renderer.text(std::to_string(best_), side, 224, 3, 0xf4f4f4);
        renderer.text("LENGTH", side, 280, 2, 0x8994bd);
        renderer.text(std::to_string(static_cast<int>(snake_.size())), side, 308, 3, 0xf4f4f4);
        renderer.text("SPEED", side, 364, 2, 0x8994bd);
        renderer.text(std::to_string(level()), side, 392, 3, 0xf4f4f4);
        renderer.text("ARROWS/WASD", side, 500, 2, 0xbec6df);
        renderer.text("MOVE", side, 526, 2, 0xbec6df);

        if (gameOver_) {
            renderer.overlay("GAME OVER", "PRESS R TO RESTART", 0xe34b59, kPlayfield);
        }
#ifdef PIXELBOY_INPUT_DEBUG
        char line[96];
        std::snprintf(line, sizeof(line), "K%03d D%02d %02d S%d M%d G%d T%03d",
                      debugLastKey_, direction_.x, direction_.y,
                      started_ ? 1 : 0, moving_ ? 1 : 0, gameOver_ ? 1 : 0,
                      static_cast<int>(stepTimer_ * 1000));
        renderer.text(line, 34, 606, 2, 0xbec6df);
        std::snprintf(line, sizeof(line), "L%d R%d U%d D%d A%d P%d",
                      debugInput_.leftPressed() ? 1 : 0,
                      debugInput_.rightPressed() ? 1 : 0,
                      debugInput_.upPressed() ? 1 : 0,
                      debugInput_.downPressed() ? 1 : 0,
                      debugInput_.pressed[VK_SPACE] ? 1 : 0,
                      paused_ ? 1 : 0);
        renderer.text(line, 34, 628, 2, 0xbec6df);
#endif
    }

    Bounds playfield() const override { return kPlayfield; }
    bool paused() const override { return paused_; }
    void togglePause() override { if (started_ && !gameOver_) paused_ = !paused_; }
    bool gameOver() const override { return gameOver_; }

private:
    struct Point {
        int x;
        int y;
        bool operator==(const Point &other) const { return x == other.x && y == other.y; }
    };

    static void drawBackdrop(Renderer &renderer) {
        for (int i = 0; i < 26; ++i) {
            renderer.rect((i * 149 + 17) % kScreenWidth, (i * 79 + 13) % kScreenHeight, 2, 2, 0x252c4b);
        }
    }

    int level() const { return apples_ / 5 + 1; }

    void spawnFood() {
        std::array<Point, 400> available{};
        int count = 0;
        for (int y = 0; y < 20; ++y) {
            for (int x = 0; x < 20; ++x) {
                const Point point{x, y};
                if (std::find(snake_.begin(), snake_.end(), point) == snake_.end()) available[count++] = point;
            }
        }
        if (count == 0) {
            gameOver_ = true;
            return;
        }
        std::uniform_int_distribution<int> pick(0, count - 1);
        food_ = available[pick(rng_)];
    }

    std::deque<Point> snake_;
    Point direction_{1, 0};
    Point pending_{1, 0};
    Point food_{15, 10};
    std::mt19937 rng_;
    int score_ = 0;
    int best_ = 0;
    int apples_ = 0;
    float stepTimer_ = 0.0f;
    bool paused_ = false;
    bool started_ = false;
    bool moving_ = false;
    bool gameOver_ = false;
#ifdef PIXELBOY_INPUT_DEBUG
    Input debugInput_;
    int debugLastKey_ = 0;
#endif
};
