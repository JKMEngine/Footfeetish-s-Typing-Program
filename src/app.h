// app.h - application state and what happens when the user acts.
// Nothing here draws. Functions change the state, then call redraw().
#pragma once
#include "canvas.h"
#include "core.h"
#include <shlobj.h>
#include <ctime>

// Saved as numbers in the history, so add new modes at the end.
enum Mode { Words, Weak, Drill, LessonMode };
enum Screen { Typing, Results, Stats, Lessons, Settings };

// ---------------------------------------------------------------- state

inline HWND window;
inline core::Profile profile;      // saved data and settings
inline core::Generator gen;
inline core::Run run;              // the current round
inline core::SessionResult result; // the last finished round
inline std::vector<double> samples;// WPM at each second of the round, for the result chart
inline Mode mode = Words;
inline Screen screen = Typing;
inline int lesson = 0;
inline int resultStars = 0;
inline std::vector<char> focusKeys;  // keys being trained, weakest first
inline std::vector<char> chosenKeys; // set when the user picks a key to drill in Stats
inline Pointer pointer;
inline bool windowActive = true;
inline bool distractionFree = false; // hides menus while typing; moving the mouse brings them back

inline void redraw() { InvalidateRect(window, nullptr, FALSE); }

// High-resolution clock in milliseconds.
inline double nowMs() {
    static const double perMs = [] { LARGE_INTEGER f; QueryPerformanceFrequency(&f); return f.QuadPart / 1000.0; }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart / perMs;
}

// ---------------------------------------------------------------- saving

// %APPDATA%\TypeTrainer\profile.txt
inline std::wstring dataFile() {
    wchar_t dir[MAX_PATH];
    if (FAILED(SHGetFolderPathW(nullptr, CSIDL_APPDATA | CSIDL_FLAG_CREATE, nullptr, 0, dir))) return L"typetrainer.txt";
    const std::wstring folder = std::wstring(dir) + L"\\TypeTrainer";
    CreateDirectoryW(folder.c_str(), nullptr);
    return folder + L"\\profile.txt";
}

// Writes a temporary file, then swaps it in, so a crash cannot leave a half-written profile.
inline void saveProfile() {
    static bool warned = false;
    const std::wstring path = dataFile(), temp = path + L".tmp";
    std::ofstream f(temp.c_str());
    profile.save(f);
    f.close();
    const bool ok = !f.fail() && MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING);
    if (!ok && !warned) {
        warned = true;
        MessageBoxW(window, (L"Could not save your progress to\n" + path).c_str(), L"Type Trainer", MB_ICONWARNING);
    }
}

inline void loadProfile() {
    const std::wstring path = dataFile();
    std::ifstream f(path.c_str());
    if (!f) return;   // first start
    const bool ok = profile.load(f);
    f.close();
    // Keep a damaged file as .bad instead of overwriting it.
    if (!ok) MoveFileExW(path.c_str(), (path + L".bad").c_str(), MOVEFILE_REPLACE_EXISTING);
}

// ---------------------------------------------------------------- rounds

inline bool timed() { return mode != LessonMode; }   // lessons end with the text, not the clock

inline std::string moreText(int words) {
    switch (mode) {
        case Weak:       return gen.weakWords(focusKeys, words);
        case Drill:      return gen.drill(focusKeys, words);
        case LessonMode: return gen.lesson(lesson, words);
        default:         return gen.words(words, profile.punctuation, profile.numbers);
    }
}

// Starts a fresh round in the current mode. Also used by Tab to restart.
inline void newRun() {
    if (run.started() && screen == Typing) saveProfile();   // keep key stats of an unfinished round
    focusKeys.clear();
    if (mode == Weak) focusKeys = profile.worst(6);
    if (mode == Drill) focusKeys = chosenKeys.empty() ? profile.worst(3) : chosenKeys;
    run = core::Run();
    run.stopOnError = profile.stopOnError;
    run.append(moreText(mode == LessonMode ? 30 : 80));
    samples.clear();
    screen = Typing;
    distractionFree = false;
    redraw();
}

inline void setMode(Mode m) {
    mode = m;
    chosenKeys.clear();
    newRun();
}
inline void startLesson(int index) {
    lesson = index;
    setMode(LessonMode);
}
inline void drillKey(char key) {
    mode = Drill;
    chosenKeys = {key};
    newRun();
}
inline void openScreen(Screen s) {
    newRun();
    screen = s;
    pointer.focus = -1;
}

inline void finishRun(double now) {
    result = {};
    result.when = std::time(nullptr);
    result.mode = mode;
    result.wpm = run.wpm(now);
    result.acc = run.accuracy();
    result.seconds = run.seconds(now);
    profile.addSession(result);
    if (mode == LessonMode) {
        resultStars = core::lessonStars(result.wpm, result.acc);
        profile.stars[lesson] = std::max(profile.stars[lesson], resultStars);
    }
    screen = Results;
    distractionFree = false;
    pointer.focus = -1;
    saveProfile();
    redraw();
}

inline bool nextLessonReady() { return mode == LessonMode && resultStars > 0 && lesson + 1 < core::kLessonCount; }

// Enter on the results screen: the next lesson if this one was passed, otherwise another round.
inline void advance() {
    if (nextLessonReady()) ++lesson;
    newRun();
}

inline bool timeUp(double now) { return timed() && run.started() && run.seconds(now) >= profile.seconds; }
inline double endTime() { return run.startMs + profile.seconds * 1000.0; }

inline void typeChar(char c) {
    const double now = nowMs();
    if (timeUp(now)) return finishRun(endTime());
    pointer.focus = -1;
    distractionFree = true;
    run.type(c, now, profile);
    if (timed() && run.text.size() - run.pos < 300) run.append(moreText(50));   // never run out of text
    if (run.finished()) finishRun(now);
    redraw();
}

// Called about 10 times a second by the window timer.
inline void tick() {
    if (screen != Typing || !run.started()) return;
    const double now = nowMs();
    while (samples.size() + 1 <= size_t(std::min(run.seconds(now), timed() ? double(profile.seconds) : 1e9)))
        samples.push_back(run.wpm(now));
    if (timeUp(now)) finishRun(endTime());
    redraw();
}

// Flips a yes/no setting, for example: toggle(&core::Profile::numbers).
inline void toggle(bool core::Profile::*setting) {
    profile.*setting = !(profile.*setting);
    saveProfile();
    const Screen stay = screen;
    newRun();
    screen = stay;
}

inline void confirmReset() {
    if (MessageBoxW(window, L"Delete all key stats, history and lesson stars?\nThis cannot be undone.", L"Reset stats",
                    MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
    profile.resetStats();
    saveProfile();
    redraw();
}
