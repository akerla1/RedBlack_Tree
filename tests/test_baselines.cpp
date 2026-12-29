// Nasumicne operacije nad svim strukturama, uporedjene sa std::set.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <random>
#include <set>
#include "baselines.hpp"

#define CHECK(c) do { if (!(c)) { std::cerr << "PAD: " #c "\n"; std::exit(1); } } while (0)

template <class T>
void run() {
    for (int seed = 0; seed < 10; ++seed) {
        std::mt19937 rng(seed);
        T t;
        std::set<int> s;
        for (int i = 0; i < 5000; ++i) {
            int k = static_cast<int>(rng() % 1500);
            if (rng() % 2) CHECK(t.insert(k) == s.insert(k).second);
            else CHECK(t.erase(k) == (s.erase(k) == 1));
            if (i % 50 == 0)
                CHECK(t.largest(s.size() + 1) == std::vector<int>(s.rbegin(), s.rend()));
        }
    }
}

int main() {
    run<SortedVector<int>>();
    run<SearchTree<int, false>>();
    run<SearchTree<int, true>>();

    SearchTree<int, true> avl;
    for (int i = 0; i < 100000; ++i) avl.insert(i);
    CHECK(avl.height() <= 1.45 * std::log2(100002.0));
    for (int i = 0; i < 100000; i += 2) avl.erase(i);
    CHECK(avl.height() <= 1.45 * std::log2(50002.0));
    std::cout << "Svi testovi prosli\n";
}
