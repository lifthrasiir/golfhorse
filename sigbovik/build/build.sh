#!/bin/sh
# Rebuilds ../entry.js from scratch (under a minute per core; --beam 1048576/4194304 give 469/468).
set -e
cd "$(dirname "$0")"
c++ -O3 -march=native -std=c++17 -o enc enc.cpp
node gentest.js | ./enc --selftest
mkdir -p out
F="--hash 13 --dig 9 --form 3 --init 2 --fwd"
./enc --beam 262144 --threads 10 $F --out out/entry.bin
node mk.js out/entry.bin ../entry.js $F
