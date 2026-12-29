// Poredjenje struktura za rang-listu. Ispisuje CSV na standardni izlaz.
// Pokretanje (iz korijena projekta): bench [folder_s_podacima] > results/rezultati.csv
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include "baselines.hpp"
#include "leaderboard.hpp"

namespace {

const int UPDATES = 10000, QUERIES = 10000, TOPN = 10, REPEATS = 3;

// std::set (klasicno RB stablo iz standardne biblioteke) kao referenca
struct StdSet {
    std::set<ScoreKey> s;
    bool insert(const ScoreKey& k) { return s.insert(k).second; }
    bool erase(const ScoreKey& k) { return s.erase(k) == 1; }
    std::vector<ScoreKey> largest(std::size_t n) const {
        std::vector<ScoreKey> out;
        for (auto it = s.rbegin(); it != s.rend() && out.size() < n; ++it) out.push_back(*it);
        return out;
    }
    int height() const { return 0; }                // nije dostupno
    std::uint64_t rotations() const { return 0; }  // nije dostupno
    static std::size_t nodeBytes() { return 0; }    // zavisi od biblioteke
};

struct Update { int id, score; };

double ms(std::chrono::steady_clock::time_point from) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count();
}

double median(std::vector<double> v) {
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}

// Vraca bodove po ID-u (indeks 0 = ID 1)
std::vector<int> load(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        std::cerr << "Nema fajla " << path << " (pokrenite: python data/generisi.py)\n";
        std::exit(1);
    }
    std::vector<int> scores;
    std::string line;
    std::getline(in, line);  // zaglavlje
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::istringstream row(line);
        std::string id, name, score;
        std::getline(row, id, ',');
        std::getline(row, name, ',');
        std::getline(row, score, ',');
        scores.push_back(std::stoi(score));
    }
    return scores;
}

template <class T>
void measure(const char* name, const char* order, const std::vector<ScoreKey>& input,
             const std::vector<int>& initial, const std::vector<Update>& updates,
             int repeats, std::vector<ScoreKey>& expected) {
    std::vector<double> tInsert, tUpdate, tTop;
    int height = 0, heightAfter = 0;
    std::uint64_t rotInsert = 0, rotUpdate = 0;
    for (int r = 0; r < repeats; ++r) {
        T t;
        std::vector<int> scores = initial;

        auto start = std::chrono::steady_clock::now();
        for (const ScoreKey& k : input) t.insert(k);
        tInsert.push_back(ms(start));
        height = t.height();
        rotInsert = t.rotations();

        start = std::chrono::steady_clock::now();
        for (const Update& u : updates) {
            int& score = scores[static_cast<std::size_t>(u.id - 1)];
            t.erase(ScoreKey{score, u.id});
            score = u.score;
            t.insert(ScoreKey{score, u.id});
        }
        tUpdate.push_back(ms(start));
        rotUpdate = t.rotations() - rotInsert;
        heightAfter = t.height();

        long long sum = 0;
        start = std::chrono::steady_clock::now();
        for (int q = 0; q < QUERIES; ++q)
            for (const ScoreKey& k : t.largest(TOPN)) sum += k.id;
        tTop.push_back(ms(start));
        volatile long long sink = sum;  // da kompajler ne izbaci petlju
        (void)sink;

        // Sve strukture moraju dati isti poredak
        std::vector<ScoreKey> top = t.largest(100);
        if (expected.empty()) expected = top;
        bool same = top.size() == expected.size();
        for (std::size_t i = 0; same && i < top.size(); ++i)
            same = top[i].id == expected[i].id && top[i].score == expected[i].score;
        if (!same) {
            std::cerr << "Razlika u rezultatima: " << name << '\n';
            std::exit(1);
        }
    }
    std::printf("%s,%s,%zu,%.4f,%.4f,%.4f,%d,%d,%llu,%llu,%zu\n", order, name, input.size(),
                median(tInsert), median(tUpdate), median(tTop), height, heightAfter,
                static_cast<unsigned long long>(rotInsert),
                static_cast<unsigned long long>(rotUpdate), T::nodeBytes());
    std::fflush(stdout);
}

}  // namespace

int main(int argc, char** argv) {
    const std::string dir = argc > 1 ? argv[1] : "data";
    std::printf("redoslijed,struktura,n,umetanje_ms,azuriranje_ms,topn_ms,visina,"
                "visina_poslije,rotacije_umetanje,rotacije_azuriranje,bajtova_po_cvoru\n");
    for (int n : {1000, 10000, 50000, 100000}) {
        const std::vector<int> scores = load(dir + "/takmicari_" + std::to_string(n) + ".csv");
        std::vector<ScoreKey> input;
        for (std::size_t i = 0; i < scores.size(); ++i)
            input.push_back(ScoreKey{scores[i], static_cast<int>(i + 1)});

        std::mt19937 rng(7);
        std::vector<Update> updates;
        for (int i = 0; i < UPDATES; ++i) {
            int id = 1 + static_cast<int>(rng() % scores.size());
            int score = static_cast<int>(rng() % 10001);
            updates.push_back(Update{id, score});
        }

        for (const char* order : {"nasumicno", "rastuce"}) {
            const bool sorted = std::string(order) == "rastuce";
            if (sorted) std::sort(input.begin(), input.end());
            std::vector<ScoreKey> expected;
            measure<RBTree<ScoreKey>>("RB join", order, input, scores, updates, REPEATS, expected);
            measure<StdSet>("std::set", order, input, scores, updates, REPEATS, expected);
            measure<SearchTree<ScoreKey, true>>("AVL", order, input, scores, updates, REPEATS, expected);
            // izrodjeni BST je O(n^2) za izgradnju, pa se mjeri samo jednom
            measure<SearchTree<ScoreKey, false>>("BST", order, input, scores, updates,
                                                 sorted ? 1 : REPEATS, expected);
            measure<SortedVector<ScoreKey>>("Sortirani niz", order, input, scores, updates, REPEATS, expected);
        }
    }
}
