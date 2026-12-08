// Fast 1-thread screen of genuinely new modeling/formula ideas on r1.json!
#include "../m/core.h"

int main() {
    NTH = 1;
    load_words();
    string Y; State st = load_state("wordle/exp/o/r1.json", Y);
    build_decisions(Y);
    auto lys = get_lys(st);
    vector<const float*> L; for (auto& p : lys) L.push_back(p->data());
    int n = (int)L.size(); const MP& m = st.m;
    double base = eval_ly(L, m);
    printf("BASE r1.json: data=%.4f tp=%d obj=%.4f (w0d=%g lr=%g eps=%g)\n\n", base, st.tp(), base + st.tp(), m.w0d, m.lrc, m.eps);

    auto eval_custom = [&](
        function<double(int, int)> w0_fn,
        function<double(int, const Dec&)> lr_fn,
        double ep, int grad_mode, // 0: r^ep-1, 1: 1-r^-ep, 2: ep*ln(r), 3: r^ep - r^-ep
        function<int(const Dec&)> esel_fn, int nsets,
        bool inherit_k0 = false
    ) {
        vector<array<double, 64>> W(nsets);
        vector<bool> init(nsets, false);
        double nats = 0, ly[64];
        const double e = ep, e2 = e*e/2, e3 = e*e*e/6, e4 = e2*e2/6, e5 = e4*e/5;
        for (int i = 0; i < N_DEC; i++) {
            const Dec& d = D[i];
            int sk = esel_fn(d);
            double* w = W[sk].data();
            if (!init[sk]) {
                init[sk] = true;
                if (inherit_k0 && (sk & 1) == 0 && init[sk | 1]) {
                    for (int j = 0; j < n; j++) w[j] = W[sk | 1][j];
                } else {
                    for (int j = 0; j < n; j++) w[j] = w0_fn(j, st.Z[j]);
                }
            }
            double lt = 0;
            for (int j = 0; j < n; j++) { ly[j] = L[j][i]; lt += w[j] * ly[j]; }
            double p = 1.0 / (1.0 + exp(lt));
            nats -= d.b ? log(p) : log1p(-p);
            double er = d.b ? 1.0 - p : -p;
            for (int j = 0; j < n; j++) {
                double x = ly[j], g;
                if (grad_mode == 0) g = x * (e + x * (e2 + x * (e3 + x * (e4 + x * e5))));
                else if (grad_mode == 1) g = x * (e - x * (e2 - x * (e3 - x * (e4 - x * e5))));
                else if (grad_mode == 2) g = e * x;
                else g = 2 * x * (e + x * x * (e3 + x * x * e5));
                w[j] -= er * g * lr_fn(j, d);
            }
        }
        return nats * INV_LN2 * INV_LOG2_144;
    };

    auto def_esel = [](const Dec& d) { return d.sk; };
    auto def_w0 = [&](int j, int z) { return j / m.w0d; };
    auto def_lr = [&](int j, const Dec&) { return 1.0 / (m.lrc + j); };

    printf("=== 1. SHIFTED / NEGATIVE INITIAL WEIGHTS ===\n");
    for (int sh : {0, 1, 2, 3, 4, 5, 6, 7, 8, 10}) {
        double best = 1e9, bw = 0;
        for (double w0d : {100.0, 144.0, 180.0, 220.0, 260.0, 320.0}) {
            double v = eval_custom([&](int j, int){ return (j - sh) / w0d; }, def_lr, m.eps, 0, def_esel, 10);
            if (v < best) { best = v; bw = w0d; }
        }
        printf("  (j-%2d)/%.0f: %.4f (%+.3f)\n", sh, bw, best, best - base);
    }
    for (int sh : {0, 20, 30, 40, 50, 60}) {
        double best = 1e9, bw = 0;
        for (double w0d : {144.0, 250.0, 400.0, 600.0, 900.0}) {
            double v = eval_custom([&](int, int z){ return (z - sh) / w0d; }, def_lr, m.eps, 0, def_esel, 10);
            if (v < best) { best = v; bw = w0d; }
        }
        printf("  (z-%2d)/%.0f: %.4f (%+.3f)\n", sh, bw, best, best - base);
    }

    printf("\n=== 2. POWER-LAW LR /(lrc+j)**p ===\n");
    for (double pw : {0.5, 0.7, 0.8, 0.9, 1.0, 1.1, 1.2, 1.3, 1.5}) {
        double best = 1e9, bep = 0;
        for (double ep : {0.008, 0.010, 0.012, 0.014, 0.016, 0.020, 0.025, 0.030}) {
            double v = eval_custom(def_w0, [&](int j, const Dec&){ return 1.0 / pow(1.0 + j, pw); }, ep, 0, def_esel, 10);
            if (v < best) { best = v; bep = ep; }
        }
        printf("  /++j**%.1f (eps=%.3f): %.4f (%+.3f)\n", pw, bep, best, best - base);
    }

    printf("\n=== 3. DEPTH / !k SCALED LR ===\n");
    for (int ad : {-2, -1, 0, 1, 2}) {
        for (int ak : {-1, 0, 1, 2}) {
            if (ad == 0 && ak == 0) continue;
            double best = 1e9, bep = 0, blr = 0;
            for (double lrc : {1.0, 2.0, 3.0, 5.0}) {
                for (double ep : {0.012, 0.015, 0.020, 0.025}) {
                    bool ok = true;
                    for (int dd = -4; dd <= 0; dd++) for (int kk = 0; kk <= 1; kk++)
                        if (lrc + ad * dd + ak * kk <= 0.5) ok = false;
                    if (!ok) continue;
                    double v = eval_custom(def_w0, [&](int j, const Dec& d){
                        int dd = (int)d.depth - 4;
                        return 1.0 / (lrc + j + ad * dd + ak * d.k0);
                    }, ep, 0, def_esel, 10);
                    if (v < best) { best = v; bep = ep; blr = lrc; }
                }
            }
            if (best < base - 0.5)
                printf("  /(%.0f+j%+d*d%+d*!k) eps=%.3f: %.4f (%+.3f)\n", blr, ad, ak, bep, best, best - base);
        }
    }
    // Multiplicative depth scaling *(c + d) / ++j
    for (double cd : {5.0, 6.0, 7.0, 8.0}) {
        double best = 1e9, bep = 0;
        for (double ep : {0.002, 0.0025, 0.003, 0.0035, 0.004}) {
            double v = eval_custom(def_w0, [&](int j, const Dec& d){
                return (cd + (int)d.depth - 4) / (1.0 + j);
            }, ep, 0, def_esel, 10);
            if (v < best) { best = v; bep = ep; }
        }
        printf("  *(%.0f+d)/++j eps=%.4f: %.4f (%+.3f)\n", cd, bep, best, best - base);
    }

    printf("\n=== 4. GRADIENT SHAPES (lr=1) ===\n");
    const char* gnm[4] = {"r^e-1", "1-r^-e", "e*ln(r)", "r^e-r^-e"};
    for (int gm = 0; gm < 4; gm++) {
        double best = 1e9, bep = 0;
        for (double ep : {0.006, 0.008, 0.010, 0.012, 0.014, 0.015, 0.016, 0.018, 0.020}) {
            double v = eval_custom(def_w0, def_lr, ep, gm, def_esel, 10);
            if (v < best) { best = v; bep = ep; }
        }
        printf("  %-10s eps=%.3f: %.4f (%+.3f)\n", gnm[gm], bep, best, best - base);
    }

    printf("\n=== 5. WEIGHT-SET INHERITANCE & NEW E SELECTORS ===\n");
    printf("  inherit k0->k+: %.4f (%+.3f)\n",
           eval_custom(def_w0, def_lr, m.eps, 0, def_esel, 10, true),
           eval_custom(def_w0, def_lr, m.eps, 0, def_esel, 10, true) - base);
    struct ES { string name; int ns; function<int(const Dec&)> fn; };
    vector<ES> esels = {
        {"d<4?E:(d=4,c) [34 sets, +8B]", 34, [](const Dec& d){ return d.depth < 4 ? d.sk : 8 + d.ci; }},
        {"d<4?E:(d=4,!k,c) [60 sets, +5B]", 60, [](const Dec& d){ return d.depth < 4 ? d.sk : 8 + d.ci*2 + d.k0; }},
        {"(!k,d, ci>>3) [40 sets, +14B]", 40, [](const Dec& d){ return d.sk * 4 + (d.ci >> 3); }},
        {"(!k,d, ci<6?0:ci<13?1:2) [30 sets]", 30, [](const Dec& d){ return d.sk * 3 + (d.ci < 6 ? 0 : d.ci < 13 ? 1 : 2); }},
        {"(d, k0?0:(k==1?1:2)) [15 sets]", 15, [](const Dec& d){ return d.depth * 3 + (d.k0 ? 0 : (d.ex[7] == 1 ? 1 : 2)); }},
        {"d<4?E:(d=4,k0,ci>>3) [16 sets]", 16, [](const Dec& d){ return d.depth < 4 ? d.sk : 8 + d.k0 * 4 + (d.ci >> 3); }},
        {"d<4?E:(d=4,k0,ci<6) [12 sets]", 12, [](const Dec& d){ return d.depth < 4 ? d.sk : 8 + d.k0 * 2 + (d.ci < 6); }},
        {"d<3?E:(d=3..4,k0,ci<6) [14 sets]", 14, [](const Dec& d){ return d.depth < 3 ? d.sk : 6 + (d.depth - 3)*4 + d.k0*2 + (d.ci < 6); }},
        {"(!k,d,d==4&&c=='s') [12 sets]", 12, [&](const Dec& d){ return d.depth < 4 ? d.sk : 8 + d.k0*2 + (Y[d.ci]=='s'); }},
    };
    for (auto& es : esels) {
        double best = 1e9, bep = 0;
        for (double ep : {0.010, 0.014, 0.018, 0.022, 0.028}) {
            double v = eval_custom(def_w0, def_lr, ep, 0, es.fn, es.ns);
            if (v < best) { best = v; bep = ep; }
        }
        printf("  %-36s eps=%.3f: %.4f (%+.3f)\n", es.name.c_str(), bep, best, best - base);
    }

    printf("\n=== 6. COUNT POWER (n0^p * I + a0)/(n1^p + a1) ===\n");
    vector<shared_ptr<Cnt>> Cs; for (int c : st.codes) Cs.push_back(CACHE.get_cnt(c));
    for (double cp : {0.85, 0.90, 0.95, 0.98, 1.00, 1.02, 1.05}) {
        vector<vector<float>> vl(n, vector<float>(N_DEC));
        for (int j = 0; j < n; j++) {
            double I = I_of(m, st.Z[j]), a1 = A1_of(m, st.Z[j]), a0 = m.a0;
            for (int i = 0; i < N_DEC; i++)
                vl[j][i] = (float)(log(pow(Cs[j]->n0[i], cp) * I + a0) - log(pow(Cs[j]->n1[i], cp) + a1));
        }
        vector<const float*> Lp; for (int j = 0; j < n; j++) Lp.push_back(vl[j].data());
        double v = eval_ly(Lp, m);
        printf("  count^%.2f: %.4f (%+.3f)\n", cp, v, v - base);
    }
    fflush(stdout);
}
