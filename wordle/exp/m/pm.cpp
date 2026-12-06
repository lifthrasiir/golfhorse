// Per-input init (WMUL) / rate (LMUL) multiplier screen: coordinate descent over levels. usage: pm in.json [W|L] levels...
#include "core.h"
int main(int argc, char** argv) {
    NTH = getenv("NTH") ? atoi(getenv("NTH")) : 2;
    parse_sets(); init_posord(); load_words(); string Y; State st = load_state(argv[1], Y); build_decisions(Y);
    bool W = argv[2][0] == 'W'; vector<double> lv; for (int a = 3; a < argc; a++) lv.push_back(atof(argv[a]));
    double* M = W ? WMUL : LMUL;
    auto lys = get_lys(st); vector<const float*> L; for (auto& p : lys) L.push_back(p->data()); ZCUR = &st.Z; CCUR = &st.codes;
    double cur = eval_ly(L, st.m); printf("START %.4f\n", cur);
    int n = st.codes.size();
    for (int pass = 0; pass < 3; pass++) { bool imp = false;
        for (int j = 0; j < n; j++) {
            double best = cur, bv = M[j], old = M[j];
            for (double v : lv) { if (v == old) continue; M[j] = v; double d = eval_ly(L, st.m); if (d < best - 0.01) { best = d; bv = v; } }
            M[j] = bv; if (bv != old) { cur = best; imp = true; printf("  j=%d -> %g  %.4f\n", j, bv, cur); fflush(stdout); }
        }
        if (!imp) break; }
    printf("END %.4f :", cur); for (int j = 0; j < n; j++) printf(" %g", M[j]); printf("\n");
}
