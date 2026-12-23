// canvas.h - drawing helpers: text, shapes, icons and buttons.
// GDI+ is the drawing library that comes with Windows. The pages in screens.h use the simpler
// functions below instead of GDI+ itself, so every button and text looks the same.
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "theme.h"

using Gdiplus::ARGB;
using Gdiplus::PointF;
using Gdiplus::RectF;

enum class Align { Left, Center, Right };
enum class Icon { None, Keyboard, Book, Bars, Gear, Restart };

// A clickable area. The list is rebuilt on every repaint.
struct Button {
    RectF rect;
    std::function<void()> action;
};

// Mouse and keyboard-focus state shared by all buttons.
struct Pointer {
    std::vector<Button> buttons;
    PointF mouse{-1, -1};
    int focus = -1;   // index into `buttons` chosen with the arrow keys, -1 for none
};

// Blends two colors; t = 0 gives a, t = 1 gives b.
inline ARGB mix(ARGB a, ARGB b, double t) {
    ARGB out = 0xFF000000u;
    for (int shift = 0; shift <= 16; shift += 8) {
        const double x = (a >> shift) & 255, y = (b >> shift) & 255;
        out |= ARGB(x + (y - x) * t) << shift;
    }
    return out;
}

// Dark or light text, whichever is easier to read on the given fill.
inline ARGB readableOn(ARGB fill) {
    const double light = 0.299 * ((fill >> 16) & 255) + 0.587 * ((fill >> 8) & 255) + 0.114 * (fill & 255);
    return light > 130 ? theme::panel : theme::text;
}

class Canvas {
public:
    Gdiplus::Graphics& g;
    Pointer& pointer;

    Canvas(Gdiplus::Graphics& graphics, Pointer& p) : g(graphics), pointer(p) {}

    // ---- text ----

    // Draws one line of text, vertically centred in r.
    void text(const std::wstring& s, const RectF& r, float size, ARGB color, Align align = Align::Left) {
        Gdiplus::Font font(&family(), size, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        Gdiplus::StringFormat f(Gdiplus::StringFormat::GenericTypographic());
        f.SetFormatFlags(f.GetFormatFlags() | Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
        f.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        f.SetAlignment(align == Align::Left ? Gdiplus::StringAlignmentNear
                       : align == Align::Center ? Gdiplus::StringAlignmentCenter : Gdiplus::StringAlignmentFar);
        Gdiplus::SolidBrush brush{Gdiplus::Color(color)};
        g.DrawString(s.c_str(), int(s.size()), &font, r, &f, &brush);
    }

    float textWidth(const std::wstring& s, float size) {
        Gdiplus::Font font(&family(), size, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        RectF box;
        g.MeasureString(s.c_str(), int(s.size()), &font, PointF(0, 0), Gdiplus::StringFormat::GenericTypographic(), &box);
        return box.Width;
    }

    // ---- shapes ----

    // A filled rectangle with rounded corners.
    void box(const RectF& r, float rad, ARGB fill) {
        Gdiplus::GraphicsPath p;
        outline(p, r, rad);
        Gdiplus::SolidBrush b{Gdiplus::Color(fill)};
        g.FillPath(&b, &p);
    }
    // Only the outline of a rounded rectangle.
    void border(const RectF& r, float rad, ARGB color, float w = 1.5f) {
        Gdiplus::GraphicsPath p;
        outline(p, r, rad);
        Gdiplus::Pen pen(Gdiplus::Color(color), w);
        g.DrawPath(&pen, &p);
    }
    void line(float x1, float y1, float x2, float y2, ARGB color, float w = 1) {
        Gdiplus::Pen pen(Gdiplus::Color(color), w);
        g.DrawLine(&pen, x1, y1, x2, y2);
    }
    void dot(float x, float y, float r, ARGB color) {
        Gdiplus::SolidBrush b{Gdiplus::Color(color)};
        g.FillEllipse(&b, x - r, y - r, 2 * r, 2 * r);
    }

    // ---- icons, drawn from lines so no icon font or image is needed ----

    // Draws an icon about 20 units wide, centred on (x, y).
    void icon(Icon which, float x, float y, ARGB color) {
        switch (which) {
            case Icon::Keyboard:
                border(RectF(x - 11, y - 7, 22, 14), 3, color, 2);
                for (float dx : {-6.f, -2.f, 2.f, 6.f}) dot(x + dx, y - 2.5f, 1.2f, color);
                line(x - 5, y + 3, x + 5, y + 3, color, 2);
                break;
            case Icon::Book:
                border(RectF(x - 10, y - 8, 10, 15), 2, color, 2);
                border(RectF(x, y - 8, 10, 15), 2, color, 2);
                break;
            case Icon::Bars:
                line(x - 7, y + 8, x - 7, y, color, 4);
                line(x, y + 8, x, y - 8, color, 4);
                line(x + 7, y + 8, x + 7, y - 4, color, 4);
                break;
            case Icon::Gear: {
                const float d = 0.7071f;
                for (auto t : {PointF(1, 0), PointF(d, d), PointF(0, 1), PointF(-d, d)})
                    line(x - t.X * 9.5f, y - t.Y * 9.5f, x + t.X * 9.5f, y + t.Y * 9.5f, color, 4);
                dot(x, y, 6.5f, color);
                dot(x, y, 2.8f, theme::bg);
                break;
            }
            case Icon::Restart: {
                Gdiplus::Pen pen(Gdiplus::Color(color), 2.5f);
                g.DrawArc(&pen, x - 7, y - 7, 14.f, 14.f, 0.f, 290.f);
                const PointF head[] = {{x + 8, y - 9}, {x + 8, y - 1}, {x, y - 3}};
                Gdiplus::SolidBrush b{Gdiplus::Color(color)};
                g.FillPolygon(&b, head, 3);
                break;
            }
            case Icon::None: break;
        }
    }

    // ---- buttons ----

    // Registers a clickable area and returns true if it is hovered or focused.
    // Every button goes through here, so all of them work with the keyboard too.
    bool hit(const RectF& r, std::function<void()> action) {
        const bool focused = pointer.focus == int(pointer.buttons.size());
        pointer.buttons.push_back({r, std::move(action)});
        if (focused) border(RectF(r.X - 3, r.Y - 3, r.Width + 6, r.Height + 6), theme::radius + 2, theme::text, 2);
        return focused || r.Contains(pointer.mouse);
    }

    // Text-only option, as in the option bar. The active one is bright and underlined.
    void option(const RectF& r, const std::wstring& label, bool active, std::function<void()> action) {
        const bool hot = hit(r, std::move(action));
        text(label, r, theme::fontBody, active || hot ? theme::text : theme::sub, Align::Center);
        if (active) {
            const float w = textWidth(label, theme::fontBody), x = r.X + (r.Width - w) / 2;
            line(x, r.Y + 29, x + w, r.Y + 29, theme::text, 2);
        }
    }

    // Filled button. Use at most one primary button per screen.
    void button(const RectF& r, const std::wstring& label, bool primary, std::function<void()> action, ARGB ink = theme::sub) {
        const bool hot = hit(r, std::move(action));
        box(r, theme::radius, primary ? (hot ? theme::text : theme::sub) : hot ? theme::raised : theme::panel);
        text(label, r, theme::fontBody, primary ? theme::panel : hot ? theme::text : ink, Align::Center);
    }

private:
    // First installed font wins.
    static const Gdiplus::FontFamily& family() {
        static const std::unique_ptr<Gdiplus::FontFamily> f = [] {
            for (auto name : {L"Roboto Mono", L"Consolas", L"Courier New", L"DejaVu Sans Mono"}) {
                auto candidate = std::make_unique<Gdiplus::FontFamily>(name);
                if (candidate->IsAvailable()) return candidate;
            }
            return std::unique_ptr<Gdiplus::FontFamily>(Gdiplus::FontFamily::GenericMonospace()->Clone());
        }();
        return *f;
    }

    static void outline(Gdiplus::GraphicsPath& p, const RectF& r, float rad) {
        const float d = rad * 2;
        p.AddArc(r.X, r.Y, d, d, 180, 90);
        p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
        p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
        p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
        p.CloseFigure();
    }
};
