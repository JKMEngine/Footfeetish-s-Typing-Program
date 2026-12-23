// Checks the logic in core.h. Prints the failing line, or "all tests passed".
#include <cassert>
#include <cstdio>
#include <sstream>
#include "../src/core.h"
using namespace core;
#undef assert
#define assert(x) do { if (!(x)) { std::printf("FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)

int main() {
    assert(baseKey('Q') == 'q' && baseKey('"') == '\'' && baseKey('?') == '/' && baseKey('!') == '1');
    assert(baseKey(' ') == 0 && baseKey(0) == 0);

    {   // stop on error: one miss, no timing from the corrected key
        Profile p; Run r; r.append("abc");
        r.type('a', 1000, p); r.type('x', 1100, p); r.type('y', 1150, p); r.type('b', 1300, p); r.type('c', 1500, p);
        assert(r.finished() && r.pressed == 5 && r.correct == 3 && r.state[1] == Run::Fixed);
        assert(p.keys['a'].hits == 1 && p.keys['a'].timed == 0);
        assert(p.keys['b'].misses == 1 && p.keys['b'].hits == 0);
        assert(p.keys['c'].timed == 1 && std::fabs(p.keys['c'].ms - 200) < 1e-9);
        assert(r.missed['b'] == 1);
    }
    {   // free mode: errors advance, backspace and word skip work
        Profile p; Run r; r.stopOnError = false; r.append("the cat sat");
        r.type('t', 1, p); r.type('x', 2, p); r.type('y', 3, p);
        assert(r.pos == 3 && p.keys['h'].misses == 1 && p.keys['e'].misses == 0);
        r.backspace(); r.backspace(); assert(r.pos == 1);
        r.type('h', 4, p); r.type('e', 5, p); r.type('z', 6, p); assert(r.pos == 3);
        r.type(' ', 7, p); assert(r.pos == 4);
        assert(p.keys['h'].hits == 0);
        r.type('c', 8, p); r.type(' ', 9, p); assert(r.pos == 8 && r.state[5] == Run::Wrong);
        r.backspaceWord(); assert(r.pos == 4);
        r.type(' ', 10, p); assert(r.pos == 4);
    }
    {   // ranking and persistence
        Profile p;
        const std::string ks = "qwertyuiopas";
        for (size_t i = 0; i < ks.size(); ++i) for (int n = 0; n < 40; ++n) p.record(ks[i], true, 400 - 20.0 * i);
        for (int n = 0; n < 10; ++n) p.record('s', false, 0);
        p.record('z', true, 100);
        auto w = p.worst(5), b = p.best(5);
        assert(w[0] == 's' && w[1] == 'q' && b[0] == 'a' && w.size() == 5 && b.size() == 5);
        p.addSession({123, 1, 55.5, 0.97, 30}); p.stars[2] = 3; p.stopOnError = false; p.showKeyboard = false;
        std::stringstream s; p.save(s);
        Profile q; assert(q.load(s));
        assert(q.ranking() == p.ranking() && q.history.size() == 1 && q.stars[2] == 3 && !q.stopOnError && !q.showKeyboard);
        std::stringstream v1("typetrainer 1\noptions 60 1 0 1\nstars 0 0 0 0 0 0 0 0 0 0 0 0\nkey 97 9 1 8 150 0.9\nend\n");
        Profile old; assert(old.load(v1) && old.seconds == 60 && old.showKeyboard && old.keys['a'].hits == 9);
        std::string cut = s.str(); cut.resize(cut.size() / 2);
        std::stringstream t(cut); assert(!q.load(t) && q.history.size() == 1);
    }
    {   // generated text
        Generator g(1);
        auto typeable = [](const std::string& s) {
            for (char c : s) if (c != ' ' && !baseKey(c)) return false;
            return !s.empty() && s.find("  ") == std::string::npos;
        };
        const std::string t = g.weakWords({'q', 'z', 'x'}, 1000);
        int hit = 0; std::stringstream s(t); std::string w;
        while (s >> w) hit += w.find_first_of("qzx") != std::string::npos;
        assert(hit > 700 && hit < 900);
        for (char k : kKeys) {
            assert(typeable(g.weakWords({k}, 50)) && g.weakWords({k}, 50).find(k) != std::string::npos);
            assert(typeable(g.drill({k}, 50)));
        }
        for (int i = 0; i < kLessonCount; ++i) {
            const std::string l = g.lesson(i, 60);
            assert(typeable(l));
            for (const char* f = kLessons[i].fresh; *f; ++f) assert(l.find(*f) != std::string::npos);
        }
        assert(typeable(g.words(500, true, true)) && typeable(g.weakWords({}, 5)) && typeable(g.drill({}, 5)));
    }
    std::puts("all tests passed");
}
