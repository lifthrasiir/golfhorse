// Test a0 = 1 (+1 instead of +.2, SAVING -1 FULL BYTE OF CODE!) with ib = 1, 2, 3, 4!
#include "../m/core.h"

int main() {
    NTH = 10;
    load_words(); string Y; State st0 = load_state("wordle/exp/o/sa21_final.json", Y); build_decisions(Y);
    double base = eval_state(st0);
    printf("BASE sa21_final (+ .2, ib=1): data=%.4f tp=%d obj=%.4f\n\n", base, st0.tp(), base + st0.tp());
    vector<shared_ptr<Cnt>> Cs; for (int c : st0.codes) Cs.push_back(CACHE.get_cnt(c));
    int n = (int)st0.codes.size();
    vector<int> vz; for (int z = 0; z < 128; z++) if (!bad_char(z)) vz.push_back(z);

    for (double ib : {1.0, 2.0, 3.0, 4.0}) {
        // Test raw (same Z, just a0=1 and ib) + w0d + eps + Z-tune + order-tune!
        State s = st0; s.m.a0 = 1.0; s.m.ib = ib;
        double v_raw = eval_state(s, false);
        // Fast w0d + eps scan
        double best = v_raw;
        for (double ep : {0.012, 0.013, 0.014, 0.015, 0.016}) {
            for (double w0d : {144.0, 180.0, 210.0, 235.0, 270.0, 320.0, 400.0, 500.0, 700.0, 999.0}) {
                State t = s; t.m.eps = ep; t.m.w0d = w0d;
                double v = eval_state(t, false);
                if (v < best) { best = v; s = t; }
            }
        }
        printf("  +1, 2**(%.0f-q%%8) [-1B code]: raw=%.4f -> param-tuned=%.4f (%+.3f, w0d=%.0f, eps=%.3f) NET=%+.3f\n",
               ib, v_raw, best, best - base, s.m.w0d, s.m.eps, (best - base) - 1.0);
        fflush(stdout);
        // Quick 1-pass Z-tune + 6 order swaps!
        auto make_ly = [&](int j, int z, const MP& m) {
            double I = I_of(m, z), a1 = A1_of(m, z), a0 = m.a0;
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
        vector<vector<float>> lys(n);
        run_par(n, [&](int j) { lys[j] = make_ly(j, s.Z[j], s.m); });
        double cur = best;
        for (int j = 0; j < n; j++) {
            vector<double> sc(vz.size());
            run_par((int)vz.size(), [&](int k) {
                auto v = make_ly(j, vz[k], s.m);
                vector<const float*> L(n); for (int u = 0; u < n; u++) L[u] = (u == j) ? v.data() : lys[u].data();
                sc[k] = eval_ly(L, s.m);
            });
            int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[b] < cur - 0.003) { s.Z[j] = vz[b]; lys[j] = make_ly(j, s.Z[j], s.m); cur = sc[b]; }
        }
        for (int step = 0; step < 6; step++) {
            vector<pair<int,int>> ops;
            for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) ops.push_back({a, b});
            vector<double> sc(ops.size());
            run_par((int)ops.size(), [&](int k) {
                vector<const float*> L(n); for (int u = 0; u < n; u++) L[u] = lys[u].data();
                swap(L[ops[k].first], L[ops[k].second]);
                sc[k] = eval_ly(L, s.m);
            });
            int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[b] < cur - 0.005) {
                swap(s.codes[ops[b].first], s.codes[ops[b].second]);
                swap(s.Z[ops[b].first], s.Z[ops[b].second]);
                swap(lys[ops[b].first], lys[ops[b].second]);
                cur = sc[b];
            } else break;
        }
        printf("    after Z+ord tune: data=%.4f (%+.3f) -> NET=%+.3f\n", cur, cur - base, (cur - base) - 1.0);
        fflush(stdout);
    }
}
