// usage: lc prog.js [cfg...]  -> per-line cost in bytes (base 142) and chars, sorted by position
#include "cm.h"
#include <fstream>
#include <sstream>
static string rd(const char* f) { ifstream i(f); stringstream s; s << i.rdbuf(); return s.str(); }
int main(int argc, char** argv) {
    string P = rd(argv[1]); Model m; for (int i = 2; i < argc; i++) setkv(m.cfg, argv[i]);
    vector<double> pc; double tot = m.run(P, nullptr, nullptr, &pc);
    size_t s = 0; int ln = 0;
    while (s < P.size()) {
        size_t e = P.find('\n', s); if (e == string::npos) e = P.size(); else e++;
        double c = 0; for (size_t i = s; i < e; i++) c += pc[i];
        printf("%4d %7.2f %4zu %5.2f  %.100s\n", ++ln, c / log2(142.0), e - s, c / (e - s), P.substr(s, min<size_t>(e - s - (P[e-1]=='\n'), 100)).c_str());
        s = e;
    }
    fprintf(stderr, "total %.3f\n", tot / log2(142.0));
}
