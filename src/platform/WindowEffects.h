#pragma once

class QWindow;

namespace eqo::platform {

enum class Backdrop {
    None,
    Mica,     // DWMSBT_MAINWINDOW
    Acrylic,  // DWMSBT_TRANSIENTWINDOW
    MicaAlt,  // DWMSBT_TABBEDWINDOW
};

// Forces the DWM dark title bar / dark Mica palette regardless of the system
// app-mode setting. Requires Windows 11.
bool applyDarkTitleBar(QWindow* window, bool dark = true);

// Applies a system backdrop material behind the window. The window's own
// background must be (semi-)transparent for the material to show through the
// client area. Requires Windows 11 22H2+.
bool applyBackdrop(QWindow* window, Backdrop type);

} // namespace eqo::platform
