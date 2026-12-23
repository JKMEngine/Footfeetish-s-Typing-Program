// app.h - what the program is doing right now, and what happens when you press or click something.
// Nothing here draws. Functions change the variables below, then call redraw() to update the screen.
#pragma once
#include <ctime>
#include <fstream>
#include "canvas.h"
#include "profile.h"
#include "text_generator.h"
#include "typing_round.h"
#include <shlobj.h>   // finds the AppData folder

// An enum is a list of named choices.
// The save file stores the mode as a number (Words = 0, Weak = 1, ...), so add new modes at the end.
enum Mode { Words, Weak, Drill, LessonMode };
enum Screen { Typing, Results, Stats, Lessons, Settings };

// ---------------------------------------------------------------- variables
// "inline" lets every file that includes this one share the same variable.

inline HWND window;                         // the program's window (HWND is Windows' name for one)
inline Profile profile;                     // your statistics and settings
inline TextGenerator textGenerator;
inline Mode mode = Words;
inline Screen screen = Typing;

inline TypingRound currentRound;
inline std::vector<double> wpmEachSecond;   // for the chart on the results page
inline std::vector<char> trainedKeys;       // keys trained in this round, weakest first
inline std::vector<char> pickedKeys;        // a key you picked on the stats page, or empty
inline int currentLesson = 0;               // counted from 0

inline RoundResult result;                  // the last finished round
inline int starsEarned = 0;                 // in the last finished lesson

inline Pointer pointer;                     // mouse position and buttons, see canvas.h
inline bool windowActive = true;            // false while you are using another program
inline bool menusHidden = false;            // true while typing; moving the mouse shows the menus again

// ---------------------------------------------------------------- small helpers

// Asks Windows to draw the window again.
inline void redraw() { InvalidateRect(window, nullptr, FALSE); }

// A precise clock, in milliseconds.
inline double currentTime() {
    LARGE_INTEGER ticks, ticksPerSecond;
    QueryPerformanceCounter(&ticks);
    QueryPerformanceFrequency(&ticksPerSecond);
    return ticks.QuadPart * 1000.0 / ticksPerSecond.QuadPart;
}

// ---------------------------------------------------------------- saving and loading

// The save file: %APPDATA%\TypeTrainer\profile.txt
inline std::wstring saveFilePath() {
    wchar_t appData[MAX_PATH];
    const HRESULT found = SHGetFolderPathW(nullptr, CSIDL_APPDATA | CSIDL_FLAG_CREATE, nullptr, 0, appData);
    if (FAILED(found)) return L"typetrainer.txt";
    const std::wstring folder = std::wstring(appData) + L"\\TypeTrainer";
    CreateDirectoryW(folder.c_str(), nullptr);
    return folder + L"\\profile.txt";
}

// Writes a temporary file first and then swaps it in,
// so your progress is safe even if the PC turns off while saving.
inline void saveProfile() {
    const std::wstring path = saveFilePath();
    const std::wstring temporaryPath = path + L".tmp";

    std::ofstream file(temporaryPath.c_str());
    profile.save(file);
    file.close();
    bool saved = !file.fail();
    if (saved) saved = MoveFileExW(temporaryPath.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING);

    static bool alreadyWarned = false;   // "static": keeps its value between calls
    if (!saved && !alreadyWarned) {
        alreadyWarned = true;
        const std::wstring message = L"Could not save your progress to\n" + path;
        MessageBoxW(window, message.c_str(), L"Type Trainer", MB_ICONWARNING);
    }
}

inline void loadProfile() {
    const std::wstring path = saveFilePath();
    std::ifstream file(path.c_str());
    if (!file) return;   // no save file yet
    const bool loaded = profile.load(file);
    file.close();
    if (!loaded) {   // keep the damaged file under another name instead of overwriting it
        const std::wstring badPath = path + L".bad";
        MoveFileExW(path.c_str(), badPath.c_str(), MOVEFILE_REPLACE_EXISTING);
    }
}

// ---------------------------------------------------------------- starting a round

// Every mode has a time limit except lessons, which end when the text ends.
inline bool hasTimeLimit() { return mode != LessonMode; }

inline std::string makeText(int wordCount) {
    if (mode == Weak) return textGenerator.weakKeyWords(trainedKeys, wordCount, profile.complexWords);
    if (mode == Drill) return textGenerator.drill(trainedKeys, wordCount);
    if (mode == LessonMode) return textGenerator.lesson(currentLesson, wordCount);
    return textGenerator.words(wordCount, profile.punctuation, profile.numbers, profile.complexWords);
}

// Starts a new round in the current mode. Tab also calls this, to restart.
inline void startRound() {
    const bool leftUnfinished = screen == Typing && currentRound.started();
    if (leftUnfinished) saveProfile();   // the key statistics still count

    trainedKeys.clear();
    if (mode == Weak) trainedKeys = profile.weakestKeys(6);
    if (mode == Drill) trainedKeys = pickedKeys.empty() ? profile.weakestKeys(3) : pickedKeys;

    currentRound = TypingRound();
    currentRound.stopOnMistake = profile.stopOnMistake;
    currentRound.addText(makeText(mode == LessonMode ? 30 : 80));
    wpmEachSecond.clear();
    screen = Typing;
    menusHidden = false;
    redraw();
}

inline void setMode(Mode newMode) {
    mode = newMode;
    pickedKeys.clear();
    startRound();
}

inline void startLesson(int number) {
    currentLesson = number;
    setMode(LessonMode);
}

inline void drillKey(char key) {
    mode = Drill;
    pickedKeys = {key};
    startRound();
}

inline void openScreen(Screen newScreen) {
    startRound();
    screen = newScreen;
    pointer.focus = -1;
}

// ---------------------------------------------------------------- finishing a round

inline void finishRound(double endTime) {
    result.when = std::time(nullptr);
    result.mode = mode;
    result.wpm = currentRound.wpm(endTime);
    result.accuracy = currentRound.accuracy();
    result.seconds = currentRound.secondsSoFar(endTime);
    profile.addResult(result);

    if (mode == LessonMode) {
        starsEarned = starsFor(result.wpm, result.accuracy);
        profile.stars[currentLesson] = std::max(profile.stars[currentLesson], starsEarned);
    }
    screen = Results;
    menusHidden = false;
    pointer.focus = -1;
    saveProfile();
    redraw();
}

// True if you just passed a lesson and there is another one after it.
inline bool nextLessonReady() {
    return mode == LessonMode && starsEarned > 0 && currentLesson + 1 < lessonCount;
}

// Enter on the results page.
inline void continueAfterResults() {
    if (nextLessonReady()) currentLesson++;
    startRound();
}

// Finishes the round if the time is up. Returns true if it did.
inline bool finishIfTimeIsUp() {
    if (!hasTimeLimit() || !currentRound.started()) return false;
    if (currentRound.secondsSoFar(currentTime()) < profile.seconds) return false;
    finishRound(currentRound.startTime + profile.seconds * 1000.0);
    return true;
}

// ---------------------------------------------------------------- events

// You typed a character.
inline void typeCharacter(char character) {
    if (finishIfTimeIsUp()) return;
    pointer.focus = -1;
    menusHidden = true;

    const double now = currentTime();
    currentRound.type(character, now, profile);

    const size_t charactersLeft = currentRound.text.size() - currentRound.position;
    if (hasTimeLimit() && charactersLeft < 300) currentRound.addText(makeText(50));   // never run out of text
    if (currentRound.finished()) finishRound(now);
    redraw();
}

// Called about 10 times per second, to update the countdown and the chart data.
inline void onClockTick() {
    if (screen != Typing || !currentRound.started()) return;
    const double now = currentTime();
    const double seconds = currentRound.secondsSoFar(now);
    const bool nextSecondReached = seconds >= wpmEachSecond.size() + 1;
    if (nextSecondReached) wpmEachSecond.push_back(currentRound.wpm(now));
    finishIfTimeIsUp();
    redraw();
}

// Turns a yes/no setting on or off, for example: toggle(profile.numbers)
inline void toggle(bool& setting) {
    setting = !setting;   // the & means this changes the original, not a copy
    saveProfile();
    const Screen currentScreen = screen;
    startRound();             // the new setting may need a different text
    screen = currentScreen;   // but stay on the same page
}

inline void setRoundLength(int seconds) {
    profile.seconds = seconds;
    saveProfile();
    startRound();
}

inline void askToResetStats() {
    const int answer = MessageBoxW(window, L"Delete all key stats, history and lesson stars?\nThis cannot be undone.",
                                   L"Reset stats", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
    if (answer != IDYES) return;
    profile.resetStats();
    saveProfile();
    redraw();
}
