#pragma once
// Strukture za poredjenje s RBTree. Sve imaju isti interfejs:
// insert, erase, largest, height, rotations, nodeBytes.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

// Sortirani std::vector (rastuce): O(n) izmjena, O(N) top-N.
template <class Key>
class SortedVector {
public:
    bool insert(const Key& k) {
        auto it = std::lower_bound(v_.begin(), v_.end(), k);
        if (it != v_.end() && !(k < *it)) return false;
        v_.insert(it, k);
        return true;
    }
    bool erase(const Key& k) {
        auto it = std::lower_bound(v_.begin(), v_.end(), k);
        if (it == v_.end() || k < *it) return false;
        v_.erase(it);
        return true;
    }
    std::vector<Key> largest(std::size_t n) const {
        n = std::min(n, v_.size());
        return std::vector<Key>(v_.rbegin(), v_.rbegin() + static_cast<std::ptrdiff_t>(n));
    }
    int height() const { return 0; }
    std::uint64_t rotations() const { return 0; }
    static std::size_t nodeBytes() { return sizeof(Key); }

private:
    std::vector<Key> v_;
};

// Obicno (Balanced = false) ili AVL (Balanced = true) stablo.
// Cvorovi su u vektoru, 0 = NIL. Sve je iterativno, jer se obicni BST
// moze izroditi u listu visine n i rekurzija bi prepunila stek.
template <class Key, bool Balanced>
class SearchTree {
    using Index = std::uint32_t;
    struct Node {
        Key key{};
        Index left = 0, right = 0;
        std::int32_t h = 0;  // koristi ga samo AVL
    };

public:
    SearchTree() : nodes_(1) {}

    bool insert(const Key& k) {
        path_.clear();
        Index t = root_;
        bool toLeft = false;
        while (t) {
            if (k < nodes_[t].key) toLeft = true;
            else if (nodes_[t].key < k) toLeft = false;
            else return false;
            path_.push_back(t);
            t = toLeft ? nodes_[t].left : nodes_[t].right;
        }
        Index m = allocate(k);
        if (path_.empty()) root_ = m;
        else if (toLeft) nodes_[path_.back()].left = m;
        else nodes_[path_.back()].right = m;
        rebalance();
        return true;
    }

    bool erase(const Key& k) {
        path_.clear();
        Index t = root_;
        while (t) {
            if (k < nodes_[t].key) { path_.push_back(t); t = nodes_[t].left; }
            else if (nodes_[t].key < k) { path_.push_back(t); t = nodes_[t].right; }
            else break;
        }
        if (!t) return false;
        if (nodes_[t].left && nodes_[t].right) {  // zamjena sa sljedbenikom
            path_.push_back(t);
            Index s = nodes_[t].right;
            while (nodes_[s].left) { path_.push_back(s); s = nodes_[s].left; }
            nodes_[t].key = nodes_[s].key;
            t = s;
        }
        Index child = nodes_[t].left ? nodes_[t].left : nodes_[t].right;
        replace(path_.empty() ? 0 : path_.back(), t, child);
        free_.push_back(t);
        rebalance();
        return true;
    }

    std::vector<Key> largest(std::size_t n) const {
        std::vector<Key> out;
        std::vector<Index> stack;
        Index t = root_;
        while (out.size() < n && (t || !stack.empty())) {
            while (t) { stack.push_back(t); t = nodes_[t].right; }
            t = stack.back();
            stack.pop_back();
            out.push_back(nodes_[t].key);
            t = nodes_[t].left;
        }
        return out;
    }

    int height() const {
        int best = 0;
        std::vector<std::pair<Index, int>> stack;
        if (root_) stack.emplace_back(root_, 1);
        while (!stack.empty()) {
            std::pair<Index, int> p = stack.back();
            stack.pop_back();
            best = std::max(best, p.second);
            const Node& n = nodes_[p.first];
            if (n.left) stack.emplace_back(n.left, p.second + 1);
            if (n.right) stack.emplace_back(n.right, p.second + 1);
        }
        return best;
    }

    std::uint64_t rotations() const { return rotations_; }
    static std::size_t nodeBytes() { return sizeof(Node); }

private:
    std::vector<Node> nodes_;
    std::vector<Index> free_, path_;
    Index root_ = 0;
    std::uint64_t rotations_ = 0;

    Index allocate(const Key& k) {
        Index i;
        if (free_.empty()) {
            i = static_cast<Index>(nodes_.size());
            nodes_.push_back(Node());
        } else {
            i = free_.back();
            free_.pop_back();
        }
        nodes_[i] = Node();
        nodes_[i].key = k;
        nodes_[i].h = 1;
        return i;
    }

    void replace(Index parent, Index oldChild, Index newChild) {
        if (!parent) root_ = newChild;
        else if (nodes_[parent].left == oldChild) nodes_[parent].left = newChild;
        else nodes_[parent].right = newChild;
    }

    int h(Index t) const { return nodes_[t].h; }
    void pull(Index t) { nodes_[t].h = 1 + std::max(h(nodes_[t].left), h(nodes_[t].right)); }
    int balance(Index t) const { return h(nodes_[t].left) - h(nodes_[t].right); }

    Index rotateLeft(Index t) {
        Index r = nodes_[t].right;
        nodes_[t].right = nodes_[r].left;
        nodes_[r].left = t;
        pull(t);
        pull(r);
        ++rotations_;
        return r;
    }
    Index rotateRight(Index t) {
        Index l = nodes_[t].left;
        nodes_[t].left = nodes_[l].right;
        nodes_[l].right = t;
        pull(t);
        pull(l);
        ++rotations_;
        return l;
    }

    // AVL popravka od mjesta izmjene prema korijenu.
    void rebalance() {
        if (!Balanced) return;
        for (std::size_t i = path_.size(); i-- > 0;) {
            Index t = path_[i], top = t;
            pull(t);
            if (balance(t) > 1) {
                if (balance(nodes_[t].left) < 0) nodes_[t].left = rotateLeft(nodes_[t].left);
                top = rotateRight(t);
            } else if (balance(t) < -1) {
                if (balance(nodes_[t].right) > 0) nodes_[t].right = rotateRight(nodes_[t].right);
                top = rotateLeft(t);
            }
            if (top != t) replace(i ? path_[i - 1] : 0, t, top);
        }
    }
};
