#!/bin/sh
# Rebuilds ../entry.js from scratch (~50 s on 10 M4 cores; seed 6 of the 1M beam gives 466).
set -e
cd "$(dirname "$0")"
c++ -O3 -mcpu=native -std=c++17 -o enc enc.cpp
node gentest.js | ./enc --selftest
mkdir -p out
F="--hash 0 --k 0 --dig 12 --r 1 --h 1 --t 1 --init 1"
./enc --beam 1048576 --threads 10 --seed 6 $F --out out/entry.bin
node mk2.js out/entry.bin ../entry.js $F
