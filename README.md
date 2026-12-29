# Red-Black stablo za rang-listu

    cmake -S . -B build
    cmake --build build
    ctest --test-dir build -C Debug --output-on-failure

Programi `demo` i `bench` su u folderu `build` (Visual Studio: `build/Debug`).
Sanitizeri (GCC/Clang): dodati `-DSANITIZE=ON` u prvu komandu.
