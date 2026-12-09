// Feature screen for element 8: from a state, greedy passes over contexts setting digit 8 to 0/1/2 (with a Z rescan
// on that context); the FEAT8 env picks the element. usage: fs in.json [passes]
#include "core.h"
int main(int argc, char** argv) {
    if (getenv("NTH")) NTH = atoi(getenv("NTH"));
    int passes = argc > 2 ? atoi(argv[2]) : 2; int FD = getenv("FD") ? atoi(getenv("FD")) : 8;
    parse_sets(); init_posord(); load_words(); string Y; State st = load_state(argv[1], Y); build_decisions(Y);
    double cur = eval_state(st); double obj = cur + st.tp();
    printf("START data %.4f obj %.4f\n", cur, obj); fflush(stdout);
    vector<int> zs; for (int z = 0; z < 128; z += 3) if (!bad_char(z)) zs.push_back(z);
    for (int p = 0; p < passes; p++) {
        bool imp = false;
        for (int j = 0; j < (int)st.codes.size(); j++) {
            int od = (st.codes[j] / POW3[FD]) % 3;
            struct R { double o; int code, z; }; vector<R> rs;
            for (int nd = 0; nd < 3; nd++) { if (nd == od) continue; int nc = st.codes[j] + (nd - od) * POW3[FD];
                bool dup = false; for (int c : st.codes) dup |= c == nc; if (dup || !valid_code(nc)) continue;
                for (int z : zs) rs.push_back({0, nc, z}); }
            run_par((int)rs.size(), [&](int k) { State s = st; s.codes[j] = rs[k].code; s.Z[j] = rs[k].z; rs[k].o = eval_state(s, false) + s.tp(); });
            int b = -1; for (int k = 0; k < (int)rs.size(); k++) if (rs[k].o < obj - 0.01 && (b < 0 || rs[k].o < rs[b].o)) b = k;
            if (b >= 0) { st.codes[j] = rs[b].code; st.Z[j] = rs[b].z; obj = rs[b].o; imp = true; printf("  j=%d code %d z %d obj %.4f\n", j, rs[b].code, rs[b].z, obj); fflush(stdout); }
        }
        if (!imp) break;
    }
    printf("END obj %.4f\n", obj);
    save_state(string(argv[1]) + ".fs" + (getenv("TAG") ? getenv("TAG") : "x") + ".json", st, obj - st.tp());
}
