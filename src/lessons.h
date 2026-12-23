// lessons.h - the list of lessons and how stars are earned.
#pragma once
#include <string>

struct Lesson {
    std::string name;      // shown on the lessons page
    std::string newKeys;   // keys this lesson teaches
    std::string allKeys;   // every key this lesson may use, including keys from earlier lessons
};

constexpr int lessonCount = 12;

inline const Lesson lessons[lessonCount] = {
    // name                       newKeys       allKeys
    {"Index fingers: F J",        "fj",         "fj"},
    {"Middle fingers: D K",       "dk",         "fjdk"},
    {"Ring fingers: S L",         "sl",         "fjdksl"},
    {"Little fingers: A ;",       "a;",         "fjdksla;"},
    {"Home row: G H",             "gh",         "asdfghjkl"},
    {"Top row: E I",              "ei",         "asdfghjklei"},
    {"Top row: R U T Y",          "ruty",       "asdfghjkleiruty"},
    {"Top row: W O Q P",          "woqp",       "asdfghjkleirutywoqp"},
    {"Bottom row: V M N B",       "vmnb",       "asdfghjkleirutywoqpvmnb"},
    {"Bottom row: C X Z",         "cxz",        "abcdefghijklmnopqrstuvwxyz"},
    {"Punctuation: , . ' ? !",    ",.'?!",      "abcdefghijklmnopqrstuvwxyz"},
    {"Number row",                "1234567890", "abcdefghijklmnopqrstuvwxyz"},
};

// Lessons are numbered from 0 in the code, so the 11th and 12th lessons are 10 and 11.
constexpr int firstLessonWithRealWords = 4;
constexpr int punctuationLesson = 10;
constexpr int numberLesson = 11;

// Stars for a finished lesson. Accuracy 0.97 means 97%.
// If you change these numbers, also change the text at the bottom of drawLessons() in screens.h.
inline int starsFor(double wpm, double accuracy) {
    if (accuracy >= 0.97 && wpm >= 30) return 3;
    if (accuracy >= 0.93 && wpm >= 18) return 2;
    if (accuracy >= 0.85) return 1;
    return 0;
}
