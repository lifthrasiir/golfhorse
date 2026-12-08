// Ultra-fast 7-thread screen (with l0/l1 lookup tables!) of 0B and -1B formula variants on sa21_final.json
#include "../m/core.h"

static double retune_fast(State& st, const vector<shared_ptr<Cnt>>& Cs) {
    int n = (int)st.codes.size();
    vector<int> vz; for (int z = 0; z < 128; z++) if (!bad_char(z)) vz.push_back(z);
    // Compute current ly vectors using fast l0/l1 lookup tables
    auto make_ly = [&](int j, int z, const MP& m) {
        double I = I_of(m, z), a1 = A1_of(m, z), a0 = A0_of(m, j, z);
        double l0[256], l1[256];
        for (int a = 0; a < 256; a++) { l0[a] = log(a * I + a0); l1[a] = log(a + a1); }
        vector<float> v(N_DEC);
        const auto& c0 = Cs[j]->n0; const auto& c1 = Cs[j]->n1;
        for (int i = 0; i < N_DEC; i++) {
            uint32_t a = c0[i], b = c1[i];
            v[i] = (float)((a < 256 ? l0[a] : log(a * I + a0)) - (b < 256 ? l1[b] : log(b + a1)));
        }
        return v;
    };
    // First remap each Z[j] to closest (I, a1) under new formula
    vector<vector<float>> lys(n);
    run_par(n, [&](int j) { lys[j] = make_ly(j, st.Z[j], st.m); });
    auto eval_cur = [&](const MP& m) {
        vector<const float*> L(n); for (int j = 0; j < n; j++) L[j] = lys[j].data();
        return eval_ly(L, m);
    };
    double cur = eval_cur(st.m);
    // 1. Coarse Z scan for every j (all 124 valid Z in parallel!)
    for (int j = 0; j < n; j++) {
        vector<double> sc(vz.size());
        run_par((int)vz.size(), [&](int k) {
            auto v = make_ly(j, vz[k], st.m);
            vector<const float*> L(n); for (int u = 0; u < n; u++) L[u] = (u == j) ? v.data() : lys[u].data();
            sc[k] = eval_ly(L, st.m);
        });
        int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
        if (sc[b] < cur - 0.003) { st.Z[j] = vz[b]; lys[j] = make_ly(j, st.Z[j], st.m); cur = sc[b]; }
    }
    // 2. w0d scan
    for (double w : {150.0, 175.0, 200.0, 215.0, 225.0, 235.0, 245.0, 260.0, 280.0, 310.0, 360.0}) {
        MP m2 = st.m; m2.w0d = w;
        double v = eval_cur(m2);
        if (v < cur - 0.003) { st.m.w0d = w; cur = v; }
    }
    // 3. Up to 4 order swaps
    for (int step = 0; step < 4; step++) {
        vector<pair<int,int>> ops;
        for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) ops.push_back({a, b});
        vector<double> sc(ops.size());
        run_par((int)ops.size(), [&](int k) {
            vector<const float*> L(n); for (int u = 0; u < n; u++) L[u] = lys[u].data();
            swap(L[ops[k].first], L[ops[k].second]);
            sc[k] = eval_ly(L, st.m);
        });
        int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
        if (sc[b] < cur - 0.005) {
            swap(st.codes[ops[b].first], st.codes[ops[b].second]);
            swap(st.Z[ops[b].first], st.Z[ops[b].second]);
            swap(lys[ops[b].first], lys[ops[b].second]);
            cur = sc[b];
        } else break;
    }
    return cur;
}

int main() {
    NTH = 7;
    load_words(); string Y; State st0 = load_state("wordle/exp/o/sa21_final.json", Y); build_decisions(Y);
    vector<shared_ptr<Cnt>> Cs; for (int c : st0.codes) Cs.push_back(CACHE.get_cnt(c));
    double base = eval_state(st0);
    printf("BASE sa21_final: data=%.4f tp=%d obj=%.4f\n\n", base, st0.tp(), base + st0.tp()); fflush(stdout);

    struct Test { string name; int dcode; function<void(MP&)> mod; };
    vector<Test> tests = {
        {"eps=.01 (-1B code)", -1, [](MP& m){ m.eps = 0.01; }},
        {"2**(2-z%8) [ib=2, 0B]", 0, [](MP& m){ m.ib = 2; }},
        {"2**(2-z%9) [ib=2,imod=9, 0B]", 0, [](MP& m){ m.ib = 2; m.imod = 9; }},
        {"2**(1-z%9) [ib=1,imod=9, 0B]", 0, [](MP& m){ m.ib = 1; m.imod = 9; }},
        {"2**(1-z%7) [ib=1,imod=7, 0B]", 0, [](MP& m){ m.ib = 1; m.imod = 7; }},
        {"2**(2-z%7) [ib=2,imod=7, 0B]", 0, [](MP& m){ m.ib = 2; m.imod = 7; }},
        {"2**(3-z%9) [ib=3,imod=9, 0B]", 0, [](MP& m){ m.ib = 3; m.imod = 9; }},
        {"a0=.1 (0B)", 0, [](MP& m){ m.a0 = 0.1; }},
        {"a0=.3 (0B)", 0, [](MP& m){ m.a0 = 0.3; }},
        {"a0=.15 (+1B)", 1, [](MP& m){ m.a0 = 0.15; }},
        {".8**z*B (0B)", 0, [](MP& m){ m.a1b = 0.8; }},
    };
    for (auto& t : tests) {
        State s = st0; t.mod(s.m);
        double v = retune_fast(s, Cs);
        printf("  %-32s data=%.4f (%+.3f) code=%+d -> NET=%+.3f (w0d=%.0f)\n",
               t.name.c_str(), v, v - base, t.dcode, (v - base) + t.dcode, s.m.w0d);
        fflush(stdout);
    }
}
