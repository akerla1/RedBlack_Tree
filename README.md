# Red-Black stablo za rang-listu

    cmake -S . -B build
    cmake --build build
    ctest --test-dir build -C Debug --output-on-failure

Programi `demo` i `bench` su u folderu `build` (Visual Studio: `build/Debug`).
Sanitizeri (GCC/Clang): dodati `-DSANITIZE=ON` u prvu komandu.

## Mjerenja

Iz korijena projekta:

    python data/generisi.py
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release
    ./build/bench data > results/rezultati.csv
    python results/grafikoni.py

Visual Studio: `.\build\Release\bench.exe data > results\rezultati.csv`.
Za grafikone je potreban Matplotlib (`pip install matplotlib`).
Mjerenje s n = 100.000 traje oko minutu (izrođeni BST).
