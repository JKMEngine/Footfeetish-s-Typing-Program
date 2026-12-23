// test_core.cpp - checks that the typing logic works. GitHub runs this after every change.
// CHECK(x) stops with the line number if x is not true.
#include <cmath>
#include <cstdio>
#include <sstream>
#include "../src/text_generator.h"
#include "../src/typing_round.h"

#define CHECK(x) do { if (!(x)) { std::printf("FAILED on line %d: %s\n", __LINE__, #x); return 1; } } while (0)

int main() {
    CHECK(keyFor('Q') == 'q' && keyFor('"') == '\'' && keyFor('?') == '/' && keyFor('!') == '1');
    CHECK(keyFor(' ') == 0 && keyFor(0) == 0);

    {   // stop on error: one miss, no timing from the corrected key
        Profile p; TypingRound r; r.addText("abc");
        r.type('a', 1000, p); r.type('x', 1100, p); r.type('y', 1150, p); r.type('b', 1300, p); r.type('c', 1500, p);
        CHECK(r.finished() && r.keysPressed == 5 && r.keysCorrect == 3 && r.states[1] == CharState::Corrected);
        CHECK(p.keys['a'].hits == 1 && p.keys['a'].timedHits == 0);
        CHECK(p.keys['b'].misses == 1 && p.keys['b'].hits == 0);
        CHECK(p.keys['c'].timedHits == 1 && std::fabs(p.keys['c'].milliseconds - 200) < 1e-9);
        CHECK(r.mistakes['b'] == 1);
    }
    {   // free mode: errors advance, backspace and word skip work
        Profile p; TypingRound r; r.stopOnMistake = false; r.addText("the cat sat");
        r.type('t', 1, p); r.type('x', 2, p); r.type('y', 3, p);
        CHECK(r.position == 3 && p.keys['h'].misses == 1 && p.keys['e'].misses == 0);
        r.backspace(); r.backspace(); CHECK(r.position == 1);
        r.type('h', 4, p); r.type('e', 5, p); r.type('z', 6, p); CHECK(r.position == 3);
        r.type(' ', 7, p); CHECK(r.position == 4);
        CHECK(p.keys['h'].hits == 0);
        r.type('c', 8, p); r.type(' ', 9, p); CHECK(r.position == 8 && r.states[5] == CharState::Wrong);
        r.backspaceWord(); CHECK(r.position == 4);
        r.type(' ', 10, p); CHECK(r.position == 4);
    }
    {   // ranking and persistence
        Profile p;
        const std::string ks = "qwertyuiopas";
        for (size_t i = 0; i < ks.size(); ++i) for (int n = 0; n < 40; ++n) p.addKeyPress(ks[i], true, 400 - 20.0 * i);
        for (int n = 0; n < 10; ++n) p.addKeyPress('s', false, 0);
        p.addKeyPress('z', true, 100);
        auto w = p.weakestKeys(5), b = p.strongestKeys(5);
        CHECK(w[0] == 's' && w[1] == 'q' && b[0] == 'a' && w.size() == 5 && b.size() == 5);
        p.addResult({123, 1, 55.5, 0.97, 30}); p.stars[2] = 3; p.stopOnMistake = false; p.showKeyboard = false;
        std::stringstream s; p.save(s);
        Profile q; CHECK(q.load(s));
        CHECK(q.keysFromWeakToStrong() == p.keysFromWeakToStrong() && q.history.size() == 1 && q.stars[2] == 3 && !q.stopOnMistake && !q.showKeyboard);
        std::stringstream v1("typetrainer 1\noptions 60 1 0 1\nstars 0 0 0 0 0 0 0 0 0 0 0 0\nkey 97 9 1 8 150 0.9\nend\n");
        Profile old; CHECK(old.load(v1) && old.seconds == 60 && old.showKeyboard && old.keys['a'].hits == 9);
        std::string cut = s.str(); cut.resize(cut.size() / 2);
        std::stringstream t(cut); CHECK(!q.load(t) && q.history.size() == 1);
    }
    {   // generated text
        TextGenerator g(1);
        auto typeable = [](const std::string& s) {
            for (char c : s) if (c != ' ' && !keyFor(c)) return false;
            return !s.empty() && s.find("  ") == std::string::npos;
        };
        const std::string t = g.weakKeyWords({'q', 'z', 'x'}, 1000, false);
        int hit = 0; std::stringstream s(t); std::string w;
        while (s >> w) hit += w.find_first_of("qzx") != std::string::npos;
        CHECK(hit > 700 && hit < 900);
        for (char k : trainableKeys) {
            CHECK(typeable(g.weakKeyWords({k}, 50, false)) && g.weakKeyWords({k}, 50, false).find(k) != std::string::npos);
            CHECK(typeable(g.drill({k}, 50)));
        }
        for (int i = 0; i < lessonCount; ++i) {
            const std::string l = g.lesson(i, 60);
            CHECK(typeable(l));
            for (const char* f = lessons[i].newKeys.c_str(); *f; ++f) CHECK(l.find(*f) != std::string::npos);
        }
        CHECK(typeable(g.words(500, true, true, false)) && typeable(g.weakKeyWords({}, 5, false)) && typeable(g.drill({}, 5)));
    }
    {   // complex words: all long, and weak keys still included
        TextGenerator g(2);
        std::stringstream s(g.words(500, false, false, true));
        std::string w;
        while (s >> w) CHECK(w.size() >= 8);
        std::stringstream t(g.weakKeyWords({'q'}, 1000, true));
        int hit = 0;
        while (t >> w) hit += w.size() >= 8 && w.find('q') != std::string::npos;
        CHECK(hit > 700 && hit < 900);
    }
    {   // the complex words setting is saved
        Profile p, q; p.complexWords = true;
        std::stringstream s; p.save(s);
        CHECK(q.load(s) && q.complexWords);
    }
    std::puts("all tests passed");
}
