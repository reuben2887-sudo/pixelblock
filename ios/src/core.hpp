#pragma once

#include <array>
#include <chrono>
#include <cstdint>

// The Win32 key codes the games already understand. Keeping the same values
// lets the shared game sources compile unchanged on iOS.
constexpr int VK_LEFT = 0x25;
constexpr int VK_UP = 0x26;
constexpr int VK_RIGHT = 0x27;
constexpr int VK_DOWN = 0x28;
constexpr int VK_RETURN = 0x0d;
constexpr int VK_ESCAPE = 0x1b;
constexpr int VK_SPACE = 0x20;

constexpr int kScreenWidth = 720;
constexpr int kScreenHeight = 700;
using Pixel = std::uint32_t;

struct Bounds {
    int left;
    int top;
    int width;
    int height;
};

struct Input {
    std::array<bool, 256> down{};
    std::array<bool, 256> pressed{};
    bool mouseClick = false;
    int mouseX = 0;
    int mouseY = 0;

    bool held(int key) const { return key >= 0 && key < 256 && down[key]; }
    bool justPressed(int key) const { return key >= 0 && key < 256 && pressed[key]; }
    bool left() const { return held(VK_LEFT) || held('A'); }
    bool right() const { return held(VK_RIGHT) || held('D'); }
    bool up() const { return held(VK_UP) || held('W'); }
    bool downKey() const { return held(VK_DOWN) || held('S'); }
    bool leftPressed() const { return justPressed(VK_LEFT) || justPressed('A'); }
    bool rightPressed() const { return justPressed(VK_RIGHT) || justPressed('D'); }
    bool upPressed() const { return justPressed(VK_UP) || justPressed('W'); }
    bool downPressed() const { return justPressed(VK_DOWN) || justPressed('S'); }
    bool confirmPressed() const { return justPressed(VK_RETURN) || justPressed(VK_SPACE); }
};

class Renderer;
class Audio;

class Game {
public:
    virtual ~Game() = default;
    virtual void reset() = 0;
    virtual void update(float dt, const Input &input, Audio &audio) = 0;
    virtual void render(Renderer &renderer) = 0;
    virtual Bounds playfield() const = 0;
    virtual bool paused() const = 0;
    virtual void togglePause() = 0;
    virtual bool gameOver() const = 0;
};

inline Pixel shade(Pixel color, bool lighter) {
    const unsigned int r = (color >> 16) & 0xff;
    const unsigned int g = (color >> 8) & 0xff;
    const unsigned int b = color & 0xff;
    const auto adjust = [lighter](unsigned int channel) {
        return lighter ? channel + (255 - channel) / 4 : channel * 2 / 3;
    };
    return (adjust(r) << 16) | (adjust(g) << 8) | adjust(b);
}

inline std::uint32_t randomSeed() {
    return static_cast<std::uint32_t>(
        std::chrono::steady_clock::now().time_since_epoch().count());
}

class FrameTimer {
public:
    using Clock = std::chrono::steady_clock;

    FrameTimer() : previous_(Clock::now()) {}

    float tick() {
        const auto now = Clock::now();
        const double elapsed = std::chrono::duration<double>(now - previous_).count();
        previous_ = now;
        return elapsed > 0.05 ? 0.05f : static_cast<float>(elapsed);
    }

private:
    Clock::time_point previous_;
};
