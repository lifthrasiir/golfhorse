// Check exact survival (1 <= y < R across all 306,410 decisions) for every (th, rm)!
#include "../m/core.h"

static inline uint32_t apply_rm(uint32_t y, int rm, uint32_t kv, uint32_t zv) {
    if (rm <= 9) return y | (uint32_t)rm;
    if (rm <= 18) return y ^ (uint32_t)(rm - 9);
    if (rm == 19) return y | kv;
    if (rm == 20) return y ^ kv;
    if (rm == 21) return y | 144u;
    if (rm == 22) return y ^ 144u;
    if (rm == 23) return y | zv;
    return y ^ zv;
}

int main() {
    load_words(); string Y; State st = load_state("wordle/exp/p/sa21_snap2.json", Y); build_decisions(Y);
    int n = (int)st.codes.size();
    vector<shared_ptr<Cnt>> C; for (int c : st.codes) C.push_back(CACHE.get_cnt(c));
    double I[64], A1[64], A0[64];
    for (int j = 0; j < n; j++) { I[j] = I_of(st.m, st.Z[j]); A1[j] = A1_of(st.m, st.Z[j]); A0[j] = A0_of(st.m, j, st.Z[j]); }
    double W[10][64]; bool init[10] = {};
    vector<double> Q(N_DEC); double r[64], min_t = 1e9, max_t = 0;
    for (int i = 0; i < N_DEC; i++) {
        const Dec& d = D[i]; double* w = W[d.sk];
        if (!init[d.sk]) { init[d.sk] = true; for (int j = 0; j < n; j++) w[j] = j / st.m.w0d; }
        double t = 1;
        for (int j = 0; j < n; j++) { r[j] = (C[j]->n0[i] * I[j] + A0[j]) / (C[j]->n1[i] + A1[j]); t *= pow(r[j], w[j]); }
        ++t; Q[i] = t; if (t < min_t) min_t = t; if (t > max_t) max_t = t;
        for (int j = 0; j < n; j++) w[j] -= (d.b - 1 / t) * (pow(r[j], st.m.eps) - 1) / (st.m.lrc + j);
    }
    printf("Q range: min=%.8f (1/(Q-1)=%.1f), max=%.1f\n", min_t, 1.0/(min_t - 1.0), max_t);
    vector<int> Ts = {50000, 100000, 500000, 1000000, 3000000, 6000000, 10000000};
    uint32_t zv = st.Z[n - 1];
    for (int rm = 0; rm < 25; rm++) {
        printf("rm=%2d: ", rm);
        for (int th : Ts) {
            uint32_t R = 1; int fail = -1;
            for (int j = 0; j < N_DEC; j++) {
                while ((int)R < th) R *= 144;
                uint32_t y = apply_rm((uint32_t)((double)R / Q[j]), rm, D[j].ex[7], zv);
                if (y < 1 || y >= R) { fail = j; break; }
                R = D[j].b ? y : (R - y);
            }
            printf("%7s ", fail < 0 ? "OK" : "FAIL");
        }
        printf("\n");
    }
}
