#include "../m/core.h"

// Screen 0..+5 B model tweaks on k3.json (with Z + order + param retune where needed)

static double retune_z_ord(State s, int zmax = 128) {
    vector<int> vz; for (int z = 0; z < zmax; z++) if (!bad_char(z)) vz.push_back(z);
    double cur = eval_state(s, false);
    for (int pass = 0; pass < 2; pass++) {
        bool imp = false;
        for (int j = 0; j < (int)s.codes.size(); j++) {
            auto lys = get_lys(s, false);
            vector<double> sc(vz.size());
            run_par((int)vz.size(), [&](int k) {
                State t = s; t.Z[j] = vz[k];
                auto l = CACHE.get_ly(t.codes[j], t.Z[j], A0_of(t.m, j, t.Z[j]), t.m, false);
                vector<const float*> L; for (auto& p : lys) L.push_back(p->data()); L[j] = l->data();
                sc[k] = eval_ly(L, t.m) + (vz[k] >= 128 ? 1.0 : 0.0) - (s.Z[j] >= 128 ? 1.0 : 0.0);
            });
            int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[b] < cur - 0.005) { s.Z[j] = vz[b]; cur = sc[b]; imp = true; }
        }
        if (!imp) break;
    }
    return cur;
}

int main() {
    NTH = 8; load_words();
    string Y; State st = load_state("wordle/exp/m/k3.json", Y);
    build_decisions(Y);
    double base = eval_state(st);
    printf("BASE k3.json: data=%.4f tp=%d obj=%.4f\n\n", base, st.tp(), base + st.tp());

    // 1. eps x lrc x w0d sweep (fast!)
    printf("=== 1. EPS x LRC x W0D ===\n");
    for (double eps : {-0.03, -0.02, -0.01, 0.01, 0.015, 0.02, 0.025, 0.03, 0.04, 0.05}) {
        double best = 1e9, blr = 0, bw = 0;
        for (double lr : {1.0, 2.0, 3.0, 4.0, 5.0, 6.0}) {
            for (double w0d : {180.0, 210.0, 240.0, 270.0, 300.0}) {
                State s = st; s.m.eps = eps; s.m.lrc = lr; s.m.w0d = w0d;
                double v = eval_state(s, false);
                if (v < best) { best = v; blr = lr; bw = w0d; }
            }
        }
        printf("  eps=%+.3f: best=%.3f (delta=%+.2f) at lr=%.0f w0d=%.0f\n", eps, best, best - base, blr, bw);
    }

    // 2. a0 sweep (with Z retune)
    printf("\n=== 2. A0 SWEEP (with Z retune) ===\n");
    for (double a0 : {0.1, 0.15, 0.18, 0.2, 0.22, 0.25, 0.3}) {
        State s = st; s.m.a0 = a0;
        double v = retune_z_ord(s);
        printf("  a0=%.2f: %.3f (delta=%+.2f)\n", a0, v, v - base);
    }

    // 3. a1b sweep (with Z remap + retune)
    printf("\n=== 3. A1B SWEEP (with Z remap + retune) ===\n");
    for (double a1b : {0.85, 0.88, 0.89, 0.90, 0.91, 0.92, 0.93}) {
        State s = st; s.m.a1b = a1b;
        for (auto& z : s.Z) {
            double ti = log(I_of(st.m, z)), ta = log(A1_of(st.m, z));
            double bd = 1e18; int bz = z;
            for (int y = 0; y < 128; y++) if (!bad_char(y)) { double dd = pow(log(I_of(s.m, y)) - ti, 2) + pow(log(A1_of(s.m, y)) - ta, 2); if (dd < bd) { bd = dd; bz = y; } }
            z = bz;
        }
        double v = retune_z_ord(s);
        printf("  a1b=%.2f: %.3f (delta=%+.2f)\n", a1b, v, v - base);
    }

    // 4. Allowing 2-byte Z (z up to 180, paying +1 B per 2-byte z)
    printf("\n=== 4. 2-BYTE Z (up to 180, +1 B/char) ===\n");
    {
        double v = retune_z_ord(st, 180);
        printf("  z<180: %.3f (delta=%+.2f)\n", v, v - base);
    }

    // 5. L2 weight decay
    printf("\n=== 5. L2 WEIGHT DECAY ===\n");
    {
        auto lys = get_lys(st);
        vector<const float*> L; for (auto& p : lys) L.push_back(p->data());
        int n = (int)L.size(); const MP& m = st.m;
        const double e = m.eps, e2 = e*e/2, e3 = e*e*e/6, e4 = e2*e2/6, e5 = e4*e/5;
        for (double dec : {1.0, 0.99999, 0.99995, 0.9999, 0.9998, 0.9995}) {
            double W[10][64]; for (int s = 0; s < 10; s++) for (int j = 0; j < n; j++) W[s][j] = j / m.w0d;
            double nats = 0, ly[64];
            for (int i = 0; i < N_DEC; i++) {
                const Dec& d = D[i]; double* w = W[d.sk]; double lt = 0;
                for (int j = 0; j < n; j++) { ly[j] = L[j][i]; lt += w[j] * ly[j]; }
                double p = 1.0 / (1.0 + exp(lt));
                nats -= d.b ? log(p) : log1p(-p);
                double er = d.b ? 1 - p : -p;
                for (int j = 0; j < n; j++) { double x = ly[j]; w[j] = w[j] * dec - er * x * (e + x * (e2 + x * (e3 + x * (e4 + x * e5)))) / (m.lrc + j); }
            }
            double v = nats * INV_LN2 * INV_LOG2_144;
            printf("  dec=%.5f: %.3f (delta=%+.2f)\n", dec, v, v - base);
        }
    }

    // 6. Element 8 = /(.)\1/.exec(s+c) (0 extra code bytes!!) vs /(.)\1/.test(s) (-2 code bytes!!)
    printf("\n=== 6. ELEMENT 8 VARIANTS (exec=0B, test(s)=-2B, search=+4B, dbl_split=+10B) ===\n");
    for (int mode : {0, 1, 2, 3, 4}) {
        // Re-populate D[i].ex[8]
        int idx = 0;
        function<void(string)> rec = [&](string s) {
            int d = (int)s.size();
            for (int ci = 0; ci < 26; ci++) {
                char c = Y[ci]; string sc = s + c;
                int b = pre[d + 1].count(sc) ? 1 : 0;
                int v = 0;
                if (mode == 0) { for (int u = 0; u + 1 < (int)sc.size(); u++) if (sc[u] == sc[u+1]) v = 1; }
                else if (mode == 1) { for (int u = 0; u + 1 < (int)sc.size(); u++) if (sc[u] == sc[u+1]) { v = 1 + yidx[(unsigned char)sc[u]]; break; } } // exec(s+c): 0=null, 1..26=doubled char!
                else if (mode == 2) { for (int u = 0; u + 1 < d; u++) if (s[u] == s[u+1]) v = 1; } // test(s) (-2 B!)
                else if (mode == 3) { for (int u = 0; u + 1 < (int)sc.size(); u++) if (sc[u] == sc[u+1]) { v = 1 + u; break; } } // search (+4 B)
                else if (mode == 4) { int ds = 0; for (int u = 0; u + 1 < d; u++) if (s[u] == s[u+1]) ds = 1; v = ds + 2 * (d > 0 && s[d-1] == c); } // dbl_split (+10 B)
                D[idx].ex[8] = v;
                idx++;
                if (b && d < 4) rec(sc);
            }
        };
        rec("");
        CACHE.cnt.clear(); CACHE.cnt_lru.clear(); CACHE.ly.clear(); CACHE.ly_lru.clear();
        double raw = eval_state(st, false);
        double tuned = retune_z_ord(st);
        const char* nm[] = {"test(s+c)[0B]", "exec(s+c)[0B]", "test(s)[-2B]", "search[+4B]", "dbl_split[+10B]"};
        printf("  %-16s raw=%.3f (%+.2f)  z-retuned=%.3f (%+.2f)\n", nm[mode], raw, raw - base, tuned, tuned - base);
    }
}
