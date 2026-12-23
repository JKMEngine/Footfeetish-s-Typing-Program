// core.h - all typing logic, with no Windows code, so it can be tested on its own.
//
//   KeyStat    speed and accuracy of one key
//   Profile    everything that is saved: key stats, history, settings
//   Generator  makes the text to type for each mode
//   Run        one typing round: what was typed, errors, WPM
#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <istream>
#include <map>
#include <ostream>
#include <random>
#include <string>
#include <vector>
#include "words.h"

namespace core {

// Every trainable key, named by its unshifted US-layout character.
inline const std::string kKeys = "`1234567890-=qwertyuiop[]\\asdfghjkl;'zxcvbnm,./";

// Maps a typed character to its physical key. Returns 0 for space and unknown characters.
inline char baseKey(char c) {
    if (c >= 'A' && c <= 'Z') return char(c - 'A' + 'a');
    static const char shifted[] = "~!@#$%^&*()_+{}|:\"<>?";
    static const char plain[]   = "`1234567890-=[]\\;',./";
    if (c) if (const char* p = std::strchr(shifted, c)) return plain[p - shifted];
    return c && kKeys.find(c) != std::string::npos ? c : 0;
}

// Statistics for one physical key.
// `ms` and `acc` are moving averages, so recent typing counts more than old typing.
struct KeyStat {
    int hits = 0, misses = 0, timed = 0;
    double ms = 0;       // recent average time to hit the key
    double acc = 1;      // recent average accuracy, 0..1

    int samples() const { return hits + misses; }
    // A key needs this much data before it is listed as weak or strong.
    bool ranked() const { return samples() >= 5 && timed >= 3; }
    // One word = 5 characters, so WPM = 60000 / 5 / ms per key.
    double wpm() const { return ms > 0 ? 12000.0 / ms : 0; }
    // Speed discounted by mistakes; the single number keys are ranked by.
    double score() const { return wpm() * acc * acc * acc; }

    // Adds one key press. Pass elapsedMs = 0 when its timing should not count.
    void record(bool ok, double elapsedMs) {
        ok ? ++hits : ++misses;
        // Plain average for the first 20 presses, then each new press weighs 5%.
        const double a = std::max(1.0 / samples(), 0.05);
        acc += a * ((ok ? 1.0 : 0.0) - acc);
        if (ok && elapsedMs > 0) {
            ++timed;
            const double t = std::max(1.0 / timed, 0.05);
            ms += t * (std::min(elapsedMs, 2000.0) - ms);
        }
    }
};

// Summary of one finished round.
struct SessionResult {
    int64_t when = 0;   // Unix time
    int mode = 0;       // see Mode in app.h
    double wpm = 0, acc = 0, seconds = 0;   // acc is 0..1
};

// `fresh` = keys the lesson teaches, `pool` = every key it may use.
constexpr int kLessonCount = 12;
struct Lesson { const char* name; const char* fresh; const char* pool; };
inline const Lesson kLessons[kLessonCount] = {
    {"Index fingers: F J", "fj", "fj"},
    {"Middle fingers: D K", "dk", "fjdk"},
    {"Ring fingers: S L", "sl", "fjdksl"},
    {"Little fingers: A ;", "a;", "fjdksla;"},
    {"Home row: G H", "gh", "asdfghjkl"},
    {"Top row: E I", "ei", "asdfghjklei"},
    {"Top row: R U T Y", "ruty", "asdfghjkleiruty"},
    {"Top row: W O Q P", "woqp", "asdfghjkleirutywoqp"},
    {"Bottom row: V M N B", "vmnb", "asdfghjkleirutywoqpvmnb"},
    {"Bottom row: C X Z", "cxz", "abcdefghijklmnopqrstuvwxyz"},
    {"Punctuation: , . ' ? !", ",.'?!", "abcdefghijklmnopqrstuvwxyz"},
    {"Number row", "1234567890", "abcdefghijklmnopqrstuvwxyz"},
};

// Everything about the user that is saved to disk.
class Profile {
public:
    std::map<char, KeyStat> keys;
    std::vector<SessionResult> history;
    int stars[kLessonCount] = {};   // best result per lesson, 0..3

    // Settings
    int seconds = 30;            // length of a timed round
    bool punctuation = false;
    bool numbers = false;
    bool stopOnError = true;     // wait for the correct key after a mistake
    bool showKeyboard = true;

    void record(char expected, bool ok, double ms) {
        if (const char k = baseKey(expected)) keys[k].record(ok, ms);
    }

    // Keys with enough data, slowest / least accurate first.
    std::vector<char> ranking() const {
        std::vector<char> v;
        for (auto& k : keys) if (k.second.ranked()) v.push_back(k.first);
        std::stable_sort(v.begin(), v.end(), [&](char a, char b) { return keys.at(a).score() < keys.at(b).score(); });
        return v;
    }
    // The two lists never overlap: each takes at most half of the ranked keys.
    std::vector<char> worst(size_t n) const {
        auto v = ranking();
        v.resize(std::min(n, (v.size() + 1) / 2));
        return v;
    }
    std::vector<char> best(size_t n) const {
        auto v = ranking();
        std::reverse(v.begin(), v.end());
        v.resize(std::min(n, v.size() / 2));
        return v;
    }

    void addSession(const SessionResult& r) {
        history.push_back(r);
        if (history.size() > 1000) history.erase(history.begin());
    }
    void resetStats() {
        keys.clear();
        history.clear();
        std::fill(std::begin(stars), std::end(stars), 0);
    }

    // File format: one record per line, starting with a tag. "end" proves the file is complete.
    void save(std::ostream& o) const {
        o.precision(10);
        o << "typetrainer 1\n";
        o << "options " << seconds << ' ' << punctuation << ' ' << numbers << ' ' << stopOnError << '\n';
        o << "keyboard " << showKeyboard << '\n';
        o << "stars";
        for (int s : stars) o << ' ' << s;
        o << '\n';
        for (auto& k : keys)
            o << "key " << int(k.first) << ' ' << k.second.hits << ' ' << k.second.misses << ' ' << k.second.timed
              << ' ' << k.second.ms << ' ' << k.second.acc << '\n';
        for (auto& h : history)
            o << "session " << h.when << ' ' << h.mode << ' ' << h.wpm << ' ' << h.acc << ' ' << h.seconds << '\n';
        o << "end\n";
    }

    // Returns false, leaving the profile untouched, if the data is not a complete save.
    bool load(std::istream& in) {
        Profile p;
        std::string tag;
        int version = 0;
        if (!(in >> tag >> version) || tag != "typetrainer" || version != 1) return false;
        while (in >> tag) {
            if (tag == "end") { *this = p; return true; }
            if (tag == "options") {
                in >> p.seconds >> p.punctuation >> p.numbers >> p.stopOnError;
                if (p.seconds < 5 || p.seconds > 600) p.seconds = 30;
            } else if (tag == "keyboard") {
                in >> p.showKeyboard;
            } else if (tag == "stars") {
                for (int& s : p.stars) in >> s;
            } else if (tag == "key") {
                int c = 0; KeyStat k;
                in >> c >> k.hits >> k.misses >> k.timed >> k.ms >> k.acc;
                if (in && c > 0 && c < 128 && baseKey(char(c)) == c) p.keys[char(c)] = k;
            } else if (tag == "session") {
                SessionResult r;
                in >> r.when >> r.mode >> r.wpm >> r.acc >> r.seconds;
                if (in) p.history.push_back(r);
            } else return false;
            if (!in) return false;
        }
        return false;
    }
};

// Creates practice text.
class Generator {
public:
    explicit Generator(uint32_t seed = std::random_device{}()) : rng(seed) {}

    std::string words(int count, bool punct, bool nums) {
        std::vector<std::string> out;
        for (int i = 0; i < count; ++i) out.push_back(nums && chance(0.15) ? number() : common());
        if (punct) punctuate(out);
        return join(out);
    }

    // Real words, about four in five of which contain one of the focus keys (given worst first).
    std::string weakWords(const std::vector<char>& focus, int count) {
        std::vector<std::string> out;
        for (int i = 0; i < count; ++i)
            out.push_back(!focus.empty() && chance(0.8) ? wordFor(pickFocus(focus), focus) : common());
        return join(out);
    }

    // Intense practice: short repeated patterns on the focus keys mixed with words that use them.
    std::string drill(const std::vector<char>& focus, int count) {
        if (focus.empty()) return words(count, false, false);
        static const std::string home = "asdfjkl", vowels = "aeiou";
        std::vector<std::string> out;
        while (int(out.size()) < count) {
            const char k = pickFocus(focus);
            const char h = home[pick(home.size())], v = vowels[pick(vowels.size())];
            switch (pick(5)) {
                case 0: out.push_back({k, k, h, k}); break;
                case 1: out.push_back({h, k, h, k}); break;
                case 2: out.push_back({k, v, k}); break;
                case 3: out.push_back({v, k, v}); break;
                default: break;
            }
            out.push_back(wordFor(k, focus));
        }
        out.resize(count);
        return join(out);
    }

    // Lessons start with letter patterns, then use real words once enough letters are known.
    std::string lesson(int index, int count) {
        const Lesson& l = kLessons[index];
        const std::string fresh = l.fresh, pool = l.pool;
        std::vector<std::string> usable;
        if (index >= 4 && index < 10)
            for (auto w : kWords) {
                const std::string s = w;
                if (s.size() <= 7 && s.find_first_not_of(pool) == std::string::npos &&
                    s.find_first_of(fresh) != std::string::npos) usable.push_back(s);
            }
        std::vector<std::string> out;
        for (int i = 0; i < count; ++i) {
            if (index == 10) {
                std::string w = common();
                const char p = fresh[i % fresh.size()];
                if (p == '\'') w = "'" + w + "'"; else w += p;
                out.push_back(w);
            } else if (index == 11) {
                out.push_back(i % 3 == 2 ? common() : number());
            } else if (usable.size() >= 8 && i >= count / 4) {
                out.push_back(usable[pick(usable.size())]);
            } else {
                std::string s;
                const int len = 3 + pick(2);
                for (int j = 0; j < len; ++j) {
                    const std::string& from = chance(0.65) ? fresh : pool;
                    s += from[pick(from.size())];
                }
                out.push_back(s);
            }
        }
        return join(out);
    }

private:
    std::mt19937 rng;

    int pick(size_t n) { return int(std::uniform_int_distribution<size_t>(0, n - 1)(rng)); }
    bool chance(double p) { return std::uniform_real_distribution<>(0, 1)(rng) < p; }
    std::string common() { return kCommonWords[pick(std::size(kCommonWords))]; }
    std::string number() {
        std::string s;
        for (int n = 1 + pick(4); n > 0; --n) s += char('0' + pick(10));
        return s;
    }

    // Earlier (weaker) keys are chosen more often.
    char pickFocus(const std::vector<char>& f) {
        std::vector<double> w;
        for (size_t i = 0; i < f.size(); ++i) w.push_back(1.0 / (1.0 + 0.4 * i));
        return f[std::discrete_distribution<int>(w.begin(), w.end())(rng)];
    }

    // A word (or number / punctuated word) that contains key k.
    std::string wordFor(char k, const std::vector<char>& focus) {
        if (k >= '0' && k <= '9') {
            std::string s = number();
            s[pick(s.size())] = k;
            return s;
        }
        if (k < 'a' || k > 'z') {
            std::string w = common();
            switch (k) {
                case '\'': return chance(0.5) ? "'" + w + "'" : w + "'s";
                case '[': case ']': return "[" + w + "]";
                case '-': case '=': case '/': case '\\': return w + k + common();
                case '`': return "`" + w + "`";
                default: return w + k;
            }
        }
        auto& list = index[k];
        if (list.empty())
            for (auto w : kWords) if (std::strchr(w, k)) list.push_back(w);
        // Of three candidates keep the one covering the most focus keys.
        std::string bestWord;
        int bestCount = -1;
        for (int i = 0; i < 3; ++i) {
            const char* w = list[pick(list.size())];
            int n = 0;
            for (char f : focus) n += std::strchr(w, f) != nullptr;
            if (n > bestCount) { bestCount = n; bestWord = w; }
        }
        return bestWord;
    }

    // Adds capitals and punctuation to plain words.
    void punctuate(std::vector<std::string>& w) {
        bool capital = true;
        for (size_t i = 0; i < w.size(); ++i) {
            if (capital) w[i][0] = char(std::toupper((unsigned char)w[i][0]));
            capital = false;
            const double r = std::uniform_real_distribution<>(0, 1)(rng);
            if (r < 0.09) { w[i] += '.'; capital = true; }
            else if (r < 0.11) { w[i] += '?'; capital = true; }
            else if (r < 0.13) { w[i] += '!'; capital = true; }
            else if (r < 0.20) w[i] += ',';
            else if (r < 0.22) w[i] += ';';
            else if (r < 0.24) w[i] = '"' + w[i] + '"';
            else if (r < 0.27) w[i] += "'s";
        }
    }

    static std::string join(const std::vector<std::string>& v) {
        std::string s;
        for (auto& w : v) { if (!s.empty()) s += ' '; s += w; }
        return s;
    }

    std::map<char, std::vector<const char*>> index;   // letter -> words containing it, filled on demand
};

// One run of typing. Times are in milliseconds from any fixed origin.
class Run {
public:
    // Pending = not typed yet, Fixed = correct after a mistake, Erased = removed with Backspace.
    enum State : unsigned char { Pending, Right, Fixed, Wrong, Erased };

    std::string text;             // what to type
    std::vector<State> state;     // one entry per character of `text`
    size_t pos = 0;               // index of the next character
    int pressed = 0, correct = 0;
    std::map<char, int> missed;   // key -> mistakes in this round
    bool stopOnError = true;
    double startMs = -1;          // set by the first key press

    void append(const std::string& s) {
        if (!text.empty()) text += ' ';
        text += s;
        state.resize(text.size(), Pending);
    }
    bool started() const { return startMs >= 0; }
    bool finished() const { return pos >= text.size(); }

    // Handles one typed character and updates the key statistics in `profile`.
    void type(char c, double now, Profile& profile) {
        if (finished()) return;
        const bool first = !started();
        if (first) startMs = now;
        const char want = text[pos];
        const bool ok = c == want;
        ++pressed;
        if (ok) {
            // Only a clean press straight after another clean press gives a fair timing.
            const double gap = now - lastMs;
            const bool shifted = want >= 'A' && want <= 'Z';
            const bool fair = !first && lastOk && state[pos] == Pending && !shifted && gap > 0 && gap < 3000;
            if (state[pos] == Pending) profile.record(want, true, fair ? gap : 0);
            state[pos] = state[pos] == Pending ? Right : Fixed;
            ++correct;
            ++pos;
        } else {
            // Count a slip once; errors that follow it say nothing about their own keys.
            if (lastOk && state[pos] == Pending) {
                profile.record(want, false, 0);
                if (const char k = baseKey(want)) ++missed[k];
            }
            state[pos] = Wrong;
            if (!stopOnError) {
                if (c == ' ') skipWord();
                else if (want != ' ') ++pos;
            }
        }
        lastOk = ok;
        lastMs = now;
    }

    // Backspace does nothing in stop-on-error mode, because the cursor never passes a mistake.
    void backspace() {
        if (stopOnError || !started()) return;
        if (pos > 0 && !(pos < text.size() && state[pos] == Wrong)) --pos;
        retype(pos);
        lastOk = false;
    }
    void backspaceWord() {
        if (stopOnError || !started()) return;
        if (pos < text.size()) retype(pos);
        while (pos > 0 && text[pos - 1] == ' ') retype(--pos);
        while (pos > 0 && text[pos - 1] != ' ') retype(--pos);
        lastOk = false;
    }

    double seconds(double now) const { return started() ? std::max(0.0, now - startMs) / 1000.0 : 0; }
    double wpm(double now) const {
        const double s = seconds(now);
        if (s < 0.5) return 0;
        const auto good = std::count_if(state.begin(), state.begin() + pos, [](State x) { return x == Right || x == Fixed; });
        return good / 5.0 / (s / 60.0);
    }
    double accuracy() const { return pressed ? double(correct) / pressed : 1; }

private:
    double lastMs = 0;
    bool lastOk = true;

    // An erased character can be typed again but never re-counts towards key statistics.
    void retype(size_t i) { if (i < state.size() && state[i] != Pending) state[i] = Erased; }

    // Space in the middle of a word jumps to the next word; the rest counts as wrong.
    void skipWord() {
        if (text[pos] == ' ' || pos == 0 || text[pos - 1] == ' ') return;
        while (pos < text.size() && text[pos] != ' ') state[pos++] = Wrong;
        if (pos < text.size()) state[pos++] = Right;
    }
};

// Keep in step with the text at the bottom of drawLessons() in screens.h.
inline int lessonStars(double wpm, double acc) {
    if (acc >= 0.97 && wpm >= 30) return 3;
    if (acc >= 0.93 && wpm >= 18) return 2;
    return acc >= 0.85 ? 1 : 0;
}

}  // namespace core
