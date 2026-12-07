#pragma once

#include "audio.hpp"
#include "core.hpp"
#include "games/airfight.hpp"
#include "games/breakout.hpp"
#include "games/racing.hpp"
#include "games/snake.hpp"
#include "games/sokoban.hpp"
#include "games/tetris.hpp"
#include "brand.hpp"
#include "menu.hpp"
#include "renderer.hpp"

#include <memory>
#include <stdexcept>
#include <string>
#include <windowsx.h>

const wchar_t *localizedTitle() {
    const LANGID language = GetUserDefaultUILanguage();
    if (PRIMARYLANGID(language) == LANG_CHINESE) {
        switch (SUBLANGID(language)) {
            case SUBLANG_CHINESE_TRADITIONAL:
            case SUBLANG_CHINESE_HONGKONG:
            case SUBLANG_CHINESE_MACAU:
                return L"像素方塊廳";
            default:
                return L"像素方块厅";
        }
    }
    if (PRIMARYLANGID(language) == LANG_JAPANESE) return L"ピクセルブロック";
    return L"Pixelblock";
}

class App {
public:
    explicit App(HINSTANCE instance) : instance_(instance) {
        ui::setJapanese(PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_JAPANESE);
        WNDCLASSEXW windowClass{};
        windowClass.cbSize = sizeof(windowClass);
        windowClass.style = CS_HREDRAW | CS_VREDRAW;
        windowClass.lpfnWndProc = &App::windowProc;
        windowClass.hInstance = instance_;
        windowClass.hCursor = LoadCursorA(nullptr, IDC_ARROW);
        windowClass.hIcon = static_cast<HICON>(LoadImageW(
            instance_, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXICON),
            GetSystemMetrics(SM_CYICON), LR_SHARED));
        windowClass.hIconSm = static_cast<HICON>(LoadImageW(
            instance_, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON),
            GetSystemMetrics(SM_CYSMICON), LR_SHARED));
        windowClass.lpszClassName = brand::kWindowClass;
        if (!RegisterClassExW(&windowClass) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
            throw std::runtime_error("Cannot register the window class.");
        }

        const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
        RECT windowRect{0, 0, kScreenWidth, kScreenHeight};
        AdjustWindowRectEx(&windowRect, style, FALSE, 0);
        const int width = windowRect.right - windowRect.left;
        const int height = windowRect.bottom - windowRect.top;
        const int x = std::max(0, (GetSystemMetrics(SM_CXSCREEN) - width) / 2);
        const int y = std::max(0, (GetSystemMetrics(SM_CYSCREEN) - height) / 2);
        g_app = this;
        window_ = CreateWindowExW(0, brand::kWindowClass, localizedTitle(), style, x, y,
                                  width, height, nullptr, nullptr, instance_, nullptr);
        if (!window_) throw std::runtime_error("Cannot create the game window.");
        if (!renderer_.create(window_)) throw std::runtime_error("Cannot initialize the renderer.");

        games_[0] = std::make_unique<TetrisGame>();
        games_[1] = std::make_unique<BreakoutGame>();
        games_[2] = std::make_unique<SnakeGame>();
        games_[3] = std::make_unique<RacingGame>();
        games_[4] = std::make_unique<SokobanGame>();
        games_[5] = std::make_unique<AirfightGame>();

        ShowWindow(window_, SW_SHOW);
        UpdateWindow(window_);
    }

    ~App() {
        if (window_) DestroyWindow(window_);
        if (g_app == this) g_app = nullptr;
    }

    App(const App &) = delete;
    App &operator=(const App &) = delete;

    int run() {
        bool running = true;
        FrameTimer timer;
        while (running) {
            MSG message{};
            while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
                if (message.message == WM_QUIT) {
                    running = false;
                    break;
                }
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }
            if (!running) break;

            const float dt = timer.tick();

            if (input_.justPressed('M')) audio_.toggle();
            if (screen_ == Screen::Menu) {
                if (input_.justPressed(VK_ESCAPE)) break;
                const int choice = menu_.update(input_);
                if (choice >= 0) startGame(choice);
            } else {
                if (input_.justPressed(VK_ESCAPE)) {
                    if (games_[current_]->paused()) games_[current_]->togglePause();
                    screen_ = Screen::Menu;
                } else {
                    if (input_.justPressed('R')) games_[current_]->reset();
                    if (input_.justPressed('P')) games_[current_]->togglePause();
                    if (!games_[current_]->paused()) games_[current_]->update(dt, input_, audio_);
                }
            }

            if (screen_ == Screen::Menu) menu_.render(renderer_);
            else games_[current_]->render(renderer_);
            renderFooter();
            if (screen_ == Screen::Game && games_[current_]->paused()) {
                renderer_.overlay("PAUSED", "PRESS P", 0xf4e99b, games_[current_]->playfield());
            }
            renderer_.present();

            input_.pressed.fill(false);
            input_.mouseClick = false;
            Sleep(8);
        }
        return 0;
    }

private:
    enum class Screen { Menu, Game };

    static App *g_app;

    static LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
        App *app = g_app;
        if (!app) return DefWindowProcW(window, message, wParam, lParam);
        switch (message) {
            case WM_KEYDOWN:
                if (wParam < 256) {
                    app->input_.down[wParam] = true;
                    if ((lParam & 0x40000000) == 0) app->input_.pressed[wParam] = true;
                }
                return 0;
            case WM_KEYUP:
                if (wParam < 256) app->input_.down[wParam] = false;
                return 0;
            case WM_LBUTTONDOWN:
                app->input_.mouseClick = true;
                app->input_.mouseX = GET_X_LPARAM(lParam);
                app->input_.mouseY = GET_Y_LPARAM(lParam);
                return 0;
            case WM_ACTIVATEAPP:
                if (!wParam) app->input_.down.fill(false);
                return 0;
            case WM_ERASEBKGND:
                return 1;
            case WM_PAINT: {
                PAINTSTRUCT paint{};
                BeginPaint(window, &paint);
                app->renderer_.present();
                EndPaint(window, &paint);
                return 0;
            }
            case WM_CLOSE:
                DestroyWindow(window);
                return 0;
            case WM_DESTROY:
                PostQuitMessage(0);
                return 0;
            default:
                return DefWindowProcW(window, message, wParam, lParam);
        }
    }

    void startGame(int index) {
        current_ = index;
        games_[current_]->reset();
        input_.pressed.fill(false);
        input_.mouseClick = false;
        screen_ = Screen::Game;
    }

    void renderFooter() {
        const std::string sound = audio_.muted() ? "M SOUND OFF" : "M SOUND ON";
        if (screen_ == Screen::Menu) {
            renderer_.text("ARROWS SELECT  ENTER PLAY  ESC QUIT  " + sound, 30, 668, 2, 0xbec6df);
        } else {
            renderer_.text("ESC MENU  P PAUSE  R RESTART  " + sound, 30, 668, 2, 0xbec6df);
        }
    }

    HINSTANCE instance_ = nullptr;
    HWND window_ = nullptr;
    Renderer renderer_;
    Audio audio_;
    Menu menu_;
    std::array<std::unique_ptr<Game>, 6> games_{};
    Input input_;
    Screen screen_ = Screen::Menu;
    int current_ = 0;
};

inline App *App::g_app = nullptr;
