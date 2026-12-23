// typing_round.h - one round of typing: checks each key you press and measures speed and accuracy.
#pragma once
#include <map>
#include <string>
#include <vector>
#include "profile.h"

// What happened to each character of the text.
enum class CharState {
    NotTyped,
    Correct,
    Corrected,   // correct, but only after a mistake
    Wrong,
    Erased,      // was typed, then removed with Backspace
};

class TypingRound {
public:
    std::string text;                // the text to type
    std::vector<CharState> states;   // one state for each character in `text`
    size_t position = 0;             // the next character to type, counted from 0
    int keysPressed = 0;
    int keysCorrect = 0;
    std::map<char, int> mistakes;    // for each key, how often it was missed in this round
    bool stopOnMistake = true;       // true: you must press the right key before moving on
    double startTime = -1;           // in milliseconds; -1 until the first key press

    void addText(const std::string& more) {
        if (!text.empty()) text += ' ';
        text += more;
        states.resize(text.size(), CharState::NotTyped);
    }

    bool started() const { return startTime >= 0; }
    bool finished() const { return position >= text.size(); }

    // Handles one typed character. `now` is the current time in milliseconds.
    void type(char typed, double now, Profile& profile) {
        if (finished()) return;
        const bool firstKey = !started();
        if (firstKey) startTime = now;

        const char expected = text[position];
        const bool firstTry = states[position] == CharState::NotTyped;
        const bool correct = typed == expected;
        keysPressed++;

        if (correct) {
            keysCorrect++;
            if (firstTry) {
                // The time since the last key only says something about this key if the last key was
                // also correct, Shift was not needed, and you did not take a break.
                const double time = now - lastKeyTime;
                const bool isCapital = expected >= 'A' && expected <= 'Z';
                const bool timeCounts = !firstKey && lastKeyCorrect && !isCapital && time < 3000;
                profile.addKeyPress(expected, true, timeCounts ? time : 0);
            }
            states[position] = firstTry ? CharState::Correct : CharState::Corrected;
            position++;
        } else {
            // Several wrong keys in a row count as one mistake for the statistics.
            if (firstTry && lastKeyCorrect) {
                profile.addKeyPress(expected, false, 0);
                const char key = keyFor(expected);
                if (key != 0) mistakes[key]++;
            }
            states[position] = CharState::Wrong;
            if (!stopOnMistake) moveOnAfterMistake(typed, expected);
        }
        lastKeyCorrect = correct;
        lastKeyTime = now;
    }

    // Removes the last character. Not needed with stopOnMistake, because you never pass a mistake.
    void backspace() {
        if (stopOnMistake || !started()) return;
        const bool mistakeHere = !finished() && states[position] == CharState::Wrong;
        if (!mistakeHere && position > 0) position--;
        erase(position);
        lastKeyCorrect = false;
    }

    // Ctrl + Backspace: removes the last word.
    void backspaceWord() {
        if (stopOnMistake || !started()) return;
        erase(position);
        while (position > 0 && text[position - 1] == ' ') erase(--position);
        while (position > 0 && text[position - 1] != ' ') erase(--position);
        lastKeyCorrect = false;
    }

    double secondsSoFar(double now) const {
        if (!started() || now < startTime) return 0;
        return (now - startTime) / 1000;
    }

    // Words per minute. One "word" is 5 correct characters, including spaces.
    double wpm(double now) const {
        const double seconds = secondsSoFar(now);
        if (seconds < 0.5) return 0;   // too early to say
        int good = 0;
        for (size_t i = 0; i < position; i++) {
            if (states[i] == CharState::Correct || states[i] == CharState::Corrected) good++;
        }
        const double minutes = seconds / 60;
        return good / 5.0 / minutes;
    }

    // 0 to 1. For example, 0.95 means 95% of your key presses were correct.
    double accuracy() const {
        if (keysPressed == 0) return 1;
        return double(keysCorrect) / keysPressed;
    }

private:
    double lastKeyTime = 0;
    bool lastKeyCorrect = true;

    void erase(size_t i) {
        if (i < states.size() && states[i] != CharState::NotTyped) states[i] = CharState::Erased;
    }

    void moveOnAfterMistake(char typed, char expected) {
        if (typed == ' ') skipToNextWord();
        else if (expected != ' ') position++;   // extra letters at the end of a word: wait for space
    }

    // Space in the middle of a word: the rest of the word counts as wrong.
    void skipToNextWord() {
        const bool atWordStart = position == 0 || text[position - 1] == ' ';
        if (atWordStart) {
            return;
        }
        while (!finished() && text[position] != ' ') states[position++] = CharState::Wrong;
        if (!finished()) states[position++] = CharState::Correct;   // the space itself
    }
};
