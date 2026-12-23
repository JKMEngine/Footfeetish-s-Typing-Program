// theme.h - every color and size used by the interface.
// Change values here to restyle the whole app. Colors are 0xRRGGBB.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objidl.h>
#include <algorithm>
// GDI+ headers expect global min/max, which NOMINMAX removes.
namespace Gdiplus { using std::max; using std::min; }
#include <gdiplus.h>

namespace theme {

using Gdiplus::ARGB;
constexpr ARGB rgb(unsigned hex) { return 0xFF000000u | hex; }

// Base colors. Text colors all have at least 4.5:1 contrast on `bg` and `panel` (WCAG AA).
constexpr ARGB bg     = rgb(0x2E1A47);   // window background
constexpr ARGB panel  = rgb(0x261539);   // option bar, cards, keys without data
constexpr ARGB raised = rgb(0x46305F);   // hovered card, chart grid lines
constexpr ARGB text   = rgb(0xF7F2EA);   // important: typed text, active option, numbers
constexpr ARGB sub    = rgb(0xC18FFF);   // secondary: untyped text, inactive option, labels
constexpr ARGB error  = rgb(0xFF7A90);   // mistakes and destructive actions

// One fixed color per page icon in the header.
constexpr ARGB iconType     = rgb(0xFF5CA8);
constexpr ARGB iconLessons  = rgb(0xFFC2A8);
constexpr ARGB iconStats    = rgb(0xF9E94E);
constexpr ARGB iconSettings = rgb(0x94DDEB);

// Key strength scale: weak -> typical -> strong.
constexpr ARGB weak    = rgb(0xFF7A90);
constexpr ARGB typical = rgb(0x6B5A80);
constexpr ARGB strong  = rgb(0x6FD3E3);

// The interface is laid out on this fixed canvas, then scaled to fit the window.
constexpr float width  = 1200;
constexpr float height = 760;
constexpr float margin = 60;                      // left and right page edge
constexpr float content = width - 2 * margin;     // usable width between the edges

// Font sizes: one scale, used everywhere.
constexpr float fontSmall = 13, fontBody = 15, fontTitle = 20, fontTyping = 28, fontHero = 60;

constexpr float radius = 8;          // rounded corners
constexpr float buttonHeight = 38;   // also the option bar; well above the 24 px minimum target

}  // namespace theme
