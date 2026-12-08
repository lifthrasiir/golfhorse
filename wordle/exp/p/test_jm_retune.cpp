// Fast 6-thread test: how much does w0 = (j - c) / w0d gain AFTER order + Z + eps retune on sa21?
#include "../m/core.h"

static double eval_w0(const vector<const float*>& L, const MP& m, double c_shift, double w0d) {
    int n = (int)L.size();
    double W[10][64];
    for (int s = 0; s < 10; s++) for (int j = 0; j < n; j++) W[s][j] = (j - c_shift) / w0d;
    double nats = 0, ly[64];
    const double e = m.eps, e2 = e*e/2, e3 = e*e*e/6, e4 = e2*e2/6, e5 = e4*e/5;
    double ilr[64]; for (int j = 0; j < n; j++) ilr[j] = 1.0 / (m.lrc + j);
    for (int i = 0; i < N_DEC; i++) {
        const Dec& d = D[i]; double* w = W[d.sk]; double lt = 0;
        for (int j = 0; j < n; j++) { ly[j] = L[j][i]; lt += w[j] * ly[j]; }
        double p = 1.0 / (1.0 + exp(lt));
        nats -= d.b ? log(p) : log1p(-p);
        double er = d.b ? 1.0 - p : -p;
        for (int j = 0; j < n; j++) {
            double x = ly[j];
            w[j] -= er * x * (e + x * (e2 + x * (e3 + x * (e4 + x * e5)))) * ilr[j];
        }
    }
    return nats * INV_LN2 * INV_LOG2_144;
}

int main() {
    NTH = 6;
    load_words(); string Y; State st0 = load_state("wordle/exp/p/sa21_snap.json", Y); build_decisions(Y);
    double base = eval_state(st0);
    printf("BASE sa21: data=%.4f tp=%d obj=%.4f\n", base, st0.tp(), base + st0.tp()); fflush(stdout);

    struct Cfg { string name; double c, w0d; int extra_code; };
    vector<Cfg> cfgs = {
        {"(j-8)/B", 8.0, 144.0, 2},
        {"(j-7)/B", 7.0, 144.0, 2},
        {"j/B-.055", 0.055 * 144.0, 144.0, 3},
        {"(j-7)/160", 7.0, 160.0, 4},
        {"(j-6)/99", 6.0, 99.0, 3},
    };
    vector<int> vz; for (int z = 0; z < 128; z++) if (!bad_char(z)) vz.push_back(z);
    for (auto& cfg : cfgs) {
        State st = st0;
        int n = (int)st.codes.size();
        auto eval_s = [&](const State& s) {
            auto lys = get_lys(s);
            vector<const float*> L; for (auto& p : lys) L.push_back(p->data());
            return eval_w0(L, s.m, cfg.c, cfg.w0d);
        };
        double cur = eval_s(st);
        printf("\n=== %s (+%dB code) start=%.4f (%+.3f) ===\n", cfg.name.c_str(), cfg.extra_code, cur, cur - base);
        fflush(stdout);
        // Order swaps + moves (up to 6 steps)
        for (int step = 0; step < 6; step++) {
            struct Om { int type, a, b; };
            vector<Om> ops;
            for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) ops.push_back({0, a, b});
            for (int a = 0; a < n; a++) for (int b = 0; b < n; b++) if (abs(a - b) > 1) ops.push_back({1, a, b});
            auto lys = get_lys(st);
            vector<double> sc(ops.size());
            run_par((int)ops.size(), [&](int k) {
                vector<const float*> L; for (auto& p : lys) L.push_back(p->data());
                auto op = ops[k];
                if (op.type == 0) swap(L[op.a], L[op.b]);
                else { const float* x = L[op.a]; L.erase(L.begin() + op.a); L.insert(L.begin() + op.b, x); }
                sc[k] = eval_w0(L, st.m, cfg.c, cfg.w0d);
            });
            int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[b] < cur - 0.015) {
                auto op = ops[b];
                if (op.type == 0) { swap(st.codes[op.a], st.codes[op.b]); swap(st.Z[op.a], st.Z[op.b]); }
                else { int cc = st.codes[op.a], zz = st.Z[op.a]; st.codes.erase(st.codes.begin()+op.a); st.Z.erase(st.Z.begin()+op.a); st.codes.insert(st.codes.begin()+op.b, cc); st.Z.insert(st.Z.begin()+op.b, zz); }
                cur = sc[b];
                printf("  ord step %d: %.4f (%+.3f)\n", step + 1, cur, cur - base); fflush(stdout);
            } else break;
        }
        // Z tune
        for (int j = 0; j < n; j++) {
            auto lys = get_lys(st);
            vector<double> sc(vz.size());
            run_par((int)vz.size(), [&](int k) {
                auto l = CACHE.get_ly(st.codes[j], vz[k], st.m.a0, st.m, false);
                vector<const float*> L; for (auto& p : lys) L.push_back(p->data()); L[j] = l->data();
                sc[k] = eval_w0(L, st.m, cfg.c, cfg.w0d);
            });
            int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[b] < cur - 0.005) { st.Z[j] = vz[b]; cur = sc[b]; }
        }
        // eps tune
        auto lys = get_lys(st); vector<const float*> L; for (auto& p : lys) L.push_back(p->data());
        for (double ep : {0.010, 0.011, 0.012, 0.013, 0.014, 0.015, 0.016, 0.017}) {
            MP m2 = st.m; m2.eps = ep;
            double v = eval_w0(L, m2, cfg.c, cfg.w0d);
            if (v < cur - 0.005) { cur = v; st.m.eps = ep; }
        }
        printf("  FINAL %s: data=%.4f (%+.3f) NET=%+.3f (eps=%.3f)\n",
               cfg.name.c_str(), cur, cur - base, cur - base + cfg.extra_code, st.m.eps);
        fflush(stdout);
    }
}
