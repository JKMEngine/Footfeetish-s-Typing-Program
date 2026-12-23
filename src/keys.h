// keys.h - remembers how fast and how accurate you are on each key.
#pragma once
#include <algorithm>
#include <string>

// Every key that can be trained. A key is named by the character it types without Shift.
// (Two backslashes in the text below mean one backslash.)
inline const std::string trainableKeys = "`1234567890-=qwertyuiop[]\\asdfghjkl;'zxcvbnm,./";

// Finds which key types a character. Examples: 'A' -> 'a', '?' -> '/', 'x' -> 'x'.
// Returns 0 for space and for characters that are not on the keyboard.
inline char keyFor(char character) {
    if (character >= 'A' && character <= 'Z') return char(character - 'A' + 'a');

    // Each character in the first text is typed with Shift + the key below it in the second text.
    const std::string withShift    = "~!@#$%^&*()_+{}|:\"<>?";
    const std::string withoutShift = "`1234567890-=[]\\;',./";
    const size_t position = withShift.find(character);
    if (position != std::string::npos) return withoutShift[position];   // npos means "not found"

    if (trainableKeys.find(character) != std::string::npos) return character;
    return 0;
}

// The statistics of one key.
struct KeyStats {
    int hits = 0;              // times typed correctly
    int misses = 0;            // times typed wrong
    int timedHits = 0;         // hits that also had a usable time
    double milliseconds = 0;   // average time to press the key
    double accuracy = 1;       // average accuracy: 0 = always wrong, 1 = always right

    // A key is only called weak or strong after enough presses.
    bool hasEnoughData() const {
        return hits + misses >= 5 && timedHits >= 3;
    }

    // Words per minute, where one "word" is 5 key presses.
    double wpm() const {
        if (milliseconds <= 0) return 0;
        const double pressesPerMinute = 60000.0 / milliseconds;
        return pressesPerMinute / 5;
    }

    // One number to compare keys: higher is better.
    // Accuracy is multiplied in three times, so mistakes hurt more than slowness.
    double score() const {
        return wpm() * accuracy * accuracy * accuracy;
    }

    // Adds one key press. Use time = 0 when the time should not count.
    void addPress(bool correct, double time) {
        if (correct) hits++;
        else misses++;

        // Move the average a little towards the new value.
        // At first each press counts equally; after 20 presses each new one counts for 5%.
        // This way your recent typing matters more than your old typing.
        const double weight = std::max(1.0 / (hits + misses), 0.05);
        const double newAccuracy = correct ? 1.0 : 0.0;   // "a ? b : c" means: if a then b, else c
        accuracy += weight * (newAccuracy - accuracy);

        if (correct && time > 0) {
            timedHits++;
            const double timeWeight = std::max(1.0 / timedHits, 0.05);
            const double newTime = std::min(time, 2000.0);   // ignore the length of long pauses
            milliseconds += timeWeight * (newTime - milliseconds);
        }
    }
};
