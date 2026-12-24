// srv prog.js : reads lines "dec lr alpha ini wa wm lm ctx,ctx,..", prints the ideal payload in base-142 digits. Used by co.js.
#include <algorithm>
#include "cm.h"
#include <fstream>
#include <iostream>
#include <sstream>
int main(int c, char** v) {
    ifstream f(v[1]); stringstream ss; ss << f.rdbuf(); string P = ss.str(), l; Model m;
    while (getline(cin, l)) { istringstream is(l); string x; auto& g = m.cfg; is >> g.dec >> g.lr >> g.alpha >> g.ini >> g.wa >> g.wm >> g.lm >> x; setkv(g, "ctx=" + x); printf("%.4f\n", m.run(P) / log2(142.0)); fflush(stdout); }
}
