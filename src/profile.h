// profile.h - everything the program remembers about you: key statistics, history and settings.
// It also turns that data into text for the save file, and reads it back.
#pragma once
#include <istream>
#include <map>
#include <ostream>
#include <vector>
#include "keys.h"
#include "lessons.h"

// The result of one finished round.
struct RoundResult {
    long long when = 0;    // date and time, as seconds since 1 January 1970
    int mode = 0;          // see "enum Mode" in app.h
    double wpm = 0;
    double accuracy = 0;   // 0 to 1
    double seconds = 0;
};

class Profile {
public:
    // A map stores pairs. Here each key (a char) is paired with its statistics.
    std::map<char, KeyStats> keys;
    std::vector<RoundResult> history;   // a vector is a list that can grow; oldest round first
    int stars[lessonCount] = {};        // best stars for each lesson

    // Settings, with their starting values
    int seconds = 30;
    bool punctuation = false;
    bool numbers = false;
    bool complexWords = false;
    bool stopOnMistake = true;
    bool showKeyboard = true;

    // ---- statistics ----

    void addKeyPress(char expected, bool correct, double time) {
        const char key = keyFor(expected);
        if (key != 0) keys[key].addPress(correct, time);
    }

    // All keys with enough data, sorted from weakest to strongest.
    std::vector<char> keysFromWeakToStrong() const {
        std::vector<char> list;
        for (const auto& [key, stats] : keys) {
            if (stats.hasEnoughData()) list.push_back(key);
        }
        auto isWeaker = [this](char a, char b) { return keys.at(a).score() < keys.at(b).score(); };
        std::stable_sort(list.begin(), list.end(), isWeaker);
        return list;
    }

    // The weakest keys, weakest first. Takes at most half of the keys,
    // so a key is never listed as both weak and strong.
    std::vector<char> weakestKeys(size_t howMany) const {
        std::vector<char> list = keysFromWeakToStrong();
        list.resize(std::min(howMany, (list.size() + 1) / 2));
        return list;
    }

    // The strongest keys, strongest first.
    std::vector<char> strongestKeys(size_t howMany) const {
        std::vector<char> list = keysFromWeakToStrong();
        std::reverse(list.begin(), list.end());
        list.resize(std::min(howMany, list.size() / 2));
        return list;
    }

    void addResult(const RoundResult& result) {
        history.push_back(result);
        if (history.size() > 1000) history.erase(history.begin());   // keep the last 1000 rounds
    }

    void resetStats() {
        keys.clear();
        history.clear();
        for (int& s : stars) s = 0;
    }

    // ---- save file ----
    // Each line starts with a word that says what it holds, for example "stars 3 2 0 ...".
    // The last line is "end". If it is missing, the file is damaged.

    void save(std::ostream& out) const {
        out.precision(10);
        out << "typetrainer 1\n";
        out << "options " << seconds << ' ' << punctuation << ' ' << numbers << ' ' << stopOnMistake << '\n';
        out << "keyboard " << showKeyboard << '\n';
        out << "complex " << complexWords << '\n';
        out << "stars";
        for (int s : stars) out << ' ' << s;
        out << '\n';
        for (const auto& [key, s] : keys) {
            out << "key " << int(key) << ' ' << s.hits << ' ' << s.misses << ' ' << s.timedHits << ' '
                << s.milliseconds << ' ' << s.accuracy << '\n';
        }
        for (const RoundResult& r : history) {
            out << "session " << r.when << ' ' << r.mode << ' ' << r.wpm << ' ' << r.accuracy << ' ' << r.seconds << '\n';
        }
        out << "end\n";
    }

    // Returns true if the file was read. If it is damaged, returns false and changes nothing.
    bool load(std::istream& in) {
        Profile loaded;   // fill a new profile first, and only keep it if everything is fine
        std::string word;
        int version = 0;
        in >> word >> version;
        if (word != "typetrainer" || version != 1) return false;

        while (in >> word) {
            if (word == "end") {
                *this = loaded;
                return true;
            } else if (word == "options") {
                in >> loaded.seconds >> loaded.punctuation >> loaded.numbers >> loaded.stopOnMistake;
                if (loaded.seconds < 5 || loaded.seconds > 600) loaded.seconds = 30;
            } else if (word == "keyboard") {
                in >> loaded.showKeyboard;
            } else if (word == "complex") {
                in >> loaded.complexWords;
            } else if (word == "stars") {
                for (int& s : loaded.stars) in >> s;
            } else if (word == "key") {
                int key = 0;
                KeyStats s;
                in >> key >> s.hits >> s.misses >> s.timedHits >> s.milliseconds >> s.accuracy;
                const bool valid = key > 0 && key < 128 && keyFor(char(key)) == key;
                if (valid) loaded.keys[char(key)] = s;
            } else if (word == "session") {
                RoundResult r;
                in >> r.when >> r.mode >> r.wpm >> r.accuracy >> r.seconds;
                loaded.history.push_back(r);
            } else {
                return false;   // unknown line
            }
            if (!in) return false;   // a number was missing or unreadable
        }
        return false;   // no "end" line
    }
};
