// text_generator.h - makes the text you type in each mode.
#pragma once
#include <map>
#include <random>
#include <string>
#include <vector>
#include "complex_words.h"
#include "lessons.h"
#include "words.h"

class TextGenerator {
public:
    // The seed decides which random numbers come out. The tests use a fixed seed;
    // the program uses random_device, so every round is different.
    explicit TextGenerator(unsigned seed = std::random_device{}()) : random(seed) {}

    // Text for the "words" mode.
    std::string words(int count, bool punctuation, bool numbers, bool complex) {
        std::vector<std::string> list;
        for (int i = 0; i < count; i++) {
            if (numbers && chance(0.15)) list.push_back(randomNumber());
            else if (complex) list.push_back(complexWord());
            else list.push_back(commonWord());
        }
        if (punctuation) addPunctuation(list);
        return join(list);
    }

    // Text for the "weak keys" mode: about 8 of every 10 words contain a weak key.
    std::string weakKeyWords(const std::vector<char>& weakKeys, int count, bool complex) {
        std::vector<std::string> list;
        for (int i = 0; i < count; i++) {
            if (!weakKeys.empty() && chance(0.8)) list.push_back(wordWithKey(pickWeakKey(weakKeys), weakKeys, complex));
            else if (complex) list.push_back(complexWord());
            else list.push_back(commonWord());
        }
        return join(list);
    }

    // Text for the "key drill" mode: short patterns such as "ppfp" or "apa", mixed with words.
    std::string drill(const std::vector<char>& weakKeys, int count) {
        if (weakKeys.empty()) return words(count, false, false, false);

        std::vector<std::string> list;
        while (int(list.size()) < count) {
            const char key = pickWeakKey(weakKeys);
            const char home = pickLetter("asdfjkl");
            const char vowel = pickLetter("aeiou");
            const int pattern = randomBelow(5);
            if (pattern == 0) list.push_back({key, key, home, key});
            if (pattern == 1) list.push_back({home, key, home, key});
            if (pattern == 2) list.push_back({key, vowel, key});
            if (pattern == 3) list.push_back({vowel, key, vowel});
            // pattern 4: no letter pattern, only the word below
            list.push_back(wordWithKey(key, weakKeys, false));
        }
        list.resize(count);
        return join(list);
    }

    // Text for a lesson. `number` counts from 0.
    std::string lesson(int number, int count) {
        const Lesson& lesson = lessons[number];

        // Find real words that use only the keys learned so far, and at least one new key.
        std::vector<std::string> realWords;
        if (number >= firstLessonWithRealWords && number < punctuationLesson) {
            for (const std::string word : everydayWords) {
                const bool onlyKnownKeys = word.find_first_not_of(lesson.allKeys) == std::string::npos;
                const bool hasNewKey = word.find_first_of(lesson.newKeys) != std::string::npos;
                if (word.size() <= 7 && onlyKnownKeys && hasNewKey) realWords.push_back(word);
            }
        }

        std::vector<std::string> list;
        for (int i = 0; i < count; i++) {
            const bool warmUp = i < count / 4;   // the first quarter is letter patterns
            if (number == punctuationLesson) {
                const char mark = lesson.newKeys[i % lesson.newKeys.size()];   // take turns
                list.push_back(mark == '\'' ? "'" + commonWord() + "'" : commonWord() + mark);
            } else if (number == numberLesson) {
                const bool everyThird = i % 3 == 2;
                list.push_back(everyThird ? commonWord() : randomNumber());
            } else if (realWords.size() >= 8 && !warmUp) {
                list.push_back(realWords[randomBelow(realWords.size())]);
            } else {
                list.push_back(letterPattern(lesson));
            }
        }
        return join(list);
    }

private:
    std::mt19937 random;   // the random number generator

    // For each letter, the words that contain it. Filled in the first time a letter is needed.
    std::map<char, std::vector<std::string>> everydayWordsWith, complexWordsWith;

    // ---- random choices ----

    // A whole number from 0 up to, but not including, `limit`.
    int randomBelow(size_t limit) {
        return int(std::uniform_int_distribution<size_t>(0, limit - 1)(random));
    }
    // True with the given probability: chance(0.8) is true 80% of the time.
    bool chance(double probability) {
        return std::uniform_real_distribution<double>(0, 1)(random) < probability;
    }
    char pickLetter(const std::string& letters) { return letters[randomBelow(letters.size())]; }

    std::string commonWord() { return commonWords[randomBelow(std::size(commonWords))]; }
    std::string complexWord() { return complexWords[randomBelow(std::size(complexWords))]; }

    // A number with 1 to 4 digits.
    std::string randomNumber() {
        std::string number;
        const int digits = 1 + randomBelow(4);
        for (int i = 0; i < digits; i++) number += pickLetter("0123456789");
        return number;
    }

    // Picks one of the weak keys. The list starts with the weakest key, which is picked most often.
    char pickWeakKey(const std::vector<char>& weakKeys) {
        std::vector<double> weights;
        for (size_t i = 0; i < weakKeys.size(); i++) weights.push_back(1.0 / (1.0 + 0.4 * i));
        std::discrete_distribution<int> pick(weights.begin(), weights.end());
        return weakKeys[pick(random)];
    }

    // ---- building words ----

    // 3 or 4 letters, mostly the new keys of the lesson.
    std::string letterPattern(const Lesson& lesson) {
        std::string pattern;
        const int length = 3 + randomBelow(2);
        for (int i = 0; i < length; i++) pattern += pickLetter(chance(0.65) ? lesson.newKeys : lesson.allKeys);
        return pattern;
    }

    // Any text that makes you press `key`.
    std::string wordWithKey(char key, const std::vector<char>& weakKeys, bool complex) {
        if (key >= '0' && key <= '9') {
            std::string number = randomNumber();
            number[randomBelow(number.size())] = key;   // put the wanted digit somewhere in it
            return number;
        }
        if (key >= 'a' && key <= 'z') return letterWord(key, weakKeys, complex);

        // What is left are the punctuation keys.
        const std::string word = commonWord();
        if (key == '\'') return word + "'s";
        if (key == '`') return "`" + word + "`";
        if (key == '[' || key == ']') return "[" + word + "]";
        if (key == '-' || key == '=' || key == '/' || key == '\\') return word + key + commonWord();
        return word + key;   // , . ;
    }

    std::string letterWord(char letter, const std::vector<char>& weakKeys, bool complex) {
        std::vector<std::string>& choices = complex ? complexWordsWith[letter] : everydayWordsWith[letter];
        if (choices.empty()) {
            auto addIfItHasLetter = [&](const std::string& word) {
                if (word.find(letter) != std::string::npos) choices.push_back(word);
            };
            if (complex) for (auto word : complexWords) addIfItHasLetter(word);
            else for (auto word : everydayWords) addIfItHasLetter(word);
        }

        // Try three random words and keep the one with the most weak keys.
        std::string bestWord;
        int bestCount = -1;
        for (int attempt = 0; attempt < 3; attempt++) {
            const std::string word = choices[randomBelow(choices.size())];
            int count = 0;
            for (char key : weakKeys) {
                if (word.find(key) != std::string::npos) count++;
            }
            if (count > bestCount) {
                bestCount = count;
                bestWord = word;
            }
        }
        return bestWord;
    }

    // Adds capital letters and punctuation marks to a list of plain words.
    void addPunctuation(std::vector<std::string>& list) {
        bool startOfSentence = true;
        for (std::string& word : list) {
            if (startOfSentence && word[0] >= 'a' && word[0] <= 'z') word[0] = char(word[0] - 'a' + 'A');
            startOfSentence = false;

            const int roll = randomBelow(100);   // 0 to 99, so each step of 1 is a 1% chance
            if (roll < 9)       { word += '.'; startOfSentence = true; }
            else if (roll < 11) { word += '?'; startOfSentence = true; }
            else if (roll < 13) { word += '!'; startOfSentence = true; }
            else if (roll < 20) word += ',';
            else if (roll < 22) word += ';';
            else if (roll < 24) word = '"' + word + '"';
            else if (roll < 27) word += "'s";
        }
    }

    // Puts the words into one text with a space between them.
    static std::string join(const std::vector<std::string>& list) {
        std::string text;
        for (const std::string& word : list) {
            if (!text.empty()) text += ' ';
            text += word;
        }
        return text;
    }
};
