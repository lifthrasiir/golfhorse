// Deep CM model probe: adaptive LR, hyperparams, bit-level match model, SSE, weight decay, etc.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

using namespace std;

static inline bool is_word(char c) {
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}
static inline char cls_char(char c) {
    if (c >= '0' && c <= '9') return '0';
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_') return '1';
    return c;
}
static inline uint64_t fnv1a(const char* s, size_t n, uint64_t h = 14695981039346656037ULL) {
    for (size_t i = 0; i < n; i++) { h ^= (uint8_t)s[i]; h *= 1099511628211ULL; }
    return h;
}
static inline int bit_not_js(double x) {
    if (std::isnan(x)) return -1;
    return ~(int32_t)(int64_t)x;
}

struct CntTable {
    static constexpr size_t CAP = 1 << 20;
    static constexpr size_t MASK = CAP - 1;
    uint64_t keys[CAP];
    double g0[CAP], g1[CAP];
    vector<uint32_t> touched;
    CntTable() { memset(keys, 0, sizeof(keys)); touched.reserve(150000); }
    void clear() { for (uint32_t i : touched) keys[i] = 0; touched.clear(); }
    inline uint32_t lookup(uint64_t k) {
        if (k == 0) k = 1;
        uint32_t idx = (uint32_t)(k & MASK);
        while (keys[idx] != 0 && keys[idx] != k) idx = (idx + 1) & MASK;
        if (keys[idx] == 0) { keys[idx] = k; g0[idx] = NAN; g1[idx] = NAN; touched.push_back(idx); }
        return idx;
    }
};
static CntTable G_TBL;

struct Cfg {
    double init[3] = {0.08, 0.08, 0.08};
    double alpha = 0.1;
    double lr = 9.0;
    double win_add = 6.0;
    double win_mul = 0.8;
    double lose_mul = 0.92;
    // adaptive lr modes:
    // 0: fixed lr
    // 1: per-wset power: lr * (cnt)^p
    // 2: per-wset linear: a + b*cnt
    // 3: global pos power: lr * (pos+1)^p
    // 4: global pos linear: a + b*pos
    // 5: per-wset separate fixed lr: lr_arr[wi]
    // 6: per-wset cnt10 power (like q.n=-~q.n inside x.map): lr * (cnt10)^p
    // 7: per-wset cnt10 linear: a + b*cnt10
    int lr_mode = 0;
    double lr_p = 0.0;
    double lr_b = 0.0;
    double lr_arr[3] = {9.0, 9.0, 9.0};
    double w_decay = 1.0;
    // Bit-level match model:
    // 0: none
    // 1: match3 bit-level (only if prefix matches)
    // 2: match4 bit-level
    // 3: longest match (2..8) bit-level with len bucket
    // 4: longest match (3..8) bit-level with len bucket
    // 5: match3 bit-level (no prefix check, just bit)
    // 6: match4 bit-level + len
    int match_mode = 0;
    // Extra ctx: 0 none, 1=prev_line_prefix_match_bit
    // 2=two-level match (last2 + last4)
    int sse_mode = 0; // 0 none, 1=simple logit/prob SSE
};

double eval_cfg(const string& P, const Cfg& cfg) {
    G_TBL.clear();
    const size_t N = P.size();
    string A(N, 0);
    for (size_t i = 0; i < N; i++) A[i] = cls_char(P[i]);

    int nctx = 10 + (cfg.match_mode > 0 ? 1 : 0);
    unordered_map<uint64_t, array<double, 12>> wm[3];
    unordered_map<uint64_t, int> wcnt[3];

    auto get_w = [&](int wi, uint64_t k) -> double* {
        auto it = wm[wi].find(k);
        if (it == wm[wi].end()) {
            array<double, 12> a;
            a.fill(cfg.init[wi]);
            it = wm[wi].emplace(k, a).first;
            wcnt[wi][k] = 0;
        }
        return it->second.data();
    };

    // Hash maps for lengths 2..8
    unordered_map<uint64_t, int> lastK[9];

    int D = 0; bool D_empty = true;
    double total_bits = 0.0;
    char buf[128];
    uint64_t ctx_h[12];

    for (size_t pos = 0; pos < N; pos++) {
        auto slice_h = [&](char tag, const string& S, size_t k) {
            size_t len = min(k, pos);
            buf[0] = tag; memcpy(buf + 1, S.data() + pos - len, len);
            return fnv1a(buf, 1 + len);
        };

        ctx_h[0] = fnv1a("0", 1);
        if (pos == 0) ctx_h[1] = fnv1a("1", 1);
        else { buf[0] = '1'; buf[1] = P[pos - 1]; ctx_h[1] = fnv1a(buf, 2); }
        ctx_h[2] = slice_h('2', P, 2);
        ctx_h[3] = slice_h('3', P, 3);
        ctx_h[4] = slice_h('4', P, 5);
        {
            int i = (int)pos;
            while (i > 0 && A[i - 1] == '0') i--;
            if (i > 0 && A[i - 1] != '\n') i--;
            if (i > 0 && A[i - 1] != '\n' && A[i - 1] != '0') i--;
            while (i > 0 && A[i - 1] == '0') i--;
            ctx_h[5] = fnv1a(A.data() + i, pos - i, fnv1a("5", 1));
        }
        ctx_h[6] = slice_h('6', A, 4);
        {
            string s7 = "7";
            if (pos < 4) s7 += D_empty ? "undefined" : "NaN";
            else { s7 += A[pos - 1]; if (!D_empty) s7 += to_string(D); }
            ctx_h[7] = fnv1a(s7.data(), s7.size());
        }
        {
            int i = (int)pos;
            while (i > 0 && is_word(P[i - 1])) i--;
            ctx_h[8] = fnv1a(P.data() + i, pos - i, fnv1a("8", 1));
        }
        ctx_h[9] = slice_h('9', A, 8);

        // Find match if enabled
        int match_ch = -1, match_len = 0;
        if (cfg.match_mode > 0) {
            int min_k = 3, max_k = 3;
            if (cfg.match_mode == 1 || cfg.match_mode == 5) { min_k = 3; max_k = 3; }
            else if (cfg.match_mode == 2 || cfg.match_mode == 6) { min_k = 4; max_k = 4; }
            else if (cfg.match_mode == 3) { min_k = 2; max_k = 8; }
            else if (cfg.match_mode == 4) { min_k = 3; max_k = 8; }
            for (int k = max_k; k >= min_k; k--) {
                if ((int)pos >= k) {
                    auto it = lastK[k].find(fnv1a(P.data() + pos - k, k));
                    if (it != lastK[k].end()) {
                        int mp = it->second;
                        if (mp < (int)pos) {
                            match_ch = (uint8_t)P[mp];
                            // compute exact match length
                            int l = k;
                            while (l < 32 && mp - l - 1 >= 0 && (int)pos - l - 1 >= 0 && P[mp - l - 1] == P[pos - l - 1]) l++;
                            match_len = l;
                            break;
                        }
                    }
                }
            }
        }

        uint64_t d_key = (pos == 0) ? 999 : (uint8_t)P[pos - 1];
        uint64_t a2_key = slice_h('A', A, 2);

        int ch = (uint8_t)P[pos];
        int o = 1;
        for (int bit = 6; bit >= 0; bit--) {
            int b = (ch >> bit) & 1;
            uint64_t wk[3] = { (uint64_t)o, d_key, a2_key * 131 + o };
            double* ws[3];
            for (int wi = 0; wi < 3; wi++) ws[wi] = get_w(wi, wk[wi]);

            char obuf[4]; int olen = 0;
            if (o >= 100) { obuf[0]='0'+o/100; obuf[1]='0'+(o/10)%10; obuf[2]='0'+o%10; olen=3; }
            else if (o >= 10) { obuf[0]='0'+o/10; obuf[1]='0'+o%10; olen=2; }
            else { obuf[0]='0'+o; olen=1; }

            double t = 1.0, q[12];
            uint32_t idxs[12];
            for (int j = 0; j < nctx; j++) {
                uint64_t hk;
                bool is_nan7 = (j == 7 && pos >= 1 && pos < 4);
                if (j < 10) {
                    hk = is_nan7 ? fnv1a("NaN", 3) : fnv1a(obuf, olen, ctx_h[j]);
                } else {
                    // Match context!
                    string mk = "M";
                    if (match_ch >= 0) {
                        int m_pref = (match_ch | 128) >> (bit + 1);
                        int m_bit = (match_ch >> bit) & 1;
                        if (cfg.match_mode == 5) {
                            mk += to_string(m_bit);
                            mk += (char)('0' + bit);
                        } else if (m_pref == o) {
                            mk += "Y";
                            mk += (char)('0' + m_bit);
                            if (cfg.match_mode == 3 || cfg.match_mode == 4 || cfg.match_mode == 6) {
                                int lb = min(match_len, 8);
                                mk += (char)('0' + lb);
                            }
                        } else {
                            mk += "N";
                        }
                    } else {
                        mk += "X";
                    }
                    hk = fnv1a(mk.data(), mk.size());
                }
                uint32_t idx = G_TBL.lookup(hk);
                idxs[j] = idx;
                double c = is_nan7 ? 1.0 : ((double)(-bit_not_js(G_TBL.g0[idx])) / (double)(-bit_not_js(G_TBL.g1[idx])));
                for (int wi = 0; wi < 3; wi++) t *= pow(c, ws[wi][j]);
                q[j] = 1.0 - pow(c, -cfg.alpha);
            }
            double p = 1.0 / (1.0 + t);
            total_bits -= log2(b ? p : (1.0 - p));
            double err = b - p;

            double lrs[3];
            for (int wi = 0; wi < 3; wi++) {
                if (cfg.lr_mode == 0) lrs[wi] = cfg.lr;
                else if (cfg.lr_mode == 1) { int c = ++wcnt[wi][wk[wi]]; lrs[wi] = cfg.lr * pow(c, cfg.lr_p); }
                else if (cfg.lr_mode == 2) { int c = ++wcnt[wi][wk[wi]]; lrs[wi] = cfg.lr + cfg.lr_b * c; }
                else if (cfg.lr_mode == 3) { lrs[wi] = cfg.lr * pow((double)(pos + 1), cfg.lr_p); }
                else if (cfg.lr_mode == 4) { lrs[wi] = cfg.lr + cfg.lr_b * (double)pos; }
                else if (cfg.lr_mode == 5) { lrs[wi] = cfg.lr_arr[wi]; }
                else if (cfg.lr_mode == 6) {
                    // incremented per j inside loop below
                    lrs[wi] = 0;
                } else if (cfg.lr_mode == 7) {
                    lrs[wi] = 0;
                }
            }

            for (int j = 0; j < nctx; j++) {
                for (int wi = 0; wi < 3; wi++) {
                    double lr_use = lrs[wi];
                    if (cfg.lr_mode == 6) { int c = ++wcnt[wi][wk[wi]]; lr_use = cfg.lr * pow(c, cfg.lr_p); }
                    else if (cfg.lr_mode == 7) { int c = ++wcnt[wi][wk[wi]]; lr_use = cfg.lr + cfg.lr_b * c; }
                    ws[wi][j] = ws[wi][j] * cfg.w_decay - err * q[j] / lr_use;
                }
                uint32_t idx = idxs[j];
                if (b) { G_TBL.g1[idx] = cfg.win_add - bit_not_js(G_TBL.g1[idx] * cfg.win_mul); G_TBL.g0[idx] *= cfg.lose_mul; }
                else   { G_TBL.g0[idx] = cfg.win_add - bit_not_js(G_TBL.g0[idx] * cfg.win_mul); G_TBL.g1[idx] *= cfg.lose_mul; }
            }
            o += o + b;
        }
        if (cfg.match_mode > 0) {
            for (int k = 2; k <= 8; k++)
                if ((int)pos >= k) lastK[k][fnv1a(P.data() + pos - k, k)] = (int)pos;
        }
        D -= (o == 169) - (o == 168); D_empty = false;
    }
    return total_bits / log2(142.0);
}

int main() {
    ifstream ifs("src/prog.js");
    stringstream ss; ss << ifs.rdbuf();
    string P = ss.str();

    Cfg base;
    double b0 = eval_cfg(P, base);
    printf("baseline: %.2f\n\n", b0);

    printf("=== 1. Bit-level Match Model ===\n");
    for (int m = 1; m <= 6; m++) {
        Cfg c = base; c.match_mode = m;
        double v = eval_cfg(P, c);
        printf("match_mode=%d  %.2f (%+.2f)\n", m, v, v - b0);
    }

    printf("\n=== 2. Global pos LR schedule ===\n");
    for (double lr : {2.0, 3.0, 4.0, 5.0}) {
        for (double p : {0.1, 0.15, 0.2, 0.25}) {
            Cfg c = base; c.lr_mode = 3; c.lr = lr; c.lr_p = p;
            double v = eval_cfg(P, c);
            if (v < b0 - 3) printf("global pow: %.1f * pos^%.2f -> %.2f (%+.2f)\n", lr, p, v, v - b0);
        }
    }
    for (double a : {4.0, 5.0, 6.0, 7.0}) {
        for (double b : {0.0005, 0.001, 0.002, 0.003, 0.005}) {
            Cfg c = base; c.lr_mode = 4; c.lr = a; c.lr_b = b;
            double v = eval_cfg(P, c);
            if (v < b0 - 3) printf("global lin: %.1f + %.4f*pos -> %.2f (%+.2f)\n", a, b, v, v - b0);
        }
    }

    printf("\n=== 3. Per-weight-set adaptive LR ===\n");
    double best_p = 1e9;
    for (double lr : {1.5, 2.0, 2.5, 3.0, 3.5, 4.0, 4.5, 5.0}) {
        for (double p : {0.12, 0.15, 0.18, 0.2, 0.22, 0.25, 0.3}) {
            Cfg c = base; c.lr_mode = 1; c.lr = lr; c.lr_p = p;
            double v = eval_cfg(P, c);
            if (v < best_p) { best_p = v; printf("per-w pow: %.2f * cnt^%.2f -> %.2f (%+.2f)\n", lr, p, v, v - b0); }
        }
    }
    double best_l = 1e9;
    for (double a : {3.0, 4.0, 5.0, 6.0, 7.0}) {
        for (double b : {0.002, 0.005, 0.01, 0.015, 0.02, 0.03}) {
            Cfg c = base; c.lr_mode = 2; c.lr = a; c.lr_b = b;
            double v = eval_cfg(P, c);
            if (v < best_l) { best_l = v; printf("per-w lin: %.1f + %.4f*cnt -> %.2f (%+.2f)\n", a, b, v, v - b0); }
        }
    }
    // cnt10 (updated inside x.map, i.e., 10x per bit!)
    double best_c10 = 1e9;
    for (double lr : {1.0, 1.5, 2.0, 2.5, 3.0}) {
        for (double p : {0.15, 0.2, 0.25, 0.3}) {
            Cfg c = base; c.lr_mode = 6; c.lr = lr; c.lr_p = p;
            double v = eval_cfg(P, c);
            if (v < best_c10) { best_c10 = v; printf("cnt10 pow: %.2f * cnt10^%.2f -> %.2f (%+.2f)\n", lr, p, v, v - b0); }
        }
    }
    double best_c10l = 1e9;
    for (double a : {3.0, 4.0, 5.0, 6.0, 7.0}) {
        for (double b : {0.0005, 0.001, 0.0015, 0.002, 0.003}) {
            Cfg c = base; c.lr_mode = 7; c.lr = a; c.lr_b = b;
            double v = eval_cfg(P, c);
            if (v < best_c10l) { best_c10l = v; printf("cnt10 lin: %.1f + %.4f*cnt10 -> %.2f (%+.2f)\n", a, b, v, v - b0); }
        }
    }

    printf("\n=== 4. Separate fixed LR per weight set ===\n");
    for (double l0 : {6.0, 9.0, 12.0, 15.0})
    for (double l1 : {6.0, 9.0, 12.0, 15.0})
    for (double l2 : {4.0, 6.0, 9.0, 12.0}) {
        Cfg c = base; c.lr_mode = 5; c.lr_arr[0]=l0; c.lr_arr[1]=l1; c.lr_arr[2]=l2;
        double v = eval_cfg(P, c);
        if (v < b0 - 2.0) printf("lr=(%.0f,%.0f,%.0f) -> %.2f (%+.2f)\n", l0, l1, l2, v, v - b0);
    }

    printf("\n=== 5. Weight decay ===\n");
    for (double wd : {0.9999, 0.9995, 0.999, 0.998, 0.995, 0.99}) {
        Cfg c = base; c.w_decay = wd;
        double v = eval_cfg(P, c);
        printf("w_decay=%.4f -> %.2f (%+.2f)\n", wd, v, v - b0);
    }

    printf("\n=== 6. Hyperparameter coordinate descent on baseline ===\n");
    Cfg best = base; double bv = b0;
    for (int round = 0; round < 2; round++) {
        for (double x : {0.05, 0.06, 0.07, 0.08, 0.09, 0.1, 0.11, 0.12}) {
            Cfg c = best; c.init[0]=c.init[1]=c.init[2]=x;
            double v = eval_cfg(P, c);
            if (v < bv) { bv = v; best = c; printf("init=%.2f -> %.2f (%+.2f)\n", x, bv, bv - b0); }
        }
        for (double a : {0.05, 0.08, 0.1, 0.12, 0.15, 0.2, 0.25}) {
            for (double lr : {5.0, 6.0, 7.0, 8.0, 9.0, 10.0, 12.0, 15.0, 18.0, 22.0}) {
                Cfg c = best; c.alpha = a; c.lr = lr;
                double v = eval_cfg(P, c);
                if (v < bv) { bv = v; best = c; printf("alpha=%.2f lr=%.1f -> %.2f (%+.2f)\n", a, lr, bv, bv - b0); }
            }
        }
        for (double wa : {4.0, 5.0, 6.0, 7.0, 8.0, 9.0})
        for (double wm : {0.72, 0.76, 0.78, 0.8, 0.82, 0.85, 0.88})
        for (double lm : {0.88, 0.9, 0.91, 0.92, 0.93, 0.94, 0.95}) {
            Cfg c = best; c.win_add = wa; c.win_mul = wm; c.lose_mul = lm;
            double v = eval_cfg(P, c);
            if (v < bv) { bv = v; best = c; printf("wa=%.0f wm=%.2f lm=%.2f -> %.2f (%+.2f)\n", wa, wm, lm, bv, bv - b0); }
        }
    }
    return 0;
}
