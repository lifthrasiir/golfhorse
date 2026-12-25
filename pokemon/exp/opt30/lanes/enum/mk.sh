for x in ${*:-jo ev}; do clang++ -O3 -march=native -ffast-math -fno-finite-math-only -std=c++17 -o $x $x.cpp 2>&1 | grep error; done
