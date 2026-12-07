#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>
#include <unistd.h>
#include <vector>

#include "audio.hpp"
#include "core.hpp"
#include "brand.hpp"
#include "icon.hpp"
#include "renderer.hpp"
#include "session.hpp"

namespace {

int keyFromKeysym(KeySym symbol) {
    switch (symbol) {
        case XK_Left: return VK_LEFT;
        case XK_Right: return VK_RIGHT;
        case XK_Up: return VK_UP;
        case XK_Down: return VK_DOWN;
        case XK_Return:
        case XK_KP_Enter: return VK_RETURN;
        case XK_space: return VK_SPACE;
        case XK_Escape: return VK_ESCAPE;
        default: break;
    }
    if (symbol >= 'a' && symbol <= 'z') {
        return static_cast<int>(symbol - 'a' + 'A');
    }
    if (symbol >= 'A' && symbol <= 'Z') {
        return static_cast<int>(symbol);
    }
    return 0;
}

bool japaneseSystemLanguage() {
    const char *variables[] = {"LC_ALL", "LC_MESSAGES", "LANG"};
    for (const char *name : variables) {
        const char *value = std::getenv(name);
        if (value && *value) return std::string(value).find("ja") == 0;
    }
    return false;
}

std::string localizedTitle() {
    const char *variables[] = {"LC_ALL", "LC_MESSAGES", "LANG"};
    std::string locale;
    for (const char *name : variables) {
        const char *value = std::getenv(name);
        if (value && *value) {
            locale = value;
            break;
        }
    }
    if (locale.find("zh_TW") == 0 || locale.find("zh_HK") == 0 ||
        locale.find("zh_MO") == 0 || locale.find("zh_Hant") == 0) {
        return u8"像素方塊廳";
    }
    if (locale.find("ja") == 0) return u8"ピクセルブロック";
    if (locale.find("zh_CN") == 0 || locale.find("zh_SG") == 0 ||
        locale.find("zh_Hans") == 0) {
        return u8"像素方块厅";
    }
    return "Pixelblock";
}

void setWindowMetadata(Display *display, Window window) {
    const std::string title = localizedTitle();
    const Atom utf8 = XInternAtom(display, "UTF8_STRING", False);
    const Atom netWmName = XInternAtom(display, "_NET_WM_NAME", False);
    const Atom netWmIconName = XInternAtom(display, "_NET_WM_ICON_NAME", False);
    const auto *titleBytes = reinterpret_cast<const unsigned char *>(title.data());
    XChangeProperty(display, window, netWmName, utf8, 8, PropModeReplace,
                    titleBytes, static_cast<int>(title.size()));
    XChangeProperty(display, window, netWmIconName, utf8, 8, PropModeReplace,
                    titleBytes, static_cast<int>(title.size()));

    std::vector<unsigned long> iconData;
    const auto appendIcon = [&iconData](int size, const std::uint32_t *pixels) {
        iconData.push_back(size);
        iconData.push_back(size);
        for (int i = 0; i < size * size; ++i) iconData.push_back(pixels[i]);
    };
    appendIcon(16, embedded_icon::kIcon16);
    appendIcon(32, embedded_icon::kIcon32);
    appendIcon(48, embedded_icon::kIcon48);
    appendIcon(64, embedded_icon::kIcon64);
    const Atom netWmIcon = XInternAtom(display, "_NET_WM_ICON", False);
    XChangeProperty(display, window, netWmIcon, XA_CARDINAL, 32, PropModeReplace,
                    reinterpret_cast<const unsigned char *>(iconData.data()),
                    static_cast<int>(iconData.size()));

    char resourceName[64] = {};
    char resourceClass[64] = {};
    // The alt brand only changes the class name below.
    std::strncpy(resourceName, brand::kWindowName, sizeof(resourceName) - 1);
    std::strncpy(resourceClass, brand::kWindowClass, sizeof(resourceClass) - 1);
    XClassHint classHint{resourceName, resourceClass};
    XSetClassHint(display, window, &classHint);
}

}  // namespace

int main() {
    ui::setJapanese(japaneseSystemLanguage());
    Display *display = XOpenDisplay(nullptr);
    if (!display) {
        std::fprintf(stderr, "%s: cannot open the X11 display.\n", brand::kErrorName);
        return 1;
    }
    const int screen = DefaultScreen(display);
    const Window root = RootWindow(display, screen);
    const int width = kScreenWidth;
    const int height = kScreenHeight;

    Window window = XCreateSimpleWindow(display, root, 0, 0, width, height, 0,
                                        BlackPixel(display, screen),
                                        BlackPixel(display, screen));
    if (!window) {
        XCloseDisplay(display);
        std::fprintf(stderr, "%s: cannot create the game window.\n", brand::kErrorName);
        return 1;
    }
    XStoreName(display, window, brand::kWindowName);
    setWindowMetadata(display, window);
    XSelectInput(display, window,
                 KeyPressMask | KeyReleaseMask | ButtonPressMask | ExposureMask |
                     StructureNotifyMask | FocusChangeMask);

    Atom wmDelete = XInternAtom(display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(display, window, &wmDelete, 1);

    XSizeHints hints{};
    hints.flags = PMinSize | PMaxSize;
    hints.min_width = hints.max_width = width;
    hints.min_height = hints.max_height = height;
    XSetWMNormalHints(display, window, &hints);

    GC gc = XCreateGC(display, window, 0, nullptr);
    if (!gc) {
        XDestroyWindow(display, window);
        XCloseDisplay(display);
        std::fprintf(stderr, "%s: cannot create the graphics context.\n", brand::kErrorName);
        return 1;
    }

    Renderer renderer;
    XImage *image = XCreateImage(display, DefaultVisual(display, screen),
                                 static_cast<unsigned int>(DefaultDepth(display, screen)),
                                 ZPixmap, 0,
                                 const_cast<char *>(reinterpret_cast<const char *>(renderer.pixels())),
                                 width, height, 32, 0);
    if (!image) {
        XFreeGC(display, gc);
        XDestroyWindow(display, window);
        XCloseDisplay(display);
        std::fprintf(stderr, "%s: cannot create the framebuffer image.\n", brand::kErrorName);
        return 1;
    }

    Audio audio;
    Session session(audio);
    Input input;
    FrameTimer timer;
    bool running = true;

    XMapWindow(display, window);
    XFlush(display);

    while (running) {
        while (XPending(display) > 0) {
            XEvent event{};
            XNextEvent(display, &event);
            if (event.type == ClientMessage &&
                static_cast<Atom>(event.xclient.data.l[0]) == wmDelete) {
                running = false;
            } else if (event.type == KeyPress) {
                const int key = keyFromKeysym(XLookupKeysym(&event.xkey, 0));
                if (key) {
                    input.down[key] = true;
                    input.pressed[key] = true;
                }
            } else if (event.type == KeyRelease) {
                const int key = keyFromKeysym(XLookupKeysym(&event.xkey, 0));
                if (key) input.down[key] = false;
            } else if (event.type == ButtonPress && event.xbutton.button == Button1) {
                input.mouseClick = true;
                input.mouseX = event.xbutton.x;
                input.mouseY = event.xbutton.y;
            } else if (event.type == FocusOut) {
                input.down.fill(false);
                input.pressed.fill(false);
            } else if (event.type == Expose) {
                XPutImage(display, window, gc, image, 0, 0, 0, 0, width, height);
            }
        }
        if (!running) break;

        if (session.inMenu() && input.justPressed(VK_ESCAPE)) break;

        session.update(timer.tick(), input);
        session.render(renderer);
        XPutImage(display, window, gc, image, 0, 0, 0, 0, width, height);
        XFlush(display);

        input.pressed.fill(false);
        input.mouseClick = false;
        usleep(8000);
    }

    image->data = nullptr;
    XDestroyImage(image);
    XFreeGC(display, gc);
    XDestroyWindow(display, window);
    XCloseDisplay(display);
    return 0;
}
