#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

// Red-Black stablo zasnovano na join operaciji. Cvorovi su u vektoru, 0 = NIL.
// Od tipa Key trazi se samo operator<.
template <class Key>
class RBTree {
public:
    RBTree() : nodes_(1) {}

    std::size_t size() const { return nodes_[root_].size; }
    std::uint64_t rotations() const { return rotations_; }
    int height() const { return height(root_); }

    bool contains(const Key& k) const {
        Index t = root_;
        while (t) {
            if (k < nodes_[t].key) t = nodes_[t].left;
            else if (nodes_[t].key < k) t = nodes_[t].right;
            else return true;
        }
        return false;
    }

    bool insert(const Key& k) {
        if (contains(k)) return false;
        Index m = allocate(k);
        Parts p = split(root_, k);
        root_ = paint(join(p.left, m, p.right), false);
        return true;
    }

    bool erase(const Key& k) {
        if (!contains(k)) return false;
        Parts p = split(root_, k);
        free_.push_back(p.found);
        if (!p.left) {
            root_ = p.right;
        } else {
            Index last = 0;
            Index rest = splitLast(p.left, last);
            root_ = join(rest, last, p.right);
        }
        if (root_) paint(root_, false);
        return true;
    }

    // Broj kljuceva strogo vecih od k.
    std::size_t countGreater(const Key& k) const {
        std::size_t count = 0;
        Index t = root_;
        while (t) {
            const Node& n = nodes_[t];
            if (k < n.key) {
                count += 1 + nodes_[n.right].size;
                t = n.left;
            } else {
                t = n.right;
            }
        }
        return count;
    }

    // Do n najvecih kljuceva, od najveceg prema manjem.
    std::vector<Key> largest(std::size_t n) const {
        std::vector<Key> out;
        out.reserve(std::min(n, size()));
        collect(root_, n, out);
        return out;
    }

    // Najmanji kljuc; nullptr ako je stablo prazno.
    const Key* smallest() const {
        Index t = root_;
        if (!t) return nullptr;
        while (nodes_[t].left) t = nodes_[t].left;
        return &nodes_[t].key;
    }

    static std::size_t nodeBytes() { return sizeof(Node); }

    // Provjera boja, crnih visina, velicina i poretka (za testove).
    bool valid() const {
        if (nodes_[root_].red) return false;
        if (!validNode(root_)) return false;
        std::vector<Key> keys = largest(size());
        for (std::size_t i = 1; i < keys.size(); ++i)
            if (!(keys[i] < keys[i - 1])) return false;
        return keys.size() == size();
    }

private:
    using Index = std::uint32_t;
    struct Node {
        Key key{};
        Index left = 0, right = 0;
        std::uint32_t size = 0;
        bool red = false;
        std::uint8_t bh = 0;  // crna visina, ukljucujuci sam cvor
    };
    struct Parts { Index left, found, right; };

    std::vector<Node> nodes_;
    std::vector<Index> free_;
    Index root_ = 0;
    std::uint64_t rotations_ = 0;

    bool red(Index t) const { return nodes_[t].red; }
    int bh(Index t) const { return nodes_[t].bh; }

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
        return i;
    }

    // Ponovo racuna velicinu i crnu visinu cvora iz djece.
    Index pull(Index t) {
        Node& n = nodes_[t];
        n.size = 1 + nodes_[n.left].size + nodes_[n.right].size;
        n.bh = static_cast<std::uint8_t>(nodes_[n.left].bh + (n.red ? 0 : 1));
        return t;
    }

    Index paint(Index t, bool isRed) {
        if (!t) return t;  // NIL je uvijek crn
        nodes_[t].red = isRed;
        return pull(t);
    }

    Index make(Index l, Index m, Index r, bool isRed) {
        nodes_[m].left = l;
        nodes_[m].right = r;
        return paint(m, isRed);
    }

    Index rotateLeft(Index t) {
        Index r = nodes_[t].right;
        nodes_[t].right = nodes_[r].left;
        nodes_[r].left = pull(t);
        ++rotations_;
        return pull(r);
    }

    Index rotateRight(Index t) {
        Index l = nodes_[t].left;
        nodes_[t].left = nodes_[l].right;
        nodes_[l].right = pull(t);
        ++rotations_;
        return pull(l);
    }

    Index joinRight(Index l, Index m, Index r) {
        if (!red(l) && bh(l) == bh(r)) return make(l, m, r, true);
        nodes_[l].right = joinRight(nodes_[l].right, m, r);
        pull(l);
        Index c = nodes_[l].right;
        if (!red(l) && red(c) && red(nodes_[c].right)) {
            paint(nodes_[c].right, false);
            pull(c);
            return rotateLeft(l);
        }
        return l;
    }

    Index joinLeft(Index l, Index m, Index r) {
        if (!red(r) && bh(l) == bh(r)) return make(l, m, r, true);
        nodes_[r].left = joinLeft(l, m, nodes_[r].left);
        pull(r);
        Index c = nodes_[r].left;
        if (!red(r) && red(c) && red(nodes_[c].left)) {
            paint(nodes_[c].left, false);
            pull(c);
            return rotateRight(r);
        }
        return r;
    }

    // Svi kljucevi u l < kljuc od m < svi kljucevi u r.
    Index join(Index l, Index m, Index r) {
        paint(l, false);
        paint(r, false);
        if (bh(l) > bh(r)) {
            Index t = joinRight(l, m, r);
            if (red(t) && red(nodes_[t].right)) paint(t, false);
            return t;
        }
        if (bh(r) > bh(l)) {
            Index t = joinLeft(l, m, r);
            if (red(t) && red(nodes_[t].left)) paint(t, false);
            return t;
        }
        return make(l, m, r, true);
    }

    Parts split(Index t, const Key& k) {
        if (!t) return Parts{0, 0, 0};
        Index l = nodes_[t].left, r = nodes_[t].right;
        if (k < nodes_[t].key) {
            Parts p = split(l, k);
            p.right = join(p.right, t, r);
            return p;
        }
        if (nodes_[t].key < k) {
            Parts p = split(r, k);
            p.left = join(l, t, p.left);
            return p;
        }
        return Parts{l, t, r};
    }

    // Izdvaja najveci cvor u 'last' i vraca ostatak stabla.
    Index splitLast(Index t, Index& last) {
        Index l = nodes_[t].left, r = nodes_[t].right;
        if (!r) {
            last = t;
            return l;
        }
        Index rest = splitLast(r, last);
        return join(l, t, rest);
    }

    void collect(Index t, std::size_t n, std::vector<Key>& out) const {
        if (!t || out.size() >= n) return;
        collect(nodes_[t].right, n, out);
        if (out.size() >= n) return;
        out.push_back(nodes_[t].key);
        collect(nodes_[t].left, n, out);
    }

    int height(Index t) const {
        return t ? 1 + std::max(height(nodes_[t].left), height(nodes_[t].right)) : 0;
    }

    bool validNode(Index t) const {
        if (!t) return true;
        const Node& n = nodes_[t];
        if (n.red && (red(n.left) || red(n.right))) return false;
        if (bh(n.left) != bh(n.right)) return false;
        if (n.bh != bh(n.left) + (n.red ? 0 : 1)) return false;
        if (n.size != 1 + nodes_[n.left].size + nodes_[n.right].size) return false;
        return validNode(n.left) && validNode(n.right);
    }
};
