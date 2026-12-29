#include <iostream>
#include "leaderboard.hpp"

void print(const Leaderboard& b) {
    std::size_t place = 1;
    for (const auto& e : b.top(10))
        std::cout << place++ << ". " << e.name << " (" << e.score << ")\n";
}

int main() {
    Leaderboard b;
    b.add(1, "Amar", 120);
    b.add(2, "Lejla", 150);
    b.add(3, "Tarik", 90);
    b.add(4, "Nejra", 150);
    b.add(5, "Dino", 70);
    std::cout << "Prije izmjena:\n";
    print(b);

    b.update(3, 200);
    b.remove(2);
    std::cout << "\nPoslije izmjena:\n";
    print(b);
    Leaderboard::Entry e;
    if (b.best(e)) std::cout << "\nNajbolji: " << e.name;
    if (b.worst(e)) std::cout << "\nNajlosiji: " << e.name;
    std::cout << "\nAmar je na mjestu " << b.rank(1) << '\n';
}
