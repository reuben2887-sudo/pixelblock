#pragma once

#include "audio.hpp"
#include "brand.hpp"
#include "core.hpp"
#include "renderer.hpp"

#include <algorithm>
#include <string>
#include <vector>

class SokobanGame final : public Game {
public:
    static constexpr Bounds kPlayfield{32, 90, 480, 560};

    SokobanGame() { loadLevel(0); }

    void reset() override { loadLevel(level_); }

    void update(float, const Input &input, Audio &audio) override {
        if (completed_) {
            if (input.confirmPressed()) nextLevel(audio);
            if (input.justPressed('Z')) undo();
            return;
        }
        if (input.justPressed('Z')) {
            undo();
            return;
        }
        int dx = 0;
        int dy = 0;
        if (input.leftPressed()) dx = -1;
        if (input.rightPressed()) dx = 1;
        if (input.upPressed()) dy = -1;
        if (input.downPressed()) dy = 1;
        if (dx || dy) move(dx, dy, audio);
    }

    void render(Renderer &renderer) override {
        renderer.clear();
        drawBackdrop(renderer);
        renderer.text(brand::kGameTitles[4], 32, 20, 4, 0xf4e99b);
        renderer.text("8BIT", 635, 29, 2, 0x8994bd);

        constexpr int boardX = kPlayfield.left;
        constexpr int boardY = kPlayfield.top;
        constexpr int boardW = kPlayfield.width;
        constexpr int boardH = kPlayfield.height;
        renderer.rect(boardX - 6, boardY - 6, boardW + 12, boardH + 12, 0x5c668e);
        renderer.rect(boardX - 2, boardY - 2, boardW + 4, boardH + 4, 0x090b16);
        renderer.rect(boardX, boardY, boardW, boardH, 0x11162a);

        const int cell = 48;
        const int offsetX = boardX + (boardW - width_ * cell) / 2;
        const int offsetY = boardY + (boardH - height_ * cell) / 2;
        for (int y = 0; y < height_; ++y) {
            for (int x = 0; x < width_; ++x) {
                const int px = offsetX + x * cell;
                const int py = offsetY + y * cell;
                if (!isWall(x, y)) {
                    renderer.rect(px + 1, py + 1, cell - 2, cell - 2,
                                  (x + y) % 2 == 0 ? 0x171d33 : 0x1a2139);
                }
                if (isTarget(x, y)) {
                    renderer.rect(px + 16, py + 16, 16, 16, 0xf1d34a);
                    renderer.rect(px + 20, py + 20, 8, 8, 0x11162a);
                }
                if (isWall(x, y)) renderer.block(px, py, cell, cell, 0x4269e1);
            }
        }
        for (int y = 0; y < height_; ++y) {
            for (int x = 0; x < width_; ++x) {
                if (boxAt(x, y) < 0) continue;
                const int px = offsetX + x * cell + 4;
                const int py = offsetY + y * cell + 4;
                const bool goal = isTarget(x, y);
                renderer.block(px, py, cell - 8, cell - 8, goal ? 0x57c95b : 0xf39c35);
                renderer.rect(px + 14, py + 14, 12, 12, goal ? 0x2b7535 : 0x9c6127);
            }
        }
        drawPlayer(renderer, offsetX + player_.x * cell, offsetY + player_.y * cell);

        constexpr int side = 552;
        renderer.text("LEVEL", side, 112, 2, 0x8994bd);
        renderer.text(std::to_string(level_ + 1), side, 140, 3, 0xf4f4f4);
        renderer.text("MOVES", side, 204, 2, 0x8994bd);
        renderer.text(std::to_string(moves_), side, 232, 3, 0xf4f4f4);
        renderer.text("PUSHES", side, 296, 2, 0x8994bd);
        renderer.text(std::to_string(pushes_), side, 324, 3, 0xf4f4f4);
        renderer.text("GOALS", side, 388, 2, 0x8994bd);
        renderer.text(std::to_string(onGoals()) + "/" + std::to_string(static_cast<int>(boxes_.size())),
                      side, 416, 3, 0xf4f4f4);
        renderer.text("Z UNDO", side, 500, 2, 0xbec6df);
        renderer.text("ENTER NEXT", side, 528, 2, 0xbec6df);

        if (completed_) {
            renderer.overlay(lastLevel() ? "YOU WIN" : "LEVEL CLEAR",
                             lastLevel() ? "PRESS R TO RESTART" : "PRESS ENTER", 0x57c95b,
                             kPlayfield);
        }
    }

    Bounds playfield() const override { return kPlayfield; }
    bool paused() const override { return paused_; }
    void togglePause() override { if (!completed_) paused_ = !paused_; }
    bool gameOver() const override { return false; }

private:
    struct Point {
        int x;
        int y;
        bool operator==(const Point &other) const { return x == other.x && y == other.y; }
    };

    struct State {
        Point player;
        std::vector<Point> boxes;
        int moves;
        int pushes;
    };

    using Levels = std::vector<std::vector<std::string>>;

    static const Levels &levels() {
        static const Levels data = {
            {"########", "#      #", "#  $ #@#", "# #    #", "#    . #", "#      #", "########"},
            {"######", "#    #", "# #@ #", "# $* #", "# .* #", "#    #", "######"},
            {"########", "#      #", "# .**$@#", "#      #", "#####  #", "    ####"},
            {" #######", " #     #", " # .$. #", "## $@$ #", "#  .$. #", "#      #", "########"},
            {"  ####", "###  ####", "#     $ #", "# #  #$ #", "# . .#@ #", "#########"}
        };
        return data;
    }

    static void drawBackdrop(Renderer &renderer) {
        for (int i = 0; i < 26; ++i) {
            renderer.rect((i * 149 + 17) % kScreenWidth, (i * 79 + 13) % kScreenHeight, 2, 2, 0x252c4b);
        }
    }

    static void drawPlayer(Renderer &renderer, int x, int y) {
        renderer.rect(x + 14, y + 6, 20, 16, 0x080a14);
        renderer.rect(x + 17, y + 9, 14, 10, 0xf4e99b);
        renderer.rect(x + 20, y + 13, 3, 3, 0x080a14);
        renderer.rect(x + 28, y + 13, 3, 3, 0x080a14);
        renderer.rect(x + 10, y + 22, 28, 17, 0x080a14);
        renderer.rect(x + 14, y + 22, 20, 14, 0x22c7d6);
        renderer.rect(x + 10, y + 26, 5, 8, 0x22c7d6);
        renderer.rect(x + 33, y + 26, 5, 8, 0x22c7d6);
        renderer.rect(x + 14, y + 39, 8, 6, 0x080a14);
        renderer.rect(x + 26, y + 39, 8, 6, 0x080a14);
    }

    void loadLevel(int index) {
        level_ = index;
        const auto &rows = levels()[level_];
        height_ = static_cast<int>(rows.size());
        width_ = 0;
        for (const auto &row : rows) width_ = std::max(width_, static_cast<int>(row.size()));
        walls_.assign(height_, std::string(width_, '#'));
        targets_.assign(height_, std::string(width_, ' '));
        boxes_.clear();
        history_.clear();
        moves_ = 0;
        pushes_ = 0;
        paused_ = false;
        completed_ = false;
        for (int y = 0; y < height_; ++y) {
            for (int x = 0; x < static_cast<int>(rows[y].size()); ++x) {
                const char cell = rows[y][x];
                if (cell != '#') walls_[y][x] = ' ';
                if (cell == '.' || cell == '*' || cell == '+') targets_[y][x] = '.';
                if (cell == '$' || cell == '*') boxes_.push_back({x, y});
                if (cell == '@' || cell == '+') player_ = {x, y};
            }
        }
    }

    bool isWall(int x, int y) const {
        return x < 0 || y < 0 || x >= width_ || y >= height_ || walls_[y][x] == '#';
    }

    bool isTarget(int x, int y) const {
        return x >= 0 && y >= 0 && x < width_ && y < height_ && targets_[y][x] == '.';
    }

    bool isTarget(Point point) const { return isTarget(point.x, point.y); }

    int boxAt(int x, int y) const {
        for (std::size_t i = 0; i < boxes_.size(); ++i) {
            if (boxes_[i].x == x && boxes_[i].y == y) return static_cast<int>(i);
        }
        return -1;
    }

    int onGoals() const {
        return static_cast<int>(std::count_if(boxes_.begin(), boxes_.end(),
                                              [this](const Point &box) { return isTarget(box); }));
    }

    void saveHistory() {
        history_.push_back({player_, boxes_, moves_, pushes_});
        if (history_.size() > 1000) history_.erase(history_.begin());
    }

    void move(int dx, int dy, Audio &audio) {
        const Point next{player_.x + dx, player_.y + dy};
        if (isWall(next.x, next.y)) return;
        const int box = boxAt(next.x, next.y);
        if (box >= 0) {
            const Point beyond{next.x + dx, next.y + dy};
            if (isWall(beyond.x, beyond.y) || boxAt(beyond.x, beyond.y) >= 0) return;
            saveHistory();
            boxes_[box] = beyond;
            ++pushes_;
        } else {
            saveHistory();
        }
        player_ = next;
        ++moves_;
        completed_ = std::all_of(boxes_.begin(), boxes_.end(),
                                 [this](const Point &point) { return isTarget(point); });
        if (completed_) audio.play(Sfx::LevelComplete);
    }

    void undo() {
        if (history_.empty()) return;
        const State state = history_.back();
        history_.pop_back();
        player_ = state.player;
        boxes_ = state.boxes;
        moves_ = state.moves;
        pushes_ = state.pushes;
        completed_ = false;
    }

    void nextLevel(Audio &audio) {
        if (!completed_ || lastLevel()) return;
        loadLevel(level_ + 1);
        (void)audio;
    }

    bool lastLevel() const { return level_ + 1 == static_cast<int>(levels().size()); }

    std::vector<std::string> walls_;
    std::vector<std::string> targets_;
    std::vector<Point> boxes_;
    std::vector<State> history_;
    Point player_{0, 0};
    int width_ = 0;
    int height_ = 0;
    int level_ = 0;
    int moves_ = 0;
    int pushes_ = 0;
    bool paused_ = false;
    bool completed_ = false;
};
