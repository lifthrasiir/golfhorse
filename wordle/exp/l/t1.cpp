#include "core.h"
#include <chrono>
static double eval_f(const vector<const float*>& L, const MP& m) {
    int n = (int)L.size();
    alignas(16) float W[10][64], IL[10][64];
    for (int s = 0; s < 10; s++) for (int j = 0; j < 64; j++) { W[s][j] = j < n ? j / m.w0d : 0; IL[s][j] = j < n ? 1.0 / (m.lrc + j + m.lrd * (s / 2 - 4)) : 0; }
    const float e = m.eps, e2 = e * e / 2, e3 = e * e * e / 6, e4 = e2 * e2 / 6;
    double nats = 0;
    alignas(16) float ly[64] = {};
    int n4 = (n + 3) & ~3;
    for (int i = 0; i < N_DEC; i++) {
        const Dec& d = D[i]; float* w = W[d.sk];
        for (int j = 0; j < n; j++) ly[j] = L[j][i];
        float lt = 0;
        for (int j = 0; j < n4; j++) lt += w[j] * ly[j];
        double p = 1.0 / (1.0 + exp((double)lt));
        double er;
        if (d.b) { nats -= log(p); er = 1 - p; } else { nats -= log1p(-p); er = -p; }
        const float* il = IL[d.sk]; float erf = er;
        for (int j = 0; j < n4; j++) { float x = ly[j]; float g = x * (e + x * (e2 + x * (e3 + x * e4))); w[j] -= erf * g * il[j]; }
    }
    return nats * INV_LN2 * INV_LOG2_144;
}
int main(int argc, char** argv) {
    load_words(); string Y; State s = load_state(argv[1], Y); build_decisions(Y);
    double f1 = eval_state(s);
    auto v = get_lys(s); vector<const float*> L; for (auto& p : v) L.push_back(p->data());
    auto t2 = chrono::steady_clock::now();
    double f2 = eval_f(L, s.m);
    auto t3 = chrono::steady_clock::now();
    printf("%.4f float %.4f (%.1f ms)\n", f1, f2, chrono::duration<double, milli>(t3 - t2).count());
}
