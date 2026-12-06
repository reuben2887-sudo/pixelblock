#include "app.hpp"
#include "brand.hpp"

#include <cstdio>

namespace {

using SetProcessDpiAwareFn = BOOL(WINAPI *)();

// SetProcessDPIAware only exists on Vista and newer. Resolve it at runtime so
// the same executable still starts on Windows XP, where it is absent.
void enableDpiAwareness() {
    const HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (!user32) return;
    const auto setDpiAware = reinterpret_cast<SetProcessDpiAwareFn>(
        reinterpret_cast<void *>(GetProcAddress(user32, "SetProcessDPIAware")));
    if (setDpiAware) setDpiAware();
}

}  // namespace

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int) {
    enableDpiAwareness();
    try {
        App app(instance);
        return app.run();
    } catch (const std::exception &error) {
        std::fprintf(stderr, "%s: %s\n", brand::kErrorName, error.what());
        MessageBoxA(nullptr, error.what(), brand::kErrorName, MB_OK | MB_ICONERROR);
        return 1;
    }
}
