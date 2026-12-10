// Android platform layer: native activity window, touch controls and the game
// loop. The games render into the same 720x700 buffer as the desktop build and
// the result is scaled to the display with nearest-neighbour sampling.

#include <android/native_window.h>
#include <jni.h>
#include <android/input.h>
#include <android/keycodes.h>
#include <android_native_app_glue.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <ctime>
#include <memory>
#include <utility>

#include "audio.hpp"
#include "core.hpp"
#include "renderer.hpp"
#include "session.hpp"

namespace {

constexpr int kGameWidth = kScreenWidth;
constexpr int kGameHeight = kScreenHeight;

// Colors are written as 0xRRGGBB and converted to the RGBA_8888 byte order.
constexpr std::uint32_t kYellow = 0xf1d34a;
constexpr std::uint32_t kYellowLine = 0xd4a900;
constexpr std::uint32_t kWhite = 0xf4f4f4;
constexpr std::uint32_t kWhitePressed = 0xd7d7d7;
constexpr std::uint32_t kAmber = 0xb8860b;
constexpr std::uint32_t kRed = 0xe34b59;
constexpr std::uint32_t kRedPressed = 0xf06a76;
constexpr std::uint32_t kSlate = 0x5c668e;
constexpr std::uint32_t kSlatePressed = 0x7681a8;
constexpr std::uint32_t kInk = 0x11162a;

std::uint32_t toRgba(std::uint32_t rgb) {
    return 0xff000000u | ((rgb & 0x0000ffu) << 16) | (rgb & 0x00ff00u) |
           ((rgb >> 16) & 0x0000ffu);
}

struct Rect {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

    bool contains(int px, int py) const {
        return px >= x && py >= y && px < x + width && py < y + height;
    }
};

struct Canvas {
    std::uint32_t *pixels = nullptr;
    int width = 0;
    int height = 0;
    int stride = 0;

    void fill(const Rect &area, std::uint32_t rgb) {
        const std::uint32_t color = toRgba(rgb);
        const int left = std::max(0, area.x);
        const int top = std::max(0, area.y);
        const int right = std::min(width, area.x + area.width);
        const int bottom = std::min(height, area.y + area.height);
        for (int y = top; y < bottom; ++y) {
            std::uint32_t *row = pixels + static_cast<std::size_t>(y) * stride;
            for (int x = left; x < right; ++x) row[x] = color;
        }
    }

    void circle(int cx, int cy, int radius, std::uint32_t rgb) {
        const std::uint32_t color = toRgba(rgb);
        const int r2 = radius * radius;
        const int top = std::max(0, cy - radius);
        const int bottom = std::min(height, cy + radius + 1);
        const int left = std::max(0, cx - radius);
        const int right = std::min(width, cx + radius + 1);
        for (int y = top; y < bottom; ++y) {
            const int dy = y - cy;
            std::uint32_t *row = pixels + static_cast<std::size_t>(y) * stride;
            for (int x = left; x < right; ++x) {
                const int dx = x - cx;
                if (dx * dx + dy * dy <= r2) row[x] = color;
            }
        }
    }

    static std::uint32_t mix(std::uint32_t first, std::uint32_t second, float amount) {
        std::uint32_t result = 0;
        for (int shift : {0, 8, 16}) {
            const int a = (first >> shift) & 0xff;
            const int b = (second >> shift) & 0xff;
            const int value = static_cast<int>(a + (b - a) * amount);
            result |= static_cast<std::uint32_t>(value) << shift;
        }
        return result;
    }

    static bool insideRounded(const Rect &area, int radius, int x, int y) {
        if (x < area.x || y < area.y || x >= area.x + area.width ||
            y >= area.y + area.height) return false;
        const int cx = std::max(area.x + radius,
                                std::min(x, area.x + area.width - radius - 1));
        const int cy = std::max(area.y + radius,
                                std::min(y, area.y + area.height - radius - 1));
        const int dx = x - cx;
        const int dy = y - cy;
        return dx * dx + dy * dy <= radius * radius;
    }

    void roundedRect(const Rect &area, int radius, std::uint32_t rgb) {
        for (int y = std::max(0, area.y); y < std::min(height, area.y + area.height); ++y) {
            for (int x = std::max(0, area.x); x < std::min(width, area.x + area.width); ++x) {
                if (insideRounded(area, radius, x, y)) {
                    pixels[static_cast<std::size_t>(y) * stride + x] = toRgba(rgb);
                }
            }
        }
    }

    void gradientRoundedRect(const Rect &area, int radius,
                             std::uint32_t topColor, std::uint32_t bottomColor) {
        for (int y = std::max(0, area.y); y < std::min(height, area.y + area.height); ++y) {
            const float t = static_cast<float>(y - area.y) / std::max(1, area.height - 1);
            const std::uint32_t color = mix(topColor, bottomColor, t);
            for (int x = std::max(0, area.x); x < std::min(width, area.x + area.width); ++x) {
                if (insideRounded(area, radius, x, y)) {
                    pixels[static_cast<std::size_t>(y) * stride + x] = toRgba(color);
                }
            }
        }
    }

    void gradientCross(const Rect &area, int arm, int radius,
                       std::uint32_t topColor, std::uint32_t bottomColor) {
        const Rect vertical{area.x + arm, area.y, arm, area.height};
        const Rect horizontal{area.x, area.y + arm, area.width, arm};
        for (int y = std::max(0, area.y); y < std::min(height, area.y + area.height); ++y) {
            const float t = static_cast<float>(y - area.y) / std::max(1, area.height - 1);
            const std::uint32_t color = mix(topColor, bottomColor, t);
            for (int x = std::max(0, area.x); x < std::min(width, area.x + area.width); ++x) {
                if (insideRounded(vertical, radius, x, y) ||
                    insideRounded(horizontal, radius, x, y)) {
                    pixels[static_cast<std::size_t>(y) * stride + x] = toRgba(color);
                }
            }
        }
    }

    void gradientCircle(int cx, int cy, int radius,
                        std::uint32_t topColor, std::uint32_t bottomColor) {
        const int r2 = radius * radius;
        for (int y = std::max(0, cy - radius); y < std::min(height, cy + radius + 1); ++y) {
            const float t = static_cast<float>(y - (cy - radius)) / std::max(1, radius * 2);
            const std::uint32_t color = mix(topColor, bottomColor, t);
            const int dy = y - cy;
            std::uint32_t *row = pixels + static_cast<std::size_t>(y) * stride;
            for (int x = std::max(0, cx - radius); x < std::min(width, cx + radius + 1); ++x) {
                const int dx = x - cx;
                if (dx * dx + dy * dy <= r2) row[x] = toRgba(color);
            }
        }
    }

    void triangle(int x0, int y0, int x1, int y1, int x2, int y2, std::uint32_t rgb) {
        const std::uint32_t color = toRgba(rgb);
        const int top = std::max(0, std::min(y0, std::min(y1, y2)));
        const int bottom = std::min(height, std::max(y0, std::max(y1, y2)) + 1);
        const int xs[3] = {x0, x1, x2};
        const int ys[3] = {y0, y1, y2};
        for (int y = top; y < bottom; ++y) {
            int left = width;
            int right = -1;
            for (int i = 0; i < 3; ++i) {
                const int j = (i + 1) % 3;
                if ((ys[i] <= y && ys[j] > y) || (ys[j] <= y && ys[i] > y)) {
                    const int x = xs[i] + (xs[j] - xs[i]) * (y - ys[i]) / (ys[j] - ys[i]);
                    left = std::min(left, x);
                    right = std::max(right, x);
                }
            }
            if (right < left) continue;
            std::uint32_t *row = pixels + static_cast<std::size_t>(y) * stride;
            for (int x = std::max(0, left); x <= std::min(width - 1, right); ++x) {
                row[x] = color;
            }
        }
    }

    void glyph(char c, int x, int y, int scale, std::uint32_t rgb) {
        const auto bits = Renderer::glyph(c);
        for (int row = 0; row < 7; ++row) {
            for (int column = 0; column < 5; ++column) {
                if (!(bits[row] & (1 << (4 - column)))) continue;
                fill(Rect{x + column * scale, y + row * scale, scale, scale}, rgb);
            }
        }
    }

    void text(const char *value, int centerX, int centerY, int scale,
              std::uint32_t rgb) {
        const int length = static_cast<int>(std::strlen(value));
        const int width = length * 6 * scale - scale;
        const int left = centerX - width / 2;
        const int top = centerY - 7 * scale / 2;
        for (int i = 0; i < length; ++i) {
            glyph(value[i], left + i * 6 * scale, top, scale, rgb);
        }
    }
};

struct Ui {
    int width = 0;
    int height = 0;
    Rect game;
    int controlsTop = 0;
    Rect dpad;
    Rect confirm;
    Rect pause;
    Rect restart;
    Rect undo;
    Rect menu;
    Rect sound;
};

int keyForDirection(float dx, float dy, float deadZone) {
    if (std::fabs(dx) < deadZone && std::fabs(dy) < deadZone) return 0;
    if (std::fabs(dx) > std::fabs(dy)) return dx < 0 ? VK_LEFT : VK_RIGHT;
    return dy < 0 ? VK_UP : VK_DOWN;
}

bool isDirection(int key) {
    return key == VK_LEFT || key == VK_RIGHT || key == VK_UP || key == VK_DOWN;
}

class App {
public:
    explicit App(android_app *state) : state_(state) {}

    void run() {
        state_->userData = this;
        state_->onAppCmd = &App::onCommand;
        state_->onInputEvent = &App::onInput;

        double last = 0.0;
        while (!state_->destroyRequested) {
            int events = 0;
            android_poll_source *source = nullptr;
            while (ALooper_pollOnce(window_ ? 0 : -1, nullptr, &events,
                                    reinterpret_cast<void **>(&source)) >= 0) {
                if (source) source->process(state_, source);
                if (state_->destroyRequested) return;
            }
            if (!window_ || !session_) continue;

            const double current = now();
            float dt = 0.0f;
            if (last > 0.0) dt = static_cast<float>(std::min(0.05, current - last));
            last = current;

            for (int i = 0; i < 4; ++i) {
                const int key = directions_[i];
                if (!input_.down[key]) {
                    repeatAt_[i] = current + 0.30;
                    continue;
                }
                if (current < repeatAt_[i]) continue;
                input_.pressed[key] = true;
                repeatAt_[i] = current + 0.09;
            }
            for (int i = 0; i < 256; ++i) {
                if (pendingPress_[i]) input_.pressed[i] = true;
            }

            session_->update(dt, input_);
            session_->render(renderer_);
            present();

            input_.pressed.fill(false);
            pendingPress_.fill(false);
            input_.mouseClick = false;
        }
    }

private:
    static void onCommand(android_app *state, int32_t command) {
        static_cast<App *>(state->userData)->handleCommand(command);
    }

    static int32_t onInput(android_app *state, AInputEvent *event) {
        return static_cast<App *>(state->userData)->handleInput(event);
    }

    void handleCommand(int32_t command) {
        switch (command) {
            case APP_CMD_INIT_WINDOW:
                openWindow();
                break;
            case APP_CMD_TERM_WINDOW:
                closeWindow();
                break;
            case APP_CMD_WINDOW_RESIZED:
            case APP_CMD_CONFIG_CHANGED:
                if (window_) {
                    ANativeWindow_setBuffersGeometry(window_, 0, 0,
                                                     WINDOW_FORMAT_RGBA_8888);
                }
                break;
            case APP_CMD_GAINED_FOCUS:
                break;
            case APP_CMD_LOST_FOCUS:
                if (session_) session_->pauseForBackground();
                input_.down.fill(false);
                visual_.fill(false);
                break;
            default:
                break;
        }
    }

    void openWindow() {
        if (!state_->window) return;
        window_ = state_->window;
        ANativeWindow_acquire(window_);
        ANativeWindow_setBuffersGeometry(window_, 0, 0, WINDOW_FORMAT_RGBA_8888);
        char language[8] = {};
        if (state_->config) AConfiguration_getLanguage(state_->config, language);
        ui::setJapanese(std::strncmp(language, "ja", 2) == 0);
        if (!session_) session_ = std::make_unique<Session>(audio_);
    }

    void closeWindow() {
        if (!window_) return;
        ANativeWindow_release(window_);
        window_ = nullptr;
    }

    void present() {
        ANativeWindow_Buffer buffer{};
        if (ANativeWindow_lock(window_, &buffer, nullptr) != 0) return;
        Canvas canvas{static_cast<std::uint32_t *>(buffer.bits), buffer.width,
                      buffer.height, buffer.stride};
        canvas.fill(Rect{0, 0, canvas.width, canvas.height}, 0x000000);

        // The system may reserve a strip for the taskbar or gesture bar; lay
        // the game out inside the reported content rectangle instead.
        contentTop_ = 0;
        int available = canvas.height;
        const ARect &content = state_->contentRect;
        if (content.bottom > content.top && content.right > content.left &&
            content.top >= 0 && content.bottom <= canvas.height) {
            contentTop_ = content.top;
            available = content.bottom - content.top;
        }
        Canvas view{canvas.pixels + static_cast<std::size_t>(contentTop_) * canvas.stride,
                    canvas.width, available, canvas.stride};

        ui_ = layout(view.width, view.height);
        blitGame(view, ui_);
        drawControls(view, ui_);

        ANativeWindow_unlockAndPost(window_);
    }

    Ui layout(int width, int height) {
        Ui ui;
        ui.width = width;
        ui.height = height;

        // Foldables can be twice as wide as a phone; cap the controls in dp so
        // they stay thumb sized instead of scaling with the panel.
        const int dpi = state_ && state_->config ? AConfiguration_getDensity(state_->config) : 0;
        const float density = dpi > 0 ? static_cast<float>(dpi) / 160.0f : 1.0f;
        const auto dp = [density](float value) {
            return static_cast<int>(value * density);
        };

        const float controlsMin = width * 0.30f;
        float gameHeight = std::min(width * kGameHeight / static_cast<float>(kGameWidth),
                                    height - controlsMin);
        float gameWidth = gameHeight * kGameWidth / static_cast<float>(kGameHeight);
        if (gameWidth > width) {
            gameWidth = static_cast<float>(width);
            gameHeight = gameWidth * kGameHeight / static_cast<float>(kGameWidth);
        }
        ui.game.width = static_cast<int>(gameWidth);
        ui.game.height = static_cast<int>(gameHeight);
        ui.game.x = (width - ui.game.width) / 2;
        ui.game.y = 0;
        ui.controlsTop = ui.game.y + ui.game.height;

        const int controlsHeight = height - ui.controlsTop;
        const int margin = std::min(static_cast<int>(width * 0.035f), dp(28));
        const int side = std::min(std::min(static_cast<int>(width * 0.40f),
                                           static_cast<int>(controlsHeight * 0.62f)),
                                  dp(220));
        ui.dpad = Rect{margin, ui.controlsTop + (controlsHeight - side) / 2, side, side};

        const int large = std::min(static_cast<int>(width * 0.17f), dp(96));
        const int small = std::min(static_cast<int>(width * 0.15f), dp(84));
        ui.confirm = Rect{width - margin - large,
                          ui.controlsTop + static_cast<int>(controlsHeight * 0.16f),
                          large, large};
        ui.pause = Rect{ui.confirm.x - small - std::min(static_cast<int>(width * 0.05f), dp(24)),
                        ui.confirm.y + static_cast<int>(large * 0.55f), small, small};

        const int pillWidth = std::min(static_cast<int>(width * 0.115f), dp(96));
        const int pillHeight = std::min(static_cast<int>(width * 0.075f), dp(34));
        ui.restart = Rect{margin, ui.controlsTop + static_cast<int>(controlsHeight * 0.05f),
                          pillWidth, pillHeight};
        ui.undo = Rect{margin + pillWidth + static_cast<int>(width * 0.035f),
                       ui.restart.y, pillWidth, pillHeight};

        const int widePill = std::min(static_cast<int>(width * 0.17f), dp(140));
        const int pillGap = std::min(static_cast<int>(width * 0.03f), dp(20));
        const int pillsTop = height - margin - pillHeight;
        ui.menu = Rect{(width - widePill * 2 - pillGap) / 2, pillsTop, widePill,
                       pillHeight};
        ui.sound = Rect{ui.menu.x + widePill + pillGap, pillsTop, widePill, pillHeight};

        if (ui.restart.y + ui.restart.height > ui.dpad.y - margin) {
            ui.dpad.y = ui.restart.y + ui.restart.height + margin;
            if (ui.dpad.y + ui.dpad.height > height - margin) {
                ui.dpad.y = height - margin - ui.dpad.height;
            }
        }
        return ui;
    }

    void blitGame(Canvas &canvas, const Ui &ui) {
        const Pixel *source = renderer_.pixels();
        const int targetWidth = ui.game.width;
        const int targetHeight = ui.game.height;
        if (targetWidth <= 0 || targetHeight <= 0) return;

        for (int y = 0; y < targetHeight; ++y) {
            const int sourceY = y * kGameHeight / targetHeight;
            const Pixel *row = source + static_cast<std::size_t>(sourceY) * kGameWidth;
            std::uint32_t *target = canvas.pixels +
                static_cast<std::size_t>(ui.game.y + y) * canvas.stride + ui.game.x;
            for (int x = 0; x < targetWidth; ++x) {
                const Pixel value = row[x * kGameWidth / targetWidth];
                target[x] = 0xff000000u | ((value & 0x0000ffu) << 16) |
                            (value & 0x00ff00u) | ((value >> 16) & 0x0000ffu);
            }
        }
    }

    void drawControls(Canvas &canvas, const Ui &ui) {
        canvas.fill(Rect{0, ui.controlsTop, canvas.width,
                         canvas.height - ui.controlsTop}, kYellow);
        canvas.fill(Rect{0, ui.controlsTop, canvas.width, 3}, kYellowLine);

        drawDpad(canvas, ui);
        drawCircleButton(canvas, ui.confirm, VK_SPACE, "A", kRed, kRedPressed);
        drawCircleButton(canvas, ui.pause, 'P', "B", kRed, kRedPressed);
        drawPill(canvas, ui.restart, 'R', "R", kWhite, kWhitePressed, kAmber);
        drawPill(canvas, ui.undo, 'Z', "Z", kWhite, kWhitePressed, kAmber);
        drawPill(canvas, ui.menu, VK_ESCAPE, "MENU", kSlate, kSlatePressed, kWhite);
        drawPill(canvas, ui.sound, 'M', "SOUND", kSlate, kSlatePressed, kWhite);
    }

    void drawDpad(Canvas &canvas, const Ui &ui) {
        const int side = ui.dpad.width;
        const int arm = side / 3;

        const int corner = std::max(2, side / 28);
        canvas.roundedRect(Rect{ui.dpad.x + arm, ui.dpad.y + 2, arm, side}, corner, 0xc4a43d);
        canvas.roundedRect(Rect{ui.dpad.x, ui.dpad.y + arm + 2, side, arm}, corner, 0xc4a43d);
        canvas.gradientCross(ui.dpad, arm, corner, 0xffffff, 0xdee5ef);

        Rect active;
        if (visual_[VK_UP]) active = Rect{ui.dpad.x + arm, ui.dpad.y, arm, arm};
        else if (visual_[VK_DOWN]) active = Rect{ui.dpad.x + arm, ui.dpad.y + arm * 2, arm, arm};
        else if (visual_[VK_LEFT]) active = Rect{ui.dpad.x, ui.dpad.y + arm, arm, arm};
        else if (visual_[VK_RIGHT]) active = Rect{ui.dpad.x + arm * 2, ui.dpad.y + arm, arm, arm};
        if (active.width > 0) canvas.roundedRect(active, corner, kWhitePressed);

        const int centerX = ui.dpad.x + side / 2;
        const int centerY = ui.dpad.y + side / 2;
        const int tip = arm / 2;
        const int base = arm / 3;

        canvas.triangle(centerX, ui.dpad.y + tip / 2,
                        centerX - base, ui.dpad.y + arm - tip / 2,
                        centerX + base, ui.dpad.y + arm - tip / 2, kAmber);
        canvas.triangle(centerX, ui.dpad.y + side - tip / 2,
                        centerX - base, ui.dpad.y + arm * 2 + tip / 2,
                        centerX + base, ui.dpad.y + arm * 2 + tip / 2, kAmber);
        canvas.triangle(ui.dpad.x + tip / 2, centerY,
                        ui.dpad.x + arm - tip / 2, centerY - base,
                        ui.dpad.x + arm - tip / 2, centerY + base, kAmber);
        canvas.triangle(ui.dpad.x + side - tip / 2, centerY,
                        ui.dpad.x + arm * 2 + tip / 2, centerY - base,
                        ui.dpad.x + arm * 2 + tip / 2, centerY + base, kAmber);
    }

    void drawCircleButton(Canvas &canvas, const Rect &area, int key,
                          const char *label, std::uint32_t color,
                          std::uint32_t pressedColor) {
        const int radius = area.width / 2;
        const int cx = area.x + radius;
        const int cy = area.y + radius;
        const std::uint32_t base = visual_[key] ? pressedColor : color;
        canvas.circle(cx, cy + 2, radius, 0xc4a43d);
        canvas.circle(cx, cy, radius, Canvas::mix(base, 0x000000, 0.14f));
        canvas.gradientCircle(cx, cy, std::max(1, radius - 1),
                              Canvas::mix(base, 0xffffff, 0.22f),
                              Canvas::mix(base, 0x000000, 0.08f));
        canvas.text(label, cx, cy, std::max(2, radius / 6), kWhite);
    }

    void drawPill(Canvas &canvas, const Rect &area, int key, const char *label,
                  std::uint32_t color, std::uint32_t pressedColor,
                  std::uint32_t textColor) {
        const int radius = area.height / 2;
        const std::uint32_t base = visual_[key] ? pressedColor : color;
        canvas.roundedRect(Rect{area.x, area.y + 2, area.width, area.height}, radius, 0xc4a43d);
        canvas.roundedRect(area, radius, Canvas::mix(base, 0x000000, 0.12f));
        canvas.gradientRoundedRect(Rect{area.x + 1, area.y + 1,
                                        area.width - 2, area.height - 2},
                                   std::max(1, radius - 1),
                                   Canvas::mix(base, 0xffffff, 0.22f),
                                   Canvas::mix(base, 0x000000, 0.08f));
        canvas.text(label, area.x + area.width / 2, area.y + area.height / 2,
                    std::max(2, radius / 8), textColor);
    }

    int32_t handleInput(AInputEvent *event) {
        if (!session_) return 0;
        const int32_t type = AInputEvent_getType(event);
        if (type == AINPUT_EVENT_TYPE_KEY) return handleKey(event);
        if (type != AINPUT_EVENT_TYPE_MOTION) return 0;

        const Ui ui = ui_.width > 0
            ? ui_
            : layout(ANativeWindow_getWidth(window_),
                     ANativeWindow_getHeight(window_) - contentTop_);
        const int32_t action = AMotionEvent_getAction(event);
        const int32_t masked = action & AMOTION_EVENT_ACTION_MASK;
        const std::size_t index = static_cast<std::size_t>(
            (action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >>
            AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT);

        switch (masked) {
            case AMOTION_EVENT_ACTION_DOWN:
            case AMOTION_EVENT_ACTION_POINTER_DOWN:
                touchDown(event, index, ui);
                return 1;
            case AMOTION_EVENT_ACTION_MOVE:
                touchMove(event, ui);
                return 1;
            case AMOTION_EVENT_ACTION_UP:
            case AMOTION_EVENT_ACTION_POINTER_UP:
                touchUp(event, index);
                return 1;
            case AMOTION_EVENT_ACTION_CANCEL:
                releaseAll();
                return 1;
            default:
                return 0;
        }
    }

    int32_t handleKey(AInputEvent *event) {
        if (AKeyEvent_getKeyCode(event) != AKEYCODE_BACK) return 0;
        if (AKeyEvent_getAction(event) != AKEY_EVENT_ACTION_DOWN) return 1;
        if (session_->inMenu()) {
            ANativeActivity_finish(state_->activity);
        } else {
            keyDown(VK_ESCAPE);
            keyUp(VK_ESCAPE);
        }
        return 1;
    }

    void touchDown(AInputEvent *event, std::size_t index, const Ui &ui) {
        const int pointerId = AMotionEvent_getPointerId(event, index);
        const int x = static_cast<int>(AMotionEvent_getX(event, index));
        const int y = static_cast<int>(AMotionEvent_getY(event, index)) - contentTop_;

        if (session_->inMenu() && ui.game.contains(x, y)) {
            input_.mouseX = (x - ui.game.x) * kGameWidth / ui.game.width;
            input_.mouseY = (y - ui.game.y) * kGameHeight / ui.game.height;
            input_.mouseClick = true;
            haptic(false);
            return;
        }

        const int key = hitTest(x, y, ui);
        if (!key) return;
        for (Slot &slot : slots_) {
            if (slot.pointerId >= 0) continue;
            slot.pointerId = pointerId;
            slot.key = key;
            keyDown(key);
            return;
        }
    }

    void touchMove(AInputEvent *event, const Ui &ui) {
        const std::size_t count = AMotionEvent_getPointerCount(event);
        for (std::size_t i = 0; i < count; ++i) {
            const int pointerId = AMotionEvent_getPointerId(event, i);
            const int x = static_cast<int>(AMotionEvent_getX(event, i));
            const int y = static_cast<int>(AMotionEvent_getY(event, i)) - contentTop_;
            for (Slot &slot : slots_) {
                if (slot.pointerId != pointerId) continue;
                if (!isDirection(slot.key)) {
                    if (!controlContains(ui, slot.key, x, y)) {
                        keyUp(slot.key);
                        slot.key = 0;
                    }
                    continue;
                }
                const int key = hitTest(x, y, ui);
                if (key == slot.key) continue;
                keyUp(slot.key);
                slot.key = key;
                if (key) keyDown(key);
            }
        }
    }

    void touchUp(AInputEvent *event, std::size_t index) {
        const int pointerId = AMotionEvent_getPointerId(event, index);
        for (Slot &slot : slots_) {
            if (slot.pointerId != pointerId) continue;
            if (slot.key) keyUp(slot.key);
            slot.pointerId = -1;
            slot.key = 0;
        }
    }

    void releaseAll() {
        for (Slot &slot : slots_) {
            if (slot.key) keyUp(slot.key);
            slot.pointerId = -1;
            slot.key = 0;
        }
    }

    static bool controlContains(const Ui &ui, int key, int x, int y) {
        const std::pair<const Rect *, int> buttons[] = {
            {&ui.confirm, VK_SPACE}, {&ui.pause, 'P'}, {&ui.restart, 'R'},
            {&ui.undo, 'Z'},         {&ui.menu, VK_ESCAPE}, {&ui.sound, 'M'},
        };
        for (const auto &button : buttons) {
            if (button.second == key) return button.first->contains(x, y);
        }
        return ui.dpad.contains(x, y);
    }

    int hitTest(int x, int y, const Ui &ui) const {
        if (ui.dpad.contains(x, y)) {
            const float dx = x - (ui.dpad.x + ui.dpad.width * 0.5f);
            const float dy = y - (ui.dpad.y + ui.dpad.height * 0.5f);
            return keyForDirection(dx, dy, ui.dpad.width * 0.12f);
        }
        const std::pair<const Rect *, int> buttons[] = {
            {&ui.confirm, VK_SPACE}, {&ui.pause, 'P'}, {&ui.restart, 'R'},
            {&ui.undo, 'Z'},         {&ui.menu, VK_ESCAPE}, {&ui.sound, 'M'},
        };
        for (const auto &button : buttons) {
            if (button.first->contains(x, y)) return button.second;
        }
        return 0;
    }

    void haptic(bool medium) {
        JNIEnv *env = nullptr;
        state_->activity->vm->AttachCurrentThread(&env, nullptr);
        if (!env || env->PushLocalFrame(64) < 0) return;
        auto clearException = [env]() {
            if (env->ExceptionCheck()) env->ExceptionClear();
        };

        jclass buildVersion = env->FindClass("android/os/Build$VERSION");
        jfieldID sdkField = env->GetStaticFieldID(buildVersion, "SDK_INT", "I");
        const jint sdk = env->GetStaticIntField(buildVersion, sdkField);
        jobject activity = state_->activity->clazz;
        jclass activityClass = env->GetObjectClass(activity);
        jmethodID getSystemService = env->GetMethodID(activityClass, "getSystemService",
                                                       "(Ljava/lang/String;)Ljava/lang/Object;");
        jobject vibrator = nullptr;
        if (sdk >= 31) {
            jstring service = env->NewStringUTF("vibrator_manager");
            jobject manager = env->CallObjectMethod(activity, getSystemService, service);
            jclass managerClass = env->GetObjectClass(manager);
            jmethodID getDefault = env->GetMethodID(managerClass, "getDefaultVibrator",
                                                     "()Landroid/os/Vibrator;");
            vibrator = env->CallObjectMethod(manager, getDefault);
        } else {
            jstring service = env->NewStringUTF("vibrator");
            vibrator = env->CallObjectMethod(activity, getSystemService, service);
        }
        clearException();
        if (!vibrator) {
            env->PopLocalFrame(nullptr);
            return;
        }

        jclass vibratorClass = env->GetObjectClass(vibrator);
        jmethodID hasVibrator = env->GetMethodID(vibratorClass, "hasVibrator", "()Z");
        if (!env->CallBooleanMethod(vibrator, hasVibrator)) {
            env->PopLocalFrame(nullptr);
            return;
        }

        jobject effect = nullptr;
        jclass effectClass = nullptr;
        if (sdk >= 26) effectClass = env->FindClass("android/os/VibrationEffect");
        if (sdk >= 31) {
            jclass compositionClass = env->FindClass("android/os/VibrationEffect$Composition");
            jmethodID constructor = env->GetMethodID(compositionClass, "<init>", "()V");
            jobject composition = env->NewObject(compositionClass, constructor);
            const jint primitive = medium ? 1 : 2;
            jmethodID hasPrimitive = env->GetMethodID(vibratorClass, "hasPrimitive", "(I)Z");
            const jboolean supported = hasPrimitive &&
                env->CallBooleanMethod(vibrator, hasPrimitive, primitive);
            if (supported) {
                jmethodID addPrimitive = env->GetMethodID(compositionClass, "addPrimitive",
                    "(IF)Landroid/os/VibrationEffect$Composition;");
                env->CallObjectMethod(composition, addPrimitive, primitive,
                                      medium ? 0.8f : 0.5f);
                jmethodID compose = env->GetMethodID(compositionClass, "compose",
                                                      "()Landroid/os/VibrationEffect;");
                effect = env->CallObjectMethod(composition, compose);
            }
            clearException();
        }
        if (!effect && sdk >= 29) {
            jmethodID createPredefined = env->GetStaticMethodID(effectClass, "createPredefined",
                "(I)Landroid/os/VibrationEffect;");
            effect = env->CallStaticObjectMethod(effectClass, createPredefined, medium ? 0 : 2);
            clearException();
        }
        if (!effect && sdk >= 26) {
            jmethodID hasAmplitude = env->GetMethodID(vibratorClass, "hasAmplitudeControl", "()Z");
            const jboolean amplitudeControl = env->CallBooleanMethod(vibrator, hasAmplitude);
            const jint amplitude = amplitudeControl ? (medium ? 150 : 85) : -1;
            jmethodID createOneShot = env->GetStaticMethodID(effectClass, "createOneShot",
                "(JI)Landroid/os/VibrationEffect;");
            effect = env->CallStaticObjectMethod(effectClass, createOneShot,
                                                  medium ? 24LL : 12LL, amplitude);
            clearException();
        }
        if (effect) {
            jmethodID vibrate = env->GetMethodID(vibratorClass, "vibrate",
                                                  "(Landroid/os/VibrationEffect;)V");
            env->CallVoidMethod(vibrator, vibrate, effect);
        } else {
            jmethodID vibrate = env->GetMethodID(vibratorClass, "vibrate", "(J)V");
            env->CallVoidMethod(vibrator, vibrate, medium ? 24LL : 12LL);
        }
        clearException();
        env->PopLocalFrame(nullptr);
    }

    void keyDown(int key) {
        input_.down[key] = true;
        input_.pressed[key] = true;
        pendingPress_[key] = true;
        visual_[key] = true;
        for (int i = 0; i < 4; ++i) {
            if (directions_[i] == key) repeatAt_[i] = now() + 0.30;
        }
        haptic(key == VK_SPACE || key == 'P');
    }

    void keyUp(int key) {
        input_.down[key] = false;
        visual_[key] = false;
    }

    static double now() {
        timespec ts{};
        clock_gettime(CLOCK_MONOTONIC, &ts);
        return static_cast<double>(ts.tv_sec) + ts.tv_nsec / 1e9;
    }

    android_app *state_;
    ANativeWindow *window_ = nullptr;
    Renderer renderer_;
    Audio audio_;
    std::unique_ptr<Session> session_;
    Input input_;
    Ui ui_;
    int contentTop_ = 0;
    std::array<bool, 256> pendingPress_{};
    std::array<bool, 256> visual_{};
    double repeatAt_[4]{};
    const int directions_[4] = {VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN};
    struct Slot {
        int pointerId = -1;
        int key = 0;
    };
    Slot slots_[10];
};

}  // namespace

void android_main(android_app *state) {
    App app(state);
    app.run();
}
