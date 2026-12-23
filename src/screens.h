// screens.h - draws each page, using the variables in app.h.
//
// Order: small helpers, then shared parts (header, keyboard, charts), then one function per page:
//     drawTyping, drawResults, drawStats, drawLessons, drawSettings
//
// How to read the drawing code:
//   RectF(x, y, width, height)   a rectangle. x grows to the right, y grows DOWN.
//   L"text"                      text for Windows (the L means "wide characters")
//   [] { doSomething(); }        a small function without a name, run when a button is clicked
//   canvas.text(...)             all drawing goes through the canvas, see canvas.h
#pragma once
#include <cmath>
#include <cstring>
#include "app.h"

// ---------------------------------------------------------------- helpers

inline std::wstring wideText(const std::string& s) { return std::wstring(s.begin(), s.end()); }
inline std::wstring number(double v) { return std::to_wstring(std::lround(v)); }
inline std::wstring percent(double v) { return number(v * 100) + L"%"; }
inline std::wstring keyName(char k) { return std::wstring(1, wchar_t(std::toupper((unsigned char)k))); }

// ---------------------------------------------------------------- header, option bar, footer

inline void drawHeader(Canvas& canvas) {
    // Logo: a keyboard drawn at double size next to the name.
    const auto saved = canvas.g.Save();
    canvas.g.TranslateTransform(theme::margin + 22, 48);
    canvas.g.ScaleTransform(1.8f, 1.8f);
    canvas.icon(Icon::Keyboard, 0, 0, theme::text);
    canvas.g.Restore(saved);
    canvas.text(L"typetrainer", RectF(theme::margin + 54, 28, 200, 40), 28, theme::text);
    if (menusHidden) return;

    float x = 330;
    auto page = [&](Icon icon, ARGB color, const wchar_t* label, bool active, std::function<void()> open) {
        const float w = 40 + canvas.textWidth(label, theme::fontBody);
        const RectF r(x, 30, w + 8, theme::buttonHeight);
        const bool hot = canvas.hit(r, std::move(open));
        canvas.icon(icon, r.X + 18, r.Y + 19, color);
        canvas.text(label, RectF(r.X + 38, r.Y, w, r.Height), theme::fontBody, active || hot ? theme::text : theme::sub);
        if (active) canvas.line(r.X + 38, r.Y + 31, r.X + w - 2, r.Y + 31, theme::text, 2);
        x += r.Width + 14;
    };
    const bool typing = screen == Typing || screen == Results;
    page(Icon::Keyboard, theme::iconType, L"type", typing && mode != LessonMode, [] { setMode(mode == LessonMode ? Words : mode); });
    page(Icon::Book, theme::iconLessons, L"lessons", screen == Lessons || (typing && mode == LessonMode), [] { openScreen(Lessons); });
    page(Icon::Bars, theme::iconStats, L"stats", screen == Stats, [] { openScreen(Stats); });
    page(Icon::Gear, theme::iconSettings, L"settings", screen == Settings, [] { openScreen(Settings); });
}

// The option bar: groups of related options, sized to their labels and centred as a row.
inline void drawOptionBar(Canvas& canvas) {
    struct Item { std::wstring label; bool active; std::function<void()> action; };
    std::vector<std::vector<Item>> groups;
    if (mode == Words)   // these two only affect the words mode
        groups.push_back({{L"@ punctuation", profile.punctuation, [] { toggle(profile.punctuation); }},
                          {L"# numbers", profile.numbers, [] { toggle(profile.numbers); }}});
    if (mode == Words || mode == Weak)
        groups.push_back({{L"complex words", profile.complexWords, [] { toggle(profile.complexWords); }}});
    groups.push_back({{L"words", mode == Words, [] { setMode(Words); }},
                      {L"weak keys", mode == Weak, [] { setMode(Weak); }},
                      {L"key drill", mode == Drill, [] { setMode(Drill); }}});
    groups.emplace_back();
    for (int s : {15, 30, 60, 120})
        groups.back().push_back({number(s), profile.seconds == s, [s] { setRoundLength(s); }});

    constexpr float y = 98, padding = 12, itemPadding = 12, gap = 20;
    auto itemWidth = [&](const Item& i) { return canvas.textWidth(i.label, theme::fontBody) + 2 * itemPadding; };
    float total = gap * (groups.size() - 1);
    for (auto& g : groups) {
        total += 2 * padding;
        for (auto& i : g) total += itemWidth(i);
    }
    float x = (theme::width - total) / 2;
    for (auto& g : groups) {
        float w = 2 * padding;
        for (auto& i : g) w += itemWidth(i);
        canvas.box(RectF(x, y, w, theme::buttonHeight), theme::radius, theme::panel);
        x += padding;
        for (auto& i : g) {
            const float iw = itemWidth(i);
            canvas.option(RectF(x, y, iw, theme::buttonHeight), i.label, i.active, i.action);
            x += iw;
        }
        x += padding + gap;
    }
}

// Shortcut hints: a small key cap followed by what it does.
inline void drawFooter(Canvas& canvas, std::vector<std::pair<std::wstring, std::wstring>> hints) {
    constexpr float y = 716, size = theme::fontSmall;
    float total = 0;
    for (auto& h : hints) total += canvas.textWidth(h.first, size) + canvas.textWidth(h.second, size) + 52;
    float x = (theme::width - total + 30) / 2;
    for (auto& h : hints) {
        const float kw = canvas.textWidth(h.first, size) + 12;
        canvas.box(RectF(x, y, kw, 20), 4, theme::sub);
        canvas.text(h.first, RectF(x, y, kw, 20), size, theme::panel, Align::Center);
        x += kw + 10;
        canvas.text(h.second, RectF(x, y, 200, 20), size, theme::sub);
        x += canvas.textWidth(h.second, size) + 30;
    }
}

// ---------------------------------------------------------------- keyboard

struct KeyPosition { char key; RectF rect; };
constexpr float kKeyStep = 46, kKeySize = 41;   // distance between keys, and key size
constexpr float kKeyboardWidth = 14.5f * kKeyStep;

inline const std::vector<KeyPosition>& keyboardLayout() {
    static const std::vector<KeyPosition> layout = [] {
        std::vector<KeyPosition> v;
        const char* rows[] = {"`1234567890-=", "qwertyuiop[]\\", "asdfghjkl;'", "zxcvbnm,./"};
        const float indent[] = {0, 1.5f, 1.75f, 2.25f};   // in keys, as on a real keyboard
        for (int r = 0; r < 4; ++r)
            for (int i = 0; rows[r][i]; ++i)
                v.push_back({rows[r][i], RectF((indent[r] + i) * kKeyStep, r * kKeyStep, kKeySize, kKeySize)});
        return v;
    }();
    return layout;
}

inline const wchar_t* fingerFor(char key) {
    static const struct { const char* keys; const wchar_t* name; } fingers[] = {
        {"`1qaz", L"left little finger"}, {"2wsx", L"left ring finger"}, {"3edc", L"left middle finger"},
        {"45rtfgvb", L"left index finger"}, {"67yuhjnm", L"right index finger"}, {"8ik,", L"right middle finger"},
        {"9ol.", L"right ring finger"}, {"0-=p[]\\;'/", L"right little finger"}};
    for (auto& f : fingers) if (std::strchr(f.keys, key)) return f.name;
    return L"thumb";
}

// Color of a key by its position in the ranking (weakest first).
inline ARGB strengthColor(char key, const std::vector<char>& ranking) {
    const auto it = std::find(ranking.begin(), ranking.end(), key);
    if (it == ranking.end()) return theme::panel;   // not enough data
    const double t = ranking.size() < 2 ? 0.5 : double(it - ranking.begin()) / (ranking.size() - 1);
    return t < 0.5 ? mix(theme::weak, theme::typical, t * 2) : mix(theme::typical, theme::strong, t * 2 - 1);
}

// Typing page: highlights `next`, no strength colors, so the text stays the focus.
// Stats page (next = 0): shows strengths, and clicking a key drills it. Returns the hovered key, or 0.
inline char drawKeyboard(Canvas& canvas, float x, float y, char next) {
    const auto ranking = profile.keysFromWeakToStrong();
    char hovered = 0;
    for (auto& k : keyboardLayout()) {
        RectF r = k.rect;
        r.Offset(x, y);
        ARGB fill = theme::panel;
        if (next) {
            if (keyFor(next) == k.key) fill = theme::text;
        } else {
            fill = strengthColor(k.key, ranking);
            if (canvas.hit(r, [key = k.key] { drillKey(key); })) hovered = k.key;
        }
        canvas.box(r, 6, fill);
        if (hovered == k.key) canvas.border(r, 6, theme::text, 2);
        const ARGB ink = fill == theme::panel ? theme::sub : readableOn(fill);
        canvas.text(keyName(k.key), r, theme::fontBody, ink, Align::Center);
        if (k.key == 'f' || k.key == 'j') canvas.line(r.X + 14, r.Y + 34, r.X + 27, r.Y + 34, ink, 2);   // home bumps
    }
    canvas.box(RectF(x + 4 * kKeyStep, y + 4 * kKeyStep, 6 * kKeyStep - 5, 30), 6, next == ' ' ? theme::text : theme::panel);
    return hovered;
}

// ---------------------------------------------------------------- charts and lists

// Line chart with a value read-out under the mouse.
// describe(i) gives the text shown for point i. xStart and xEnd label the two ends.
inline void drawLineChart(Canvas& canvas, const RectF& area, const std::wstring& title, const std::vector<double>& values,
                          const std::wstring& xStart, const std::wstring& xEnd, const std::function<std::wstring(size_t)>& describe) {
    canvas.text(title, RectF(area.X, area.Y, 400, 22), theme::fontSmall, theme::sub);
    const size_t n = values.size();
    if (n < 2) {
        canvas.text(L"not enough data for a chart yet", area, theme::fontSmall, theme::sub, Align::Center);
        return;
    }
    const double top = std::ceil(std::max(20.0, *std::max_element(values.begin(), values.end())) / 20) * 20;
    const RectF p(area.X + 40, area.Y + 36, area.Width - 48, area.Height - 62);   // plot without the labels
    for (double v : {0.0, top / 2, top}) {
        const float y = p.GetBottom() - float(v / top) * p.Height;
        canvas.line(p.X, y, p.GetRight(), y, theme::raised);
        canvas.text(number(v), RectF(area.X, y - 10, 30, 20), theme::fontSmall, theme::sub, Align::Right);
    }
    std::vector<PointF> points;
    for (size_t i = 0; i < n; ++i)
        points.push_back(PointF(p.X + p.Width * i / (n - 1), p.GetBottom() - float(values[i] / top) * p.Height));
    Gdiplus::Pen pen(Gdiplus::Color(theme::text), 2);
    pen.SetLineJoin(Gdiplus::LineJoinRound);
    canvas.g.DrawLines(&pen, points.data(), int(n));
    canvas.text(xStart, RectF(p.X, p.GetBottom() + 6, 200, 20), theme::fontSmall, theme::sub);
    canvas.text(xEnd, RectF(p.GetRight() - 200, p.GetBottom() + 6, 200, 20), theme::fontSmall, theme::sub, Align::Right);

    // Mark the point nearest to the mouse, or the latest one.
    const bool hover = area.Contains(canvas.pointer.mouse);
    const float at = hover ? std::clamp((canvas.pointer.mouse.X - p.X) / p.Width, 0.f, 1.f) : 1.f;
    const size_t i = size_t(at * (n - 1) + 0.5f);
    if (hover) canvas.line(points[i].X, p.Y, points[i].X, p.GetBottom(), theme::sub);
    canvas.dot(points[i].X, points[i].Y, 6, theme::bg);
    canvas.dot(points[i].X, points[i].Y, 4, theme::text);
    canvas.text(describe(i), RectF(area.GetRight() - 508, area.Y, 500, 22), theme::fontSmall, theme::text, Align::Right);
}

// Table of keys with their speed and accuracy.
inline void drawKeyList(Canvas& canvas, float x, float y, float w, const wchar_t* title, const std::vector<char>& keys, ARGB color) {
    canvas.text(title, RectF(x, y, w, 24), theme::fontBody, theme::text);
    canvas.text(L"wpm", RectF(x + w - 140, y, 60, 24), theme::fontSmall, theme::sub, Align::Right);
    canvas.text(L"acc", RectF(x + w - 60, y, 60, 24), theme::fontSmall, theme::sub, Align::Right);
    if (keys.empty()) canvas.text(L"type a few rounds first", RectF(x, y + 30, w, 28), theme::fontSmall, theme::sub);
    for (size_t i = 0; i < keys.size(); ++i) {
        const auto& s = profile.keys.at(keys[i]);
        const float row = y + 30 + i * 34;
        canvas.box(RectF(x, row, 28, 28), 5, color);
        canvas.text(keyName(keys[i]), RectF(x, row, 28, 28), theme::fontBody, readableOn(color), Align::Center);
        canvas.text(number(s.wpm()), RectF(x + w - 140, row, 60, 28), theme::fontBody, theme::text, Align::Right);
        canvas.text(percent(s.accuracy), RectF(x + w - 60, row, 60, 28), theme::fontBody, theme::text, Align::Right);
    }
}

// ---------------------------------------------------------------- typing page

// One line above the text saying what is being practised.
inline std::wstring describeMode() {
    std::wstring keys;
    for (char k : trainedKeys) keys += L" " + keyName(k);
    switch (mode) {
        case Weak:       return trainedKeys.empty() ? L"finding your weak keys - type a few rounds" : L"your weakest keys:" + keys;
        case Drill:      return trainedKeys.empty() ? L"no weak keys known yet - type a few rounds first" : L"drilling:" + keys;
        case LessonMode: return L"lesson " + number(currentLesson + 1) + L" of " + number(lessonCount) + L" - " + wideText(lessons[currentLesson].name);
        default:         return profile.complexWords ? L"complex words" : L"common words";
    }
}

inline float caretX = 0, caretY = 0;   // where the caret is drawn; it glides towards its target

// Three lines of text with the current line in the middle. Returns true while the caret is still moving.
inline bool drawPracticeText(Canvas& canvas, float top) {
    constexpr float cell = 16, lineHeight = 46;
    constexpr size_t columns = size_t(theme::content / cell);
    const auto& text = currentRound.text;

    // Break into lines at spaces. starts[i] is the index of the first character of line i.
    std::vector<size_t> starts{0};
    size_t wordStart = 0;
    for (size_t i = 0; i < text.size(); ++i) {
        if (i - starts.back() >= columns && wordStart > starts.back()) starts.push_back(wordStart);
        if (text[i] == ' ') wordStart = i + 1;
    }
    starts.push_back(text.size());
    size_t current = 0;
    while (current + 2 < starts.size() && starts[current + 1] <= currentRound.position) ++current;
    const size_t first = current ? current - 1 : 0;

    for (size_t l = first; l < first + 3 && l + 1 < starts.size(); ++l) {
        if (!windowActive && l == first + 1) continue;   // leave room for the focus message
        for (size_t i = starts[l]; i < starts[l + 1]; ++i) {
            if (text[i] == ' ' && currentRound.states[i] != CharState::Wrong) continue;
            const float x = theme::margin + (i - starts[l]) * cell, y = top + (l - first) * lineHeight;
            ARGB color = theme::sub;
            if (currentRound.states[i] == CharState::Correct || currentRound.states[i] == CharState::Corrected) color = theme::text;
            if (currentRound.states[i] == CharState::Wrong) color = theme::error;
            if (!windowActive) color = mix(theme::bg, color, 0.25);
            // The underline marks mistakes without relying on color.
            if (currentRound.states[i] == CharState::Wrong || currentRound.states[i] == CharState::Corrected)
                canvas.line(x + 1, y + 39, x + cell - 1, y + 39, windowActive ? theme::error : color, 2);
            canvas.text(std::wstring(1, wchar_t(text[i])), RectF(x - 10, y, cell + 20, lineHeight), theme::fontTyping, color, Align::Center);
        }
    }

    if (!windowActive) {
        canvas.text(L"click here or press any key to focus", RectF(0, top + lineHeight, theme::width, lineHeight), theme::fontTitle, theme::text, Align::Center);
        return false;
    }

    // Move the caret 40% closer on each frame; jump when it changes line.
    const float targetX = theme::margin + (currentRound.position - starts[current]) * cell - 1;
    const float targetY = top + (current - first) * lineHeight + 7;
    if (caretY != targetY || targetX < caretX - 8 * cell) caretX = targetX;
    caretY = targetY;
    caretX += (targetX - caretX) * 0.4f;
    const bool moving = std::fabs(targetX - caretX) > 0.5f;
    if (!moving) caretX = targetX;
    canvas.box(RectF(caretX - 1.5f, caretY, 3, 32), 1.4f, theme::text);
    return moving;
}

inline bool drawTyping(Canvas& canvas) {
    if (!menusHidden && mode != LessonMode) drawOptionBar(canvas);
    const float top = profile.showKeyboard ? 204.f : 290.f;   // first line of text

    // Before the round: what it is. During the round: time left (or progress) and live WPM.
    if (currentRound.started()) {
        const double left = std::ceil(std::max(0.0, profile.seconds - currentRound.secondsSoFar(currentTime())));
        const std::wstring counter = hasTimeLimit() ? number(left) : percent(double(currentRound.position) / currentRound.text.size());
        canvas.text(counter, RectF(theme::margin, top - 44, 100, 40), 28, theme::text);
        canvas.text(number(currentRound.wpm(currentTime())) + L" wpm", RectF(theme::margin + 100, top - 42, 200, 40), theme::fontTitle, theme::sub);
    } else {
        canvas.text(describeMode(), RectF(0, top - 40, theme::width, 30), theme::fontBody, theme::sub, Align::Center);
    }
    const bool moving = drawPracticeText(canvas, top);

    if (!menusHidden) {
        const RectF r(theme::width / 2 - 20, top + 146, 40, theme::buttonHeight);
        const bool hot = canvas.hit(r, startRound);
        canvas.icon(Icon::Restart, r.X + 20, r.Y + 19, hot ? theme::text : theme::sub);
    }
    if (profile.showKeyboard) {
        const char next = currentRound.finished() ? ' ' : currentRound.text[currentRound.position], key = keyFor(next);
        drawKeyboard(canvas, (theme::width - kKeyboardWidth) / 2, 408, next);
        const std::wstring hint = !key ? L"space - thumb" : keyName(key) + L" - " + fingerFor(key) + (key != next ? L" + shift" : L"");
        canvas.text(hint, RectF(0, 634, theme::width, 24), theme::fontBody, theme::text, Align::Center);
    }
    if (!menusHidden) drawFooter(canvas, {{L"tab", L"restart"}, {L"arrows", L"choose an option"}, {L"enter", L"select"}});
    return moving;
}

// ---------------------------------------------------------------- results page

inline void drawResults(Canvas& canvas) {
    // The two numbers that matter most, large, on the left.
    canvas.text(L"wpm", RectF(theme::margin, 112, 200, 28), theme::fontTitle, theme::sub);
    canvas.text(number(result.wpm), RectF(theme::margin, 140, 200, 70), theme::fontHero, theme::text);
    canvas.text(L"acc", RectF(theme::margin, 222, 200, 28), theme::fontTitle, theme::sub);
    canvas.text(percent(result.accuracy), RectF(theme::margin, 250, 200, 70), theme::fontHero, theme::text);

    drawLineChart(canvas, RectF(theme::margin + 220, 112, theme::content - 220, 214), L"wpm during this round", wpmEachSecond,
                  L"1s", number(double(wpmEachSecond.size())) + L"s", [](size_t i) { return number(double(i + 1)) + L"s  " + number(wpmEachSecond[i]) + L" wpm"; });

    // Secondary facts in one row of four columns.
    double best = 0;
    for (auto& h : profile.history) if (h.mode == result.mode) best = std::max(best, h.wpm);
    std::wstring missed;
    std::vector<std::pair<int, char>> sorted;
    for (auto& m : currentRound.mistakes) sorted.push_back({-m.second, m.first});
    std::sort(sorted.begin(), sorted.end());
    for (size_t i = 0; i < std::min<size_t>(sorted.size(), 5); ++i) missed += keyName(sorted[i].second) + L" ";
    auto fact = [&](int column, const wchar_t* label, const std::wstring& value) {
        const float x = theme::margin + column * theme::content / 4;
        canvas.text(label, RectF(x, 348, 250, 20), theme::fontSmall, theme::sub);
        canvas.text(value, RectF(x, 370, 250, 30), theme::fontTitle, theme::text);
    };
    fact(0, L"time", number(result.seconds) + L"s");
    fact(1, L"best in this mode", number(best) + L" wpm");
    fact(2, L"missed most", missed.empty() ? L"none" : missed);
    if (mode == LessonMode) fact(3, L"stars", number(starsEarned) + L" of 3");
    else fact(3, L"mode", mode == Words ? L"words" : mode == Weak ? L"weak keys" : L"key drill");

    drawKeyList(canvas, theme::margin, 424, 500, L"weakest keys", profile.weakestKeys(5), theme::weak);
    drawKeyList(canvas, theme::margin + 580, 424, 500, L"strongest keys", profile.strongestKeys(5), theme::strong);

    const RectF left(theme::width / 2 - 210, 654, 200, 44), right(theme::width / 2 + 10, 654, 200, 44);
    canvas.button(left, nextLessonReady() ? L"next lesson" : L"go again", true, continueAfterResults);
    if (nextLessonReady()) canvas.button(right, L"repeat", false, startRound);
    else canvas.button(right, L"train weak keys", false, [] { setMode(Weak); });
    drawFooter(canvas, {{L"enter", nextLessonReady() ? L"next lesson" : L"go again"}, {L"tab", L"repeat"}});
}

// ---------------------------------------------------------------- stats page

inline void drawStats(Canvas& canvas) {
    const char hovered = drawKeyboard(canvas, theme::margin, 112, 0);
    std::wstring info = L"select a key to drill it";
    if (hovered) {
        const auto it = profile.keys.find(hovered);
        info = keyName(hovered) + L" - ";
        if (it == profile.keys.end()) info += L"no data yet";
        else info += number(it->second.wpm()) + L" wpm, " + percent(it->second.accuracy) + L" accurate, " +
                     number(it->second.hits) + L" hits, " + number(it->second.misses) + L" misses";
    }
    canvas.text(info, RectF(theme::margin, 334, 660, 24), theme::fontBody, hovered ? theme::text : theme::sub);

    const struct { ARGB color; const wchar_t* label; } legend[] = {
        {theme::weak, L"weak"}, {theme::typical, L"typical"}, {theme::strong, L"strong"}, {theme::panel, L"not enough data"}};
    float x = theme::margin;
    for (auto& l : legend) {
        canvas.box(RectF(x, 370, 12, 12), 3, l.color);
        canvas.text(l.label, RectF(x + 18, 366, 200, 20), theme::fontSmall, theme::sub);
        x += canvas.textWidth(l.label, theme::fontSmall) + 42;
    }
    canvas.button(RectF(theme::margin, 408, 220, 44), L"drill weakest keys", true, [] { setMode(Drill); });
    canvas.button(RectF(theme::margin + 236, 408, 220, 44), L"train with words", false, [] { setMode(Weak); });

    drawKeyList(canvas, 800, 104, 340, L"weakest keys", profile.weakestKeys(5), theme::weak);
    drawKeyList(canvas, 800, 320, 340, L"strongest keys", profile.strongestKeys(5), theme::strong);

    // History of the last 50 rounds.
    const auto& all = profile.history;
    const size_t n = std::min<size_t>(all.size(), 50), from = all.size() - n;
    std::vector<double> speeds;
    for (size_t i = from; i < all.size(); ++i) speeds.push_back(all[i].wpm);
    drawLineChart(canvas, RectF(theme::margin, 536, theme::content, 170), L"wpm over your last " + number(double(n)) + L" rounds", speeds,
                  L"oldest", L"latest", [&all, from](size_t i) {
        static const wchar_t* names[] = {L"words", L"weak keys", L"key drill", L"lesson"};
        const auto& h = all[from + i];
        const time_t t = time_t(h.when);
        wchar_t date[32] = L"";
        if (const tm* local = std::localtime(&t)) wcsftime(date, 32, L"%d %b %H:%M", local);
        return std::wstring(date) + L"  " + names[std::clamp(h.mode, 0, 3)] + L"  " + number(h.wpm) + L" wpm  " + percent(h.accuracy);
    });
    drawFooter(canvas, {{L"tab", L"back to typing"}, {L"arrows", L"move"}, {L"enter", L"select"}});
}

// ---------------------------------------------------------------- lessons page

inline void drawLessons(Canvas& canvas) {
    int done = 0;
    for (int s : profile.stars) done += s > 0;
    canvas.text(L"lessons", RectF(theme::margin, 104, 300, 32), theme::fontTitle, theme::text);
    canvas.text(number(done) + L" of " + number(lessonCount) + L" passed", RectF(theme::margin, 104, theme::content, 32), theme::fontBody, theme::sub, Align::Right);

    // A grid of 3 columns. The first lesson not passed yet is marked "next".
    constexpr float gap = 18, w = (theme::content - 2 * gap) / 3, h = 110;
    bool nextFound = false;
    for (int i = 0; i < lessonCount; ++i) {
        const RectF r(theme::margin + (i % 3) * (w + gap), 152 + (i / 3) * (h + gap), w, h);
        const bool hot = canvas.hit(r, [i] { startLesson(i); });
        canvas.box(r, theme::radius, hot ? theme::raised : theme::panel);
        const int stars = profile.stars[i];
        const bool next = !stars && !nextFound;
        nextFound |= next;
        canvas.text(number(i + 1) + L". " + wideText(lessons[i].name), RectF(r.X + 20, r.Y + 20, w - 40, 28), theme::fontBody, theme::text);
        canvas.text(stars ? number(stars) + L" of 3 stars" : next ? L"next" : L"not passed yet", RectF(r.X + 20, r.Y + 62, w - 40, 24),
               theme::fontSmall, stars || next ? theme::text : theme::sub);
    }
    canvas.text(L"1 star: 85% acc    2 stars: 93% acc, 18 wpm    3 stars: 97% acc, 30 wpm",
           RectF(0, 668, theme::width, 24), theme::fontSmall, theme::sub, Align::Center);
    drawFooter(canvas, {{L"arrows", L"move"}, {L"enter", L"start"}, {L"tab", L"back to typing"}});
}

// ---------------------------------------------------------------- settings page

inline void drawSettings(Canvas& canvas) {
    canvas.text(L"settings", RectF(theme::margin, 104, 300, 32), theme::fontTitle, theme::text);
    float y = 160;
    auto row = [&](const wchar_t* name, const wchar_t* help, bool& setting) {
        canvas.text(name, RectF(theme::margin, y, 700, 26), theme::fontBody, theme::text);
        canvas.text(help, RectF(theme::margin, y + 26, 800, 24), theme::fontSmall, theme::sub);
        const bool on = setting;
        bool* target = &setting;   // a pointer: remembers which setting to change when clicked
        const float x = theme::width - theme::margin - 180;
        canvas.box(RectF(x, y + 6, 180, theme::buttonHeight), theme::radius, theme::panel);
        canvas.option(RectF(x, y + 6, 90, theme::buttonHeight), L"off", !on, [on, target] { if (on) toggle(*target); });
        canvas.option(RectF(x + 90, y + 6, 90, theme::buttonHeight), L"on", on, [on, target] { if (!on) toggle(*target); });
        y += 84;
    };
    row(L"stop on mistake", L"wait for the correct key; turn off to keep going and fix mistakes with backspace", profile.stopOnMistake);
    row(L"show keyboard", L"show the next key and which finger to use below the text", profile.showKeyboard);

    // Kept apart from the everyday settings so it is not hit by accident.
    canvas.line(theme::margin, 560, theme::width - theme::margin, 560, theme::raised);
    canvas.text(L"reset stats", RectF(theme::margin, 580, 700, 26), theme::fontBody, theme::text);
    canvas.text(L"delete all key stats, history and lesson stars; this cannot be undone", RectF(theme::margin, 606, 800, 24), theme::fontSmall, theme::sub);
    canvas.button(RectF(theme::width - theme::margin - 180, 582, 180, 44), L"reset stats", false, askToResetStats, theme::error);
    drawFooter(canvas, {{L"tab", L"back to typing"}, {L"arrows", L"move"}, {L"enter", L"select"}});
}

// Draws the current page. Returns true if another frame is needed for the caret animation.
inline bool drawApp(Canvas& canvas) {
    drawHeader(canvas);
    switch (screen) {
        case Typing:   return drawTyping(canvas);
        case Results:  drawResults(canvas); break;
        case Stats:    drawStats(canvas); break;
        case Lessons:  drawLessons(canvas); break;
        case Settings: drawSettings(canvas); break;
    }
    return false;
}
