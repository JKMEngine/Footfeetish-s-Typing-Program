// main.cpp - the program starts here (see wWinMain at the bottom).
// This file talks to Windows: it opens the window and reports key presses, mouse clicks and timers.
// You rarely need to change it.
//
// How a key press travels: WM_CHAR -> typeCharacter() in app.h -> TypingRound::type() in typing_round.h
//                          -> redraw() -> WM_PAINT -> drawApp() in screens.h
#include "screens.h"
#include <windowsx.h>

namespace {

constexpr UINT_PTR kClockTimer = 1;       // updates the countdown and live WPM
constexpr UINT_PTR kAnimationTimer = 2;   // runs only while the caret is moving

// Scale and offset that fit the fixed-size canvas into the window, centred.
struct Fit { float scale, x, y; };
Fit fitToWindow() {
    RECT rc;
    GetClientRect(window, &rc);
    const float s = std::max(0.1f, std::min(rc.right / theme::width, rc.bottom / theme::height));
    return {s, (rc.right - theme::width * s) / 2, (rc.bottom - theme::height * s) / 2};
}

// Draws into an off-screen bitmap first, then copies it over, which avoids flicker.
void paint(HDC dc) {
    RECT rc;
    GetClientRect(window, &rc);
    if (rc.right <= 0 || rc.bottom <= 0) return;
    HDC memory = CreateCompatibleDC(dc);
    HBITMAP bitmap = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
    HGDIOBJ old = SelectObject(memory, bitmap);
    bool animating;
    {
        Gdiplus::Graphics g(memory);
        g.Clear(Gdiplus::Color(theme::bg));
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);
        const Fit fit = fitToWindow();
        g.TranslateTransform(fit.x, fit.y);
        g.ScaleTransform(fit.scale, fit.scale);
        pointer.buttons.clear();
        Canvas canvas(g, pointer);
        animating = drawApp(canvas);
    }
    BitBlt(dc, 0, 0, rc.right, rc.bottom, memory, 0, 0, SRCCOPY);
    SelectObject(memory, old);
    DeleteObject(bitmap);
    DeleteDC(memory);
    if (animating) SetTimer(window, kAnimationTimer, 15, nullptr);
    else KillTimer(window, kAnimationTimer);
}

void activate(size_t index) {
    if (index >= pointer.buttons.size()) return;
    const auto action = pointer.buttons[index].action;   // copy: the action may rebuild the list
    action();
    redraw();
}

// Moves the focus ring to the nearest button in the direction of an arrow key.
void moveFocus(int dx, int dy) {
    const auto& b = pointer.buttons;
    if (b.empty()) return;
    if (pointer.focus < 0 || pointer.focus >= int(b.size())) {
        pointer.focus = 0;
    } else {
        auto centre = [](const RectF& r) { return PointF(r.X + r.Width / 2, r.Y + r.Height / 2); };
        const PointF from = centre(b[pointer.focus].rect);
        float best = 1e9f;
        int found = pointer.focus;
        for (int i = 0; i < int(b.size()); ++i) {
            const PointF to = centre(b[i].rect);
            const float along = (to.X - from.X) * dx + (to.Y - from.Y) * dy;
            const float across = std::fabs((to.X - from.X) * dy) + std::fabs((to.Y - from.Y) * dx);
            if (along < 4) continue;                       // not in that direction
            const float cost = along + 3 * across;         // prefer buttons straight ahead
            if (cost < best) { best = cost; found = i; }
        }
        pointer.focus = found;
    }
    menusHidden = false;
    redraw();
}

// Handles keys that are not text. Returns true if the key was used.
bool controlKey(WPARAM key) {
    switch (key) {
        case VK_TAB:
        case VK_ESCAPE: pointer.focus = -1; startRound(); return true;
        case VK_RETURN:
            if (pointer.focus >= 0) activate(size_t(pointer.focus));
            else if (screen == Results) continueAfterResults();
            return true;
        case VK_LEFT:  moveFocus(-1, 0); return true;
        case VK_RIGHT: moveFocus(1, 0); return true;
        case VK_UP:    moveFocus(0, -1); return true;
        case VK_DOWN:  moveFocus(0, 1); return true;
        case VK_BACK:
            if (screen == Typing) GetKeyState(VK_CONTROL) < 0 ? currentRound.backspaceWord() : currentRound.backspace();
            redraw();
            return true;
    }
    return false;
}

LRESULT CALLBACK windowProc(HWND h, UINT message, WPARAM wp, LPARAM lp) {
    static bool swallowChar = false;   // true when WM_KEYDOWN already handled the key
    switch (message) {
        case WM_PAINT: {
            PAINTSTRUCT ps;
            paint(BeginPaint(h, &ps));
            EndPaint(h, &ps);
            return 0;
        }
        case WM_ERASEBKGND: return 1;   // paint() covers everything
        case WM_SIZE: redraw(); return 0;
        case WM_GETMINMAXINFO:
            reinterpret_cast<MINMAXINFO*>(lp)->ptMinTrackSize = {760, 520};
            return 0;
        case WM_DPICHANGED: {   // moved to a monitor with another scale
            const RECT* r = reinterpret_cast<RECT*>(lp);
            SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
            return 0;
        }
        case WM_TIMER:
            if (wp == kAnimationTimer) redraw(); else onClockTick();
            return 0;

        case WM_KEYDOWN: swallowChar = controlKey(wp); return 0;
        case WM_CHAR:
            // Bit 30 of lp is set for auto-repeat, so holding a key counts once.
            // Characters outside ASCII are passed on as a wrong key.
            if (!swallowChar && screen == Typing && wp >= 32 && wp != 127 && !(lp & (1 << 30))) typeCharacter(wp < 127 ? char(wp) : '\x01');
            return 0;

        case WM_MOUSEMOVE:
        case WM_LBUTTONDOWN: {
            const Fit fit = fitToWindow();
            const PointF at((GET_X_LPARAM(lp) - fit.x) / fit.scale, (GET_Y_LPARAM(lp) - fit.y) / fit.scale);
            const bool moved = std::fabs(at.X - pointer.mouse.X) + std::fabs(at.Y - pointer.mouse.Y) > 2;
            pointer.mouse = at;
            if (moved) menusHidden = false;
            if (message == WM_LBUTTONDOWN) {
                pointer.focus = -1;
                for (size_t i = 0; i < pointer.buttons.size(); ++i)
                    if (pointer.buttons[i].rect.Contains(at)) { activate(i); break; }
            } else {
                TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, h, 0};
                TrackMouseEvent(&t);   // asks for WM_MOUSELEAVE
            }
            redraw();
            return 0;
        }
        case WM_MOUSELEAVE: pointer.mouse = PointF(-1, -1); redraw(); return 0;

        case WM_SETFOCUS: windowActive = true; redraw(); return 0;
        case WM_KILLFOCUS: windowActive = false; redraw(); return 0;
        case WM_DESTROY:
            if (currentRound.started()) saveProfile();
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(h, message, wp, lp);
}

// Opens the window centred on the desktop, at a size that fits the screen.
bool createWindow(HINSTANCE instance, int show) {
    WNDCLASSW wc{};
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wc.lpszClassName = L"TypeTrainerWindow";
    RegisterClassW(&wc);

    HDC screenDc = GetDC(nullptr);
    const double dpiScale = GetDeviceCaps(screenDc, LOGPIXELSX) / 96.0;
    ReleaseDC(nullptr, screenDc);
    RECT work, r{0, 0, LONG(theme::width * dpiScale), LONG(theme::height * dpiScale)};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    const int w = std::min<int>(r.right - r.left, work.right - work.left);
    const int h = std::min<int>(r.bottom - r.top, work.bottom - work.top);
    window = CreateWindowW(wc.lpszClassName, L"Type Trainer", WS_OVERLAPPEDWINDOW,
                           work.left + (work.right - work.left - w) / 2, work.top + (work.bottom - work.top - h) / 2,
                           w, h, nullptr, nullptr, instance, nullptr);
    if (!window) return false;
    SetTimer(window, kClockTimer, 100, nullptr);
    ShowWindow(window, show);
    return true;
}

}  // namespace

// Program start.
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token;
    if (Gdiplus::GdiplusStartup(&token, &input, nullptr) != Gdiplus::Ok) return 1;

    loadProfile();
    startRound();
    if (!createWindow(instance, show)) return 1;

    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        TranslateMessage(&m);   // turns key presses into WM_CHAR
        DispatchMessageW(&m);
    }
    return 0;   // Windows frees GDI+ when the process ends
}
