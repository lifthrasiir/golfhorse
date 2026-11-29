#!/bin/sh
# Rebuilds ../entry.js from scratch (~15 s on 10 M4 cores; 1M/4M beams give the same 467).
set -e
cd "$(dirname "$0")"
c++ -O3 -mcpu=native -std=c++17 -o enc enc.cpp
node gentest.js | ./enc --selftest
mkdir -p out
F="--hash 0 --k 0 --dig 10 --r 0 --h 0 --t 1 --init 1"
./enc --beam 262144 --threads 10 --keepmin $F --out out/entry.bin
node mk2.js out/entry.bin ../entry.js $F
