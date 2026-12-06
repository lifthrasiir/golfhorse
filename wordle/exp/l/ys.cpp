// Sibling-order (Y) search: steepest descent over letter swaps (state codes/Z/params kept).
// usage: ys in.json out.json [steps]   (each candidate rebuilds the decisions and all columns)
#include "core.h"
int main(int argc, char** argv) {
    if (getenv("NTH")) NTH = atoi(getenv("NTH"));
    load_words(); string Y; State st = load_state(argv[1], Y);
    int steps = argc > 3 ? atoi(argv[3]) : 3;
    if (getenv("K")) st.m.K = atof(getenv("K"));
    // decisions are global: evaluate candidates sequentially, parallel inside? simpler: one thread per candidate needs own D.
    // Here: sequential candidates, columns built in parallel.
    auto evalY = [&](const string& y) {
        build_decisions(y);
        CACHE.cnt.clear(); CACHE.cnt_lru.clear(); CACHE.ly.clear(); CACHE.ly_lru.clear();
        vector<shared_ptr<vector<float>>> v(st.codes.size());
        run_par((int)st.codes.size(), [&](int j) { v[j] = CACHE.get_ly(st.codes[j], st.Z[j], A0_of(st.m, j, st.Z[j]), st.m, false); });
        vector<const float*> L; for (auto& p : v) L.push_back(p->data());
        return eval_ly(L, st.m);
    };
    double cur = evalY(Y);
    printf("start %s %.4f\n", Y.c_str(), cur); fflush(stdout);
    for (int s = 0; s < steps; s++) {
        string best = Y; double bv = cur;
        for (int a = 0; a < 26; a++) for (int b = a + 1; b < 26; b++) {
            if (getenv("ADJ") && b > a + 3) continue;
            string y = Y; swap(y[a], y[b]);
            double v = evalY(y);
            if (v < bv) { bv = v; best = y; printf("  cand %s %.4f\n", y.c_str(), v); fflush(stdout); }
        }
        if (bv < cur - 0.01) { Y = best; cur = bv; printf("step %d %s %.4f\n", s, Y.c_str(), cur); fflush(stdout); build_decisions(Y); save_state(argv[2], st, cur); }
        else break;
    }
}
