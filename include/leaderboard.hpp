#pragma once
#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>
#include "rbtree.hpp"

struct ScoreKey {
    int score;
    int id;
    // "Veci" kljuc je bolje plasiran: vise bodova, a kod istih bodova manji ID.
    bool operator<(const ScoreKey& o) const {
        return score != o.score ? score < o.score : id > o.id;
    }
};

class Leaderboard {
public:
    struct Entry { int id; std::string name; int score; };

    std::size_t size() const { return tree_.size(); }

    // false ako ID vec postoji
    bool add(int id, const std::string& name, int score) {
        if (!players_.emplace(id, Player{name, score}).second) return false;
        tree_.insert(ScoreKey{score, id});
        return true;
    }

    // Postavlja novi ukupan broj bodova; false ako ID ne postoji
    bool update(int id, int score) {
        auto it = players_.find(id);
        if (it == players_.end()) return false;
        tree_.erase(ScoreKey{it->second.score, id});
        it->second.score = score;
        tree_.insert(ScoreKey{score, id});
        return true;
    }

    bool remove(int id) {
        auto it = players_.find(id);
        if (it == players_.end()) return false;
        tree_.erase(ScoreKey{it->second.score, id});
        players_.erase(it);
        return true;
    }

    // Prvih n takmicara, od prvog mjesta nanize
    std::vector<Entry> top(std::size_t n) const {
        std::vector<Entry> out;
        for (const ScoreKey& k : tree_.largest(n))
            out.push_back(Entry{k.id, players_.at(k.id).name, k.score});
        return out;
    }

    // Najbolji i najlosiji takmicar; false ako je lista prazna
    bool best(Entry& out) const {
        std::vector<Entry> t = top(1);
        if (t.empty()) return false;
        out = t[0];
        return true;
    }

    bool worst(Entry& out) const {
        const ScoreKey* k = tree_.smallest();
        if (!k) return false;
        out = Entry{k->id, players_.at(k->id).name, k->score};
        return true;
    }

    // Mjesto od 1; 0 ako ID ne postoji
    std::size_t rank(int id) const {
        auto it = players_.find(id);
        if (it == players_.end()) return 0;
        return 1 + tree_.countGreater(ScoreKey{it->second.score, id});
    }

private:
    struct Player { std::string name; int score; };
    std::unordered_map<int, Player> players_;
    RBTree<ScoreKey> tree_;
};
