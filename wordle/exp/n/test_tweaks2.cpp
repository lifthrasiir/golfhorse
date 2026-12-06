#include "../m/core.h"

static double retune_z_fast(State s, int zmax = 128) {
    vector<int> vz; for (int z = 0; z < zmax; z++) if (!bad_char(z)) vz.push_back(z);
    double cur = eval_state(s, true);
    for (int j = 0; j < (int)s.codes.size(); j++) {
        auto lys = get_lys(s, true);
        auto C = CACHE.get_cnt(s.codes[j]);
        vector<double> sc(vz.size());
        run_par((int)vz.size(), [&](int k) {
            int z = vz[k]; double I = I_of(s.m, z), a1 = A1_of(s.m, z), a0 = A0_of(s.m, j, z);
            vector<float> v(N_DEC);
            for (int i = 0; i < N_DEC; i++) v[i] = (float)(log(C->n0[i] * I + a0) - log(C->n1[i] + a1));
            vector<const float*> L; for (auto& p : lys) L.push_back(p->data()); L[j] = v.data();
            sc[k] = eval_ly(L, s.m) + (z >= 128 ? 1.0 : 0.0) - (s.Z[j] >= 128 ? 1.0 : 0.0);
        });
        int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
        if (sc[b] < cur - 0.005) { s.Z[j] = vz[b]; cur = sc[b]; }
    }
    return cur;
}

int main() {
    NTH = 8; load_words();
    string Y; State st = load_state("wordle/exp/m/k3.json", Y);
    build_decisions(Y);
    double base = eval_state(st);
    printf("BASE: %.4f\n", base);

    // 4. 2-byte Z (up to 180)
    printf("2-byte Z (<180): %.3f (%+.2f)\n", retune_z_fast(st, 180), retune_z_fast(st, 180) - base);

    // 5. L2 decay
    {
        auto lys = get_lys(st); vector<const float*> L; for (auto& p : lys) L.push_back(p->data());
        int n = (int)L.size(); const MP& m = st.m;
        const double e = m.eps, e2 = e*e/2, e3 = e*e*e/6, e4 = e2*e2/6, e5 = e4*e/5;
        for (double dec : {0.99999, 0.99995, 0.9999, 0.9998, 0.9995}) {
            double W[10][64]; for (int s = 0; s < 10; s++) for (int j = 0; j < n; j++) W[s][j] = j / m.w0d;
            double nats = 0, ly[64];
            for (int i = 0; i < N_DEC; i++) {
                const Dec& d = D[i]; double* w = W[d.sk]; double lt = 0;
                for (int j = 0; j < n; j++) { ly[j] = L[j][i]; lt += w[j] * ly[j]; }
                double p = 1.0 / (1.0 + exp(lt)); nats -= d.b ? log(p) : log1p(-p);
                double er = d.b ? 1 - p : -p;
                for (int j = 0; j < n; j++) { double x = ly[j]; w[j] = w[j] * dec - er * x * (e + x * (e2 + x * (e3 + x * (e4 + x * e5)))) / (m.lrc + j); }
            }
            printf("L2 dec=%.5f: %.3f (%+.2f)\n", dec, nats*INV_LN2*INV_LOG2_144, nats*INV_LN2*INV_LOG2_144 - base);
        }
    }

    // 6. Element 8 variants
    const char* nm[] = {"test(s+c)[0B]", "exec(s+c)[0B]", "test(s)[-2B]", "search[+4B]", "dbl_split[+10B]"};
    for (int mode : {0, 1, 2, 3, 4}) {
        int idx = 0;
        function<void(string)> rec = [&](string s) {
            int d = (int)s.size();
            for (int ci = 0; ci < 26; ci++) {
                char c = Y[ci]; string sc = s + c; int b = pre[d + 1].count(sc) ? 1 : 0; int v = 0;
                if (mode == 0) { for (int u = 0; u + 1 < (int)sc.size(); u++) if (sc[u] == sc[u+1]) v = 1; }
                else if (mode == 1) { for (int u = 0; u + 1 < (int)sc.size(); u++) if (sc[u] == sc[u+1]) { v = 1 + yidx[(unsigned char)sc[u]]; break; } }
                else if (mode == 2) { for (int u = 0; u + 1 < d; u++) if (s[u] == s[u+1]) v = 1; }
                else if (mode == 3) { for (int u = 0; u + 1 < (int)sc.size(); u++) if (sc[u] == sc[u+1]) { v = 1 + u; break; } }
                else if (mode == 4) { int ds = 0; for (int u = 0; u + 1 < d; u++) if (s[u] == s[u+1]) ds = 1; v = ds + 2 * (d > 0 && s[d-1] == c); }
                D[idx].ex[8] = v; idx++;
                if (b && d < 4) rec(sc);
            }
        };
        rec("");
        CACHE.cnt.clear(); CACHE.cnt_lru.clear(); CACHE.ly.clear(); CACHE.ly_lru.clear();
        double raw = eval_state(st, true);
        double tuned = retune_z_fast(st);
        printf("Elem8 %-16s raw=%.3f (%+.2f)  z-retuned=%.3f (%+.2f)\n", nm[mode], raw, raw - base, tuned, tuned - base);
    }
}
