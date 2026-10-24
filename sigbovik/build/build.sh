#!/bin/sh
# Rebuilds ../entry.js from scratch (~1 min on 10 cores; --beam 4194304 gives the same 468).
set -e
cd "$(dirname "$0")"
c++ -O3 -march=native -std=c++17 -o enc enc.cpp
node gentest.js | ./enc --selftest
mkdir -p out
F="--hash 13 --dig 9 --form 3 --init 2 --fwd"
./enc --beam 262144 --threads 10 $F --out out/entry.bin
node mk.js out/entry.bin ../entry.js $F
