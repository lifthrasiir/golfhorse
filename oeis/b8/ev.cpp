// usage: ev prog.js [key=val ...]   keys: ctx=e,s1,... lr= alpha= ini= wa= wm= lm= exact=1 B=142
// prints ideal size in base-B bytes (default 142) and base-141.
#include "cm.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <chrono>
#include <iostream>

static string rd(const char* f) { ifstream i(f); stringstream s; s << i.rdbuf(); return s.str(); }
int main(int argc, char** argv) {
    string P = rd(argv[1]);
    Model m;
    for (int i = 2; i < argc; i++) setkv(m.cfg, argv[i]);
    auto t0 = chrono::steady_clock::now();
    double bits = m.run(P);
    double ms = chrono::duration<double, milli>(chrono::steady_clock::now() - t0).count();
    printf("%.3f %.3f  (%.0f ms) ct=%u wt=%u\n", bits / log2(142.0), bits / log2(141.0), ms, m.ct->n, m.wt->n);
}
