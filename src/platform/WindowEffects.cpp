#include "platform/WindowEffects.h"

#include <QWindow>

#include <windows.h>
#include <dwmapi.h>

// Present in current SDKs; defined defensively for older ones.
#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#ifndef DWMWA_SYSTEMBACKDROP_TYPE
#define DWMWA_SYSTEMBACKDROP_TYPE 38
#endif

namespace eqo::platform {

namespace {

HWND hwndOf(QWindow* window)
{
    return window ? reinterpret_cast<HWND>(window->winId()) : nullptr;
}

DWORD backdropValue(Backdrop type)
{
    switch (type) {
    case Backdrop::Mica: return 2;      // DWMSBT_MAINWINDOW
    case Backdrop::Acrylic: return 3;   // DWMSBT_TRANSIENTWINDOW
    case Backdrop::MicaAlt: return 4;   // DWMSBT_TABBEDWINDOW
    case Backdrop::None: return 1;      // DWMSBT_NONE
    }
    return 1;
}

} // namespace

bool applyDarkTitleBar(QWindow* window, bool dark)
{
    const HWND hwnd = hwndOf(window);
    if (!hwnd)
        return false;
    const BOOL value = dark ? TRUE : FALSE;
    return SUCCEEDED(DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE,
                                           &value, sizeof(value)));
}

bool applyBackdrop(QWindow* window, Backdrop type)
{
    const HWND hwnd = hwndOf(window);
    if (!hwnd)
        return false;

    // Extend the frame so the backdrop material covers the client area too.
    const MARGINS margins{-1, -1, -1, -1};
    DwmExtendFrameIntoClientArea(hwnd, &margins);

    const DWORD value = backdropValue(type);
    return SUCCEEDED(DwmSetWindowAttribute(hwnd, DWMWA_SYSTEMBACKDROP_TYPE,
                                           &value, sizeof(value)));
}

} // namespace eqo::platform
