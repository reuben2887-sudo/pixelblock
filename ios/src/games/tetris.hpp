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

class TetrisGame final : public Game {
public:
    static constexpr Bounds kPlayfield{50, 116, 260, 520};

    TetrisGame() : rng_(randomSeed()) {
        const char *base[7][4] = {
            {"0000", "1111", "0000", "0000"},
            {"1000", "1110", "0000", "0000"},
            {"0010", "1110", "0000", "0000"},
            {"0000", "0110", "0110", "0000"},
            {"0110", "1100", "0000", "0000"},
            {"0100", "1110", "0000", "0000"},
            {"1100", "0110", "0000", "0000"}
        };
        for (int type = 0; type < 7; ++type) {
            for (int y = 0; y < 4; ++y) {
                for (int x = 0; x < 4; ++x) shapes_[type][0][y][x] = base[type][y][x] == '1';
            }
            for (int rotation = 1; rotation < 4; ++rotation) {
                for (int y = 0; y < 4; ++y) {
                    for (int x = 0; x < 4; ++x) {
                        shapes_[type][rotation][y][x] = shapes_[type][rotation - 1][3 - x][y];
                    }
                }
            }
        }
        reset();
    }

    void reset() override {
        for (auto &row : board_) row.fill(0);
        score_ = 0;
        lines_ = 0;
        paused_ = false;
        gameOver_ = false;
        bagIndex_ = bag_.size();
        next_ = takeFromBag();
        spawn();
        dropTimer_ = 0.55f;
    }

    void update(float dt, const Input &input, Audio &audio) override {
        if (gameOver_) return;
        if (input.leftPressed()) move(-1, 0);
        if (input.rightPressed()) move(1, 0);
        if (input.upPressed() || input.justPressed('X')) rotate();
        if (input.justPressed(VK_SPACE)) {
            while (move(0, 1)) score_ += 2;
            lock(audio);
            dropTimer_ = interval();
            return;
        }
        dropTimer_ -= dt * (input.downKey() ? 12.0f : 1.0f);
        if (dropTimer_ <= 0.0f) {
            if (!move(0, 1)) lock(audio);
            dropTimer_ = interval();
        }
    }

    void render(Renderer &renderer) override {
        renderer.clear();
        drawBackdrop(renderer);
        renderer.text(brand::kGameTitles[0], 32, 20, 4, 0xf4e99b);
        renderer.text("8BIT", 635, 29, 2, 0x8994bd);

        constexpr int left = kPlayfield.left;
        constexpr int top = kPlayfield.top;
        renderer.rect(left - 6, top - 6, kPlayfield.width + 12, kPlayfield.height + 12, 0x5c668e);
        renderer.rect(left - 2, top - 2, kPlayfield.width + 4, kPlayfield.height + 4, 0x090b16);
        renderer.rect(left, top, kPlayfield.width, kPlayfield.height, 0x11162a);
        for (int x = 1; x < 10; ++x) renderer.rect(left + x * 26, top, 1, kPlayfield.height, 0x202842);
        for (int y = 1; y < 20; ++y) renderer.rect(left, top + y * 26, kPlayfield.width, 1, 0x202842);
        for (int y = 0; y < 20; ++y) {
            for (int x = 0; x < 10; ++x) {
                if (board_[y][x]) drawBlock(renderer, left + x * 26, top + y * 26, board_[y][x]);
            }
        }
        if (!gameOver_) {
            for (int y = 0; y < 4; ++y) {
                for (int x = 0; x < 4; ++x) {
                    if (shapes_[type_][rotation_][y][x] && pieceY_ + y >= 0) {
                        drawBlock(renderer, left + (pieceX_ + x) * 26, top + (pieceY_ + y) * 26, type_ + 1);
                    }
                }
            }
        }

        constexpr int side = 380;
        renderer.text("SCORE", side, 112, 2, 0x8994bd);
        renderer.text(std::to_string(score_), side, 138, 3, 0xf4f4f4);
        renderer.text("LINES", side, 190, 2, 0x8994bd);
        renderer.text(std::to_string(lines_), side, 216, 3, 0xf4f4f4);
        renderer.text("LEVEL", side, 268, 2, 0x8994bd);
        renderer.text(std::to_string(level()), side, 294, 3, 0xf4f4f4);
        renderer.text("NEXT", side, 348, 2, 0x8994bd);
        renderer.rect(side - 4, 376, 104, 104, 0x080b17);
        for (int y = 0; y < 4; ++y) {
            for (int x = 0; x < 4; ++x) {
                if (shapes_[next_][0][y][x]) drawBlock(renderer, side + x * 24 + 2, 382 + y * 24, next_ + 1);
            }
        }
        renderer.text("UP/X ROTATE", side, 512, 2, 0xbec6df);
        renderer.text("SPACE DROP", side, 540, 2, 0xbec6df);
        renderer.text("DOWN SOFT DROP", side, 568, 2, 0xbec6df);

        if (gameOver_) renderer.overlay("GAME OVER", "PRESS R TO RESTART", 0xe34b59, kPlayfield);
    }

    Bounds playfield() const override { return kPlayfield; }
    bool paused() const override { return paused_; }
    void togglePause() override { if (!gameOver_) paused_ = !paused_; }
    bool gameOver() const override { return gameOver_; }

private:
    using Matrix = std::array<std::array<int, 4>, 4>;
    using Board = std::array<std::array<int, 10>, 20>;

    static void drawBackdrop(Renderer &renderer) {
        for (int i = 0; i < 26; ++i) {
            renderer.rect((i * 149 + 17) % kScreenWidth, (i * 79 + 13) % kScreenHeight, 2, 2, 0x252c4b);
        }
    }

    static void drawBlock(Renderer &renderer, int x, int y, int type) {
        static constexpr Pixel colors[] = {
            0, 0x22c7d6, 0x4269e1, 0xf39c35, 0xf1d34a, 0x57c95b, 0xaa66d8, 0xe34b59
        };
        renderer.block(x, y, 26, 26, colors[type]);
    }

    float interval() const { return std::max(0.09f, 0.8f - (level() - 1) * 0.07f); }
    int level() const { return lines_ / 10 + 1; }

    int takeFromBag() {
        if (bagIndex_ == bag_.size()) {
            bag_ = {0, 1, 2, 3, 4, 5, 6};
            std::shuffle(bag_.begin(), bag_.end(), rng_);
            bagIndex_ = 0;
        }
        return bag_[bagIndex_++];
    }

    void spawn() {
        type_ = next_;
        next_ = takeFromBag();
        rotation_ = 0;
        pieceX_ = 3;
        pieceY_ = 0;
        if (collides(pieceX_, pieceY_, rotation_)) gameOver_ = true;
    }

    bool collides(int px, int py, int rotation) const {
        for (int y = 0; y < 4; ++y) {
            for (int x = 0; x < 4; ++x) {
                if (!shapes_[type_][rotation][y][x]) continue;
                const int bx = px + x;
                const int by = py + y;
                if (bx < 0 || bx >= 10 || by >= 20) return true;
                if (by >= 0 && board_[by][bx]) return true;
            }
        }
        return false;
    }

    bool move(int dx, int dy) {
        if (!collides(pieceX_ + dx, pieceY_ + dy, rotation_)) {
            pieceX_ += dx;
            pieceY_ += dy;
            return true;
        }
        return false;
    }

    void rotate() {
        const int next = (rotation_ + 1) % 4;
        constexpr int kicks[] = {0, -1, 1, -2, 2};
        for (int kick : kicks) {
            if (!collides(pieceX_ + kick, pieceY_, next)) {
                rotation_ = next;
                pieceX_ += kick;
                return;
            }
        }
    }

    void lock(Audio &audio) {
        for (int y = 0; y < 4; ++y) {
            for (int x = 0; x < 4; ++x) {
                if (shapes_[type_][rotation_][y][x] && pieceY_ + y >= 0) {
                    board_[pieceY_ + y][pieceX_ + x] = type_ + 1;
                }
            }
        }
        int cleared = 0;
        int write = 19;
        for (int read = 19; read >= 0; --read) {
            const bool full = std::all_of(board_[read].begin(), board_[read].end(),
                                          [](int cell) { return cell != 0; });
            if (full) {
                ++cleared;
            } else {
                if (write != read) board_[write] = board_[read];
                --write;
            }
        }
        while (write >= 0) board_[write--].fill(0);
        if (cleared > 0) {
            static constexpr int points[] = {0, 100, 300, 500, 800};
            score_ += points[cleared] * level();
            lines_ += cleared;
            audio.play(Sfx::LineClear);
        }
        spawn();
        if (gameOver_) audio.play(Sfx::GameOver);
    }

    std::array<std::array<Matrix, 4>, 7> shapes_{};
    Board board_{};
    std::array<int, 7> bag_{};
    std::size_t bagIndex_ = bag_.size();
    std::mt19937 rng_;
    int type_ = 0;
    int next_ = 0;
    int rotation_ = 0;
    int pieceX_ = 3;
    int pieceY_ = 0;
    int score_ = 0;
    int lines_ = 0;
    float dropTimer_ = 0.55f;
    bool paused_ = false;
    bool gameOver_ = false;
};
