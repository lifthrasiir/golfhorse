clang++ -Ofast -march=native -std=c++17 -o $1 $1.cpp 2>&1 | grep error
