// Base-B lottery: for each lr in a list, trace prog and try every threshold; print hits.
// usage: lot prog.js B lr1,lr2,... [cfg...]
#include "cm.h"
#include <fstream>
#include <sstream>
#include <thread>
static string rd(const char* f) { ifstream i(f); stringstream s; s << i.rdbuf(); return s.str(); }
int main(int argc, char** argv) {
    string P = rd(argv[1]); int B = atoi(argv[2]);
    vector<double> lrs; { stringstream ss(argv[3]); string t; while (getline(ss, t, ',')) lrs.push_back(stod(t)); }
    vector<double> ths;
    for (int e = 5; e <= 7; e++) for (int m = 1; m <= 9; m++) if (m * pow(10, e) <= 1.5e7) ths.push_back(m * pow(10, e));
    int nt = getenv("NT") ? atoi(getenv("NT")) : 2;
    vector<thread> T;
    for (int tid = 0; tid < nt; tid++) T.emplace_back([&, tid] {
        Model m; for (int i = 4; i < argc; i++) setkv(m.cfg, argv[i]);
        vector<uint8_t> bits; vector<double> Q;
        for (size_t k = tid; k < lrs.size(); k += nt) {
            m.cfg.lr = lrs[k];
            double id = m.run(P, &bits, &Q) / log2((double)B);
            int hits = 0;
            for (int rx = 0; rx < 2; rx++) for (double th : ths) {
                int nb = try_encode(bits, Q, th, B, 5, rx);
                if (nb > 0) { printf("HIT lr=%g th=%g ideal=%.2f payload=%d r=%s\n", lrs[k], th, id, nb, rx ? "^1" : "|1"); fflush(stdout); hits++; }
            }
            fprintf(stderr, "lr=%g ideal=%.2f hits=%d\n", lrs[k], id, hits);
        }
    });
    for (auto& t : T) t.join();
}
