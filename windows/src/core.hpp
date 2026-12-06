#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <array>
#include <cstdint>

class Renderer;
class Audio;

constexpr int kScreenWidth = 720;
constexpr int kScreenHeight = 700;
using Pixel = std::uint32_t;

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

class FrameTimer {
public:
    FrameTimer() {
        QueryPerformanceFrequency(&frequency_);
        QueryPerformanceCounter(&previous_);
    }

    float tick() {
        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        const double elapsed = static_cast<double>(now.QuadPart - previous_.QuadPart) /
                               static_cast<double>(frequency_.QuadPart);
        previous_ = now;
        return elapsed > 0.05 ? 0.05f : static_cast<float>(elapsed);
    }

private:
    LARGE_INTEGER frequency_{};
    LARGE_INTEGER previous_{};
};

struct Bounds {
    int left;
    int top;
    int width;
    int height;
};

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

// std::random_device drags in the POSIX threading runtime, whose timed waits
// import GetTickCount64 (Vista+). A time-derived seed keeps the binary XP-safe.
inline std::uint32_t randomSeed() {
    LARGE_INTEGER counter{};
    QueryPerformanceCounter(&counter);
    return static_cast<std::uint32_t>(counter.QuadPart) ^
           static_cast<std::uint32_t>(GetTickCount()) ^
           static_cast<std::uint32_t>(GetCurrentProcessId() << 16);
}
