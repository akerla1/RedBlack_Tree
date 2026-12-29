#include <cstdlib>
#include <iostream>
#include <iterator>
#include <random>
#include <set>
#include "leaderboard.hpp"

// Provjera koja radi i u Release buildu (assert se tamo iskljucuje).
#define CHECK(c) do { if (!(c)) { std::cerr << "PAD: " #c "\n"; std::exit(1); } } while (0)

int main() {
    for (int seed = 0; seed < 20; ++seed) {
        std::mt19937 rng(seed);
        RBTree<int> t;
        std::set<int> s;
        for (int i = 0; i < 5000; ++i) {
            int k = static_cast<int>(rng() % 2000);
            if (rng() % 2) CHECK(t.insert(k) == s.insert(k).second);
            else CHECK(t.erase(k) == (s.erase(k) == 1));
            CHECK(t.size() == s.size());
            CHECK(t.valid());
            CHECK(t.countGreater(k) ==
                  static_cast<std::size_t>(std::distance(s.upper_bound(k), s.end())));
        }
        CHECK(t.largest(s.size()) == std::vector<int>(s.rbegin(), s.rend()));
    }

    for (int dir : {1, -1}) {
        RBTree<int> t;
        for (int i = 0; i < 100000; ++i) t.insert(dir * i);
        CHECK(t.valid());
        std::cout << (dir > 0 ? "rastuci" : "opadajuci") << ": visina " << t.height()
                  << ", rotacija " << t.rotations() << '\n';
    }

    Leaderboard b;
    CHECK(b.add(1, "A", 10));
    CHECK(!b.add(1, "B", 20));
    CHECK(b.add(2, "B", 10));
    CHECK(b.rank(1) == 1 && b.rank(2) == 2);
    CHECK(b.update(2, 11) && b.rank(2) == 1);
    CHECK(b.remove(2) && !b.remove(2) && !b.update(2, 5));
    CHECK(b.rank(2) == 0 && b.size() == 1 && b.top(5).size() == 1);
    Leaderboard::Entry e;
    CHECK(b.best(e) && e.id == 1 && b.worst(e) && e.id == 1);
    CHECK(b.add(3, "C", 5) && b.worst(e) && e.id == 3);
    Leaderboard empty;
    CHECK(!empty.best(e) && !empty.worst(e));
    std::cout << "Svi testovi prosli\n";
}
