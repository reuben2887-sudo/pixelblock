#pragma once

#include "audio.hpp"
#include "core.hpp"
#include "games/airfight.hpp"
#include "games/breakout.hpp"
#include "games/racing.hpp"
#include "games/snake.hpp"
#include "games/sokoban.hpp"
#include "games/tetris.hpp"
#include "menu.hpp"
#include "renderer.hpp"

#include <array>
#include <memory>

class Session {
public:
    explicit Session(Audio &audio) : audio_(audio) {
        games_[0] = std::make_unique<TetrisGame>();
        games_[1] = std::make_unique<BreakoutGame>();
        games_[2] = std::make_unique<SnakeGame>();
        games_[3] = std::make_unique<RacingGame>();
        games_[4] = std::make_unique<SokobanGame>();
        games_[5] = std::make_unique<AirfightGame>();
    }

    Session(const Session &) = delete;
    Session &operator=(const Session &) = delete;

    void update(float dt, Input &input) {
        if (input.justPressed('M')) audio_.toggle();
        if (screen_ == Screen::Menu) {
            const int choice = menu_.update(input);
            if (choice >= 0) startGame(choice);
        } else if (input.justPressed(VK_ESCAPE)) {
            if (games_[current_]->paused()) games_[current_]->togglePause();
            screen_ = Screen::Menu;
        } else {
            if (input.justPressed('R')) games_[current_]->reset();
            if (input.justPressed('P')) games_[current_]->togglePause();
            if (!games_[current_]->paused()) {
                games_[current_]->update(dt, input, audio_);
            }
        }
    }

    void render(Renderer &renderer) {
        if (screen_ == Screen::Menu) menu_.render(renderer);
        else games_[current_]->render(renderer);
        renderFooter(renderer);
        if (screen_ == Screen::Game && games_[current_]->paused()) {
            renderer.overlay("PAUSED", "PRESS P", 0xf4e99b,
                             games_[current_]->playfield());
        }
    }

    bool inMenu() const { return screen_ == Screen::Menu; }

    void pauseForBackground() {
        if (screen_ != Screen::Game) return;
        Game &game = *games_[current_];
        if (!game.paused() && !game.gameOver()) game.togglePause();
    }

private:
    enum class Screen { Menu, Game };

    void startGame(int index) {
        current_ = index;
        games_[current_]->reset();
        screen_ = Screen::Game;
    }

    void renderFooter(Renderer &renderer) const {
        const std::string sound = audio_.muted() ? "M SOUND OFF" : "M SOUND ON";
        if (screen_ == Screen::Menu) {
            renderer.text("CLICK A CARD OR PRESS ENTER  " + sound, 30, 668, 2, 0xbec6df);
        } else {
            renderer.text("ESC MENU  P PAUSE  R RESTART  " + sound, 30, 668, 2, 0xbec6df);
        }
    }

    Audio &audio_;
    Menu menu_;
    std::array<std::unique_ptr<Game>, 6> games_{};
    Screen screen_ = Screen::Menu;
    int current_ = 0;
};
