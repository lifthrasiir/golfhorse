// Find a cheap anchor state near HEAD3 target v = 0.391947 at w0d ~ 240 using greedy swaps & Z steps!
#include "../m/core.h"

static double trace_v0(const State& s, int Nlim = 150) {
    int n = (int)s.codes.size(); const MP& m = s.m;
    vector<shared_ptr<Cnt>> C; for (int c : s.codes) C.push_back(CACHE.get_cnt(c));
    double I[64], A1[64], A0[64];
    for (int j = 0; j < n; j++) { I[j] = I_of(m, s.Z[j]); A1[j] = A1_of(m, s.Z[j]); A0[j] = A0_of(m, j, s.Z[j]); }
    double W[10][64]; bool init[10] = {};
    double lo = 0, wd = 1, r[64];
    for (int i = 0; i < Nlim; i++) {
        const Dec& d = D[i]; double* w = W[d.sk];
        if (!init[d.sk]) { init[d.sk] = true; for (int j = 0; j < n; j++) w[j] = j / m.w0d; }
        double t = 1;
        for (int j = 0; j < n; j++) { r[j] = (C[j]->n0[i] * I[j] + A0[j]) / (C[j]->n1[i] + A1[j]); t *= pow(r[j], w[j]); }
        ++t; double p = 1 / t;
        if (d.b) wd *= p; else { lo += wd * p; wd *= 1 - p; }
        for (int j = 0; j < n; j++) w[j] -= (d.b - 1 / t) * (pow(r[j], m.eps) - 1) / (m.lrc + j);
    }
    return lo;
}

int main(int argc, char** argv) {
    NTH = 2; load_words();
    string Y; State st = load_state(argv[1], Y); build_decisions(Y);
    double target = 56.0/144 + 63.0/(144.0*144) + 58.0/(144.0*144*144);
    double base = eval_state(st);
    double v0 = trace_v0(st);
    printf("BASE obj=%.4f (data=%.4f tp=%d) v0=%.6f target=%.6f diff=%+.6f\n",
           base + st.tp(), base, st.tp(), v0, target, v0 - target);

    // Greedy penalized descent toward target: minimize cost + lam * |v - target|
    State cur = st; double cur_d = base, cur_v = v0;
    int n = (int)st.codes.size();
    for (int step = 0; step < 5; step++) {
        if (fabs(cur_v - target) < 0.002) break;
        struct Mv { int t, a, b; double cost, v; };
        vector<Mv> mvs;
        for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) mvs.push_back({0, a, b, 0, 0});
        for (int j = 0; j < n; j++) for (int dz : {-3,-2,-1,1,2,3}) {
            int nz = cur.Z[j] + dz; if (nz >= 0 && nz < 128 && !bad_char(nz)) mvs.push_back({1, j, nz, 0, 0});
        }
        run_par((int)mvs.size(), [&](int k) {
            State s = cur;
            if (mvs[k].t == 0) { swap(s.codes[mvs[k].a], s.codes[mvs[k].b]); swap(s.Z[mvs[k].a], s.Z[mvs[k].b]); }
            else s.Z[mvs[k].a] = mvs[k].b;
            mvs[k].v = trace_v0(s, 150);
            mvs[k].cost = eval_state(s, false) - base;
        });
        // Pick move with best cost-per-progress toward target
        int best = -1; double best_score = 1e18;
        for (int k = 0; k < (int)mvs.size(); k++) {
            double prog = fabs(cur_v - target) - fabs(mvs[k].v - target);
            if (prog < 0.002) continue;
            double sc = (mvs[k].cost - (cur_d - base)) / prog;
            if (sc < best_score) { best_score = sc; best = k; }
        }
        if (best < 0) break;
        auto& m = mvs[best];
        if (m.t == 0) { swap(cur.codes[m.a], cur.codes[m.b]); swap(cur.Z[m.a], cur.Z[m.b]); }
        else cur.Z[m.a] = m.b;
        cur_d = base + m.cost; cur_v = m.v;
        printf("  step %d (%s %d,%d): data=%.4f (%+.4f) v0=%.6f (diff=%+.6f)\n",
               step+1, m.t==0?"SW":"Z", m.a, m.b, cur_d, m.cost, cur_v, cur_v - target);
        fflush(stdout);
    }
    save_state(argv[2], cur, cur_d);
}
