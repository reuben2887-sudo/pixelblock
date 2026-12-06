#include <windows.h>

/*
 * libgcc's __gthr_win32_equal imports GetThreadId, which only exists on
 * Windows Vista and newer. This single-threaded game never calls that
 * helper, but a static import would still stop the executable from loading
 * on Windows XP. Point the import slot at an XP-safe fallback instead.
 */
static DWORD WINAPI pixelboy_get_thread_id(HANDLE thread) {
    if (thread == NULL || thread == GetCurrentThread()) {
        return GetCurrentThreadId();
    }
    return 0;
}

DWORD (WINAPI *pixelboy_get_thread_id_slot)(HANDLE)
    __asm__("__imp__GetThreadId@4") = pixelboy_get_thread_id;
