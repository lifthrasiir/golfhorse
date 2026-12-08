// Test negative/shifted/hyperbolic initial weight formulas WITH greedy context re-ordering!
#include "../m/core.h"

static double eval_w0(const vector<const float*>& L, const MP& m, const vector<double>& w0) {
    int n = (int)L.size();
    double W[10][64];
    for (int s = 0; s < 10; s++) for (int j = 0; j < n; j++) W[s][j] = w0[j];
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
    NTH = 1;
    load_words(); string Y; State st = load_state("wordle/exp/o/r1.json", Y); build_decisions(Y);
    auto lys = get_lys(st);
    vector<const float*> L; for (auto& p : lys) L.push_back(p->data());
    int n = (int)L.size(); const MP& m = st.m;
    double base = eval_ly(L, m);
    printf("BASE r1.json: %.4f (j/238, 5B)\n\n", base);

    printf("=== (j - c) / w0d ===\n");
    for (int c : {4, 5, 6, 7, 8, 9, 10, 12}) {
        double best = 1e9, bw = 0;
        for (double w : {70.0, 80.0, 90.0, 99.0, 110.0, 120.0, 130.0, 144.0, 160.0, 180.0}) {
            vector<double> w0(n); for (int j = 0; j < n; j++) w0[j] = (j - c) / w;
            double v = eval_w0(L, m, w0);
            if (v < best) { best = v; bw = w; }
        }
        vector<double> w0B(n); for (int j = 0; j < n; j++) w0B[j] = (j - c) / 144.0;
        double vB = eval_w0(L, m, w0B);
        printf("  (j-%2d)/B: %.4f (%+.3f)  |  best (j-%2d)/%.0f: %.4f (%+.3f)\n",
               c, vB, vB - base, c, bw, best, best - base);
    }

    printf("\n=== a - b / (j + d) (hyperbolic, e.g. .15-1/-~j [9B, +4B], .2-1/-~j [8B, +3B]) ===\n");
    for (double a : {0.10, 0.12, 0.14, 0.15, 0.16, 0.18, 0.20, 0.22}) {
        for (double b : {0.5, 0.7, 1.0, 1.5, 2.0}) {
            for (int d : {1, 2, 3}) {
                vector<double> w0(n); for (int j = 0; j < n; j++) w0[j] = a - b / (j + d);
                double v = eval_w0(L, m, w0);
                if (v < base - 2.0)
                    printf("  %.2f - %.1f/(j+%d): %.4f (%+.3f)\n", a, b, d, v, v - base);
            }
        }
    }

    printf("\n=== j/99 - c, etc. ===\n");
    for (double w : {99.0, 144.0}) {
        for (double sub : {0.04, 0.05, 0.06, 0.07, 0.08, 0.09, 0.10}) {
            vector<double> w0(n); for (int j = 0; j < n; j++) w0[j] = j / w - sub;
            double v = eval_w0(L, m, w0);
            if (v < base - 1.5) printf("  j/%.0f - %.2f: %.4f (%+.3f)\n", w, sub, v, v - base);
        }
    }
    fflush(stdout);
}
