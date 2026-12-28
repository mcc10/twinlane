#if defined (_WIN32)
 #define WIN32_LEAN_AND_MEAN
 #define NOMINMAX
 #include <windows.h>
// A window that is only looked at: the mouse and the keys go to whatever is below it, also when that belongs to another program.
void letThrough (void* window)
{
    if (auto h = (HWND) window) { SetWindowLongPtrW (h, GWL_EXSTYLE, GetWindowLongPtrW (h, GWL_EXSTYLE) | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW); SetWindowPos (h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); }
}
bool letsThrough (void* window) { RECT r {}; auto h = (HWND) window; if (! h || ! GetWindowRect (h, &r)) return false; return WindowFromPoint ({ (r.left + r.right) / 2, (r.top + r.bottom) / 2 }) != h; }
bool escapeIsDown() { return (GetAsyncKeyState (VK_ESCAPE) & 0x8001) != 0; } // also while another program has the keyboard; the low bit: it was, since the last time
// The whole screen in negative, by Windows' own magnifier. Windows ends it by itself when the program ends, also after a crash.
bool invertScreen (float a) // 0: as it is, 1: all the way round, and between them a mix of the two
{
    struct Effect { float m[5][5]; }; static const auto lib = LoadLibraryW (L"Magnification.dll"); if (! lib) return false; using Plain = BOOL (WINAPI*)(); using Set = BOOL (WINAPI*) (Effect*); static const auto begin = (Plain) (void*) GetProcAddress (lib, "MagInitialize"); static const auto set = (Set) (void*) GetProcAddress (lib, "MagSetFullscreenColorEffect"); if (! begin || ! set) return false;
    static const bool ready = begin() != 0; if (! ready) return false; Effect e {}; for (int k = 0; k < 5; ++k) e.m[k][k] = 1; for (int k = 0; k < 3; ++k) { e.m[k][k] = 1 - 2 * a; e.m[4][k] = a; } return set (&e) != 0;
}
bool canInvertScreen() { return true; }
#elif defined (__linux__)
 #include <dlfcn.h>
// The same on Linux: a window whose shape for the mouse is empty. Loaded by name, as JUCE does.
template <typename F> static F named (const char* library, const char* name) { auto* l = dlopen (library, RTLD_LAZY); return l ? reinterpret_cast<F> (dlsym (l, name)) : nullptr; }
void letThrough (void* window)
{
    auto open = named<void* (*) (const char*)> ("libX11.so.6", "XOpenDisplay"); auto close = named<int (*) (void*)> ("libX11.so.6", "XCloseDisplay"); auto shape = named<void (*) (void*, unsigned long, int, int, int, void*, int, int, int)> ("libXext.so.6", "XShapeCombineRectangles"); if (! open || ! close || ! shape) return;
    if (auto* d = open (nullptr)) { shape (d, (unsigned long) window, 2, 0, 0, nullptr, 0, 0, 0); close (d); }
}
bool letsThrough (void* window)
{
    auto open = named<void* (*) (const char*)> ("libX11.so.6", "XOpenDisplay"); auto close = named<int (*) (void*)> ("libX11.so.6", "XCloseDisplay"); auto get = named<void* (*) (void*, unsigned long, int, int*, int*)> ("libXext.so.6", "XShapeGetRectangles"); if (! open || ! close || ! get) return false;
    int n = -1, order = 0; if (auto* d = open (nullptr)) { get (d, (unsigned long) window, 2, &n, &order); close (d); } return n == 0;
}
#else
void letThrough (void*) {}
bool letsThrough (void*) { return true; }
#endif
#if ! defined (_WIN32)
#include <juce_gui_basics/juce_gui_basics.h>
bool invertScreen (float) { return false; }
bool canInvertScreen() { return false; }
bool escapeIsDown() { return juce::KeyPress::isKeyCurrentlyDown (juce::KeyPress::escapeKey); }
#endif
