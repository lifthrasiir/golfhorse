#include "../m/core.h"

// Screen novel modeling ideas on top of k3.json:
// 1. Global LR decay (proxy for `i` or global counter)
// 2. APM / SSE after mixer (keyed by c, d||c, E, etc.)
// 3. Novel features as Element 9 (10th element) AND as replacement for Element 8

static void test_lr_decay(const State& st) {
    printf("\n=== 1. GLOBAL LR DECAY ===\n");
    auto lys = get_lys(st);
    vector<const float*> L; for (auto& p : lys) L.push_back(p->data());
    int n = (int)L.size(); const MP& m = st.m;
    const double e = m.eps, e2 = e*e/2, e3 = e*e*e/6, e4 = e2*e2/6, e5 = e4*e/5;
    auto run = [&](int mode, double c0, double c1, double ep) {
        double W[10][64];
        for (int s = 0; s < 10; s++) for (int j = 0; j < n; j++) W[s][j] = j / m.w0d;
        double nats = 0, ly[64], cum_bits = 0;
        const double ee = ep, ee2 = ee*ee/2, ee3 = ee*ee*ee/6, ee4 = ee2*ee2/6, ee5 = ee4*ee/5;
        for (int i = 0; i < N_DEC; i++) {
            const Dec& d = D[i]; double* w = W[d.sk];
            double lt = 0;
            for (int j = 0; j < n; j++) { ly[j] = L[j][i]; lt += w[j] * ly[j]; }
            double p = 1.0 / (1.0 + exp(lt)), er;
            double c = d.b ? -log(p) : -log1p(-p);
            nats += c; cum_bits += c * INV_LN2 * INV_LOG2_144;
            er = d.b ? 1 - p : -p;
            double add = 0;
            if (mode == 1) add = cum_bits / c1;        // /(c0 + j + i/c1)  where i ~ cum_bits (0..9285)
            else if (mode == 2) add = pow(max(1.0, cum_bits), c1); // /(c0 + j + i**c1)
            else if (mode == 3) add = (double)i / c1;  // /(c0 + j + step/c1)
            for (int j = 0; j < n; j++) {
                double x = ly[j];
                double g = x * (ee + x * (ee2 + x * (ee3 + x * (ee4 + x * ee5))));
                w[j] -= er * g / (c0 + j + add);
            }
        }
        return nats * INV_LN2 * INV_LOG2_144;
    };
    double base = run(0, 3, 1, 0.02);
    printf("base (/(3+j), eps=.02): %.3f\n", base);
    for (double ep : {0.02, 0.025, 0.03, 0.04}) {
        for (double c0 : {0.0, 1.0, 2.0, 3.0}) {
            for (double c1 : {200.0, 500.0, 999.0, 2000.0}) {
                double v = run(1, c0, c1, ep);
                if (v < base - 1.0) printf("  i/c1: ep=%.3f c0=%.0f c1=%.0f -> %.3f (%.2f)\n", ep, c0, c1, v, v - base);
            }
        }
    }
    for (double ep : {0.02, 0.03, 0.04}) {
        for (double c1 : {0.2, 0.25, 0.3, 0.35}) {
            double v = run(2, 0, c1, ep);
            if (v < base - 1.0) printf("  j+i**p: ep=%.3f p=%.2f -> %.3f (%.2f)\n", ep, c1, v, v - base);
        }
    }
    fflush(stdout);
}

static void test_apm(const State& st) {
    printf("\n=== 2. APM / SSE AFTER MIXER ===\n");
    auto lys = get_lys(st);
    vector<const float*> L; for (auto& p : lys) L.push_back(p->data());
    int n = (int)L.size(); const MP& m = st.m;
    const double e = m.eps, e2 = e*e/2, e3 = e*e*e/6, e4 = e2*e2/6, e5 = e4*e/5;
    double base = eval_ly(L, m);
    printf("base: %.3f\n", base);
    // Test different APM keyings & blending rules
    // key_mode: 0=global, 1=c, 2=E, 3=d||c, 4=c+!k, 5=d, 6=c+d
    for (int km : {0, 1, 2, 3, 4, 5, 6}) {
        double best = 1e9, ba = 0, bb = 0, bw = 0; int bq = 0;
        for (int qscale : {2, 4, 8}) {
            for (double blend : {0.15, 0.25, 0.35, 0.5}) {
                for (double a0 : {0.5, 2.0, 5.0}) {
                    double W[10][64];
                    for (int s = 0; s < 10; s++) for (int j = 0; j < n; j++) W[s][j] = j / m.w0d;
                    unordered_map<int, pair<double, double>> apm;
                    double nats = 0, ly[64];
                    for (int i = 0; i < N_DEC; i++) {
                        const Dec& d = D[i]; double* w = W[d.sk];
                        double lt = 0;
                        for (int j = 0; j < n; j++) { ly[j] = L[j][i]; lt += w[j] * ly[j]; }
                        double p0 = 1.0 / (1.0 + exp(lt));
                        int qb = (int)floor(lt * qscale);
                        if (qb < -40) qb = -40; if (qb > 40) qb = 40;
                        int ctx = km == 0 ? 0 : km == 1 ? d.ci : km == 2 ? d.sk : km == 3 ? (d.depth == 4 ? 10 + d.ci : d.depth) : km == 4 ? d.ci * 2 + d.k0 : km == 5 ? d.depth : d.ci * 5 + d.depth;
                        int key = ctx * 100 + (qb + 50);
                        auto& ap = apm[key];
                        double pa = (ap.second + a0 * p0) / (ap.first + ap.second + a0);
                        double p = (1.0 - blend) * p0 + blend * pa;
                        nats -= d.b ? log(p) : log1p(-p);
                        if (d.b) ap.second += 1.0; else ap.first += 1.0;
                        double er = d.b ? 1 - p0 : -p0;
                        for (int j = 0; j < n; j++) {
                            double x = ly[j];
                            double g = x * (e + x * (e2 + x * (e3 + x * (e4 + x * e5))));
                            w[j] -= er * g / (m.lrc + j);
                        }
                    }
                    double v = nats * INV_LN2 * INV_LOG2_144;
                    if (v < best) { best = v; ba = a0; bb = blend; bq = qscale; }
                }
            }
        }
        printf("  APM km=%d: %.3f (%.2f) [q=%d blend=%.2f a0=%.1f]\n", km, best, best - base, bq, bb, ba);
    }
    // Also test log-odds APM (additive correction to lt, like a 1-feature mixer bias!)
    for (int km : {1, 2, 3, 4, 6}) {
        double best = 1e9, blr = 0; int bq = 0;
        for (int qscale : {1, 2, 4}) {
            for (double lr : {0.02, 0.05, 0.1, 0.2}) {
                double W[10][64];
                for (int s = 0; s < 10; s++) for (int j = 0; j < n; j++) W[s][j] = j / m.w0d;
                unordered_map<int, double> apm;
                double nats = 0, ly[64];
                for (int i = 0; i < N_DEC; i++) {
                    const Dec& d = D[i]; double* w = W[d.sk];
                    double lt = 0;
                    for (int j = 0; j < n; j++) { ly[j] = L[j][i]; lt += w[j] * ly[j]; }
                    int qb = (int)floor(lt * qscale);
                    if (qb < -30) qb = -30; if (qb > 30) qb = 30;
                    int ctx = km == 1 ? d.ci : km == 2 ? d.sk : km == 3 ? (d.depth == 4 ? 10 + d.ci : d.depth) : km == 4 ? d.ci * 2 + d.k0 : d.ci * 5 + d.depth;
                    int key = ctx * 100 + (qb + 40);
                    double& corr = apm[key];
                    double p = 1.0 / (1.0 + exp(lt + corr));
                    nats -= d.b ? log(p) : log1p(-p);
                    double er = d.b ? 1 - p : -p;
                    corr -= lr * er;
                    for (int j = 0; j < n; j++) {
                        double x = ly[j];
                        double g = x * (e + x * (e2 + x * (e3 + x * (e4 + x * e5))));
                        w[j] -= er * g / (m.lrc + j);
                    }
                }
                double v = nats * INV_LN2 * INV_LOG2_144;
                if (v < best) { best = v; blr = lr; bq = qscale; }
            }
        }
        printf("  LogOdds-APM km=%d: %.3f (%.2f) [q=%d lr=%.2f]\n", km, best, best - base, bq, blr);
    }
    fflush(stdout);
}

int main() {
    load_words();
    string Y; State st = load_state("wordle/exp/m/k3.json", Y);
    build_decisions(Y);
    test_lr_decay(st);
    test_apm(st);
}
