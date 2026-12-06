// Sweep adaptive LR (global i, per-wset q.push(1)^p, linear, + 4th weight set + hyperparams)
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
    double init = 0.08;
    double alpha = 0.1;
    double win_add = 6.0;
    double win_mul = 0.8;
    double lose_mul = 0.92;
    // mode:
    // 0: fixed lr = a
    // 1: q.push(1)^p * a   (q starts length 10, pushed on each j -> 11, 12, ...)
    // 2: a + q.push(1) * b
    // 3: global approx i (5 + pos*0.303): a * i^p
    // 4: global approx i: a + b * i
    // 5: q.push(1) ONCE per bit (starts 10 -> 11, 12, ...): a * len^p
    // 6: q.push(1) ONCE per bit: a + b * len
    int mode = 0;
    double a = 9.0, b = 0.0, p = 0.0;
    int w4 = 0; // 0=none, 1=a3+D+o, 2=A3+o, 3=s2, 4=D+o, 5=a3+D, 6=s2+o, 7=A2, 8=d+o, 9=A4+o
    int extra_ctx = 0; // 0=none, 1=s6, 2=col, 3=match2, 4=match3
};

double eval_cfg(const string& P, const Cfg& cfg) {
    G_TBL.clear();
    const size_t N = P.size();
    string A(N, 0);
    for (size_t i = 0; i < N; i++) A[i] = cls_char(P[i]);

    int nw = cfg.w4 ? 4 : 3;
    unordered_map<uint64_t, array<double, 10>> wm[4];
    unordered_map<uint64_t, int> wlen[4];

    auto get_w = [&](int wi, uint64_t k) -> double* {
        auto it = wm[wi].find(k);
        if (it == wm[wi].end()) {
            array<double, 10> a; a.fill(cfg.init);
            it = wm[wi].emplace(k, a).first;
            wlen[wi][k] = 10;
        }
        return it->second.data();
    };

    int D = 0; bool D_empty = true;
    double total_bits = 0.0;
    char buf[128];
    uint64_t ctx_h[10];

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

        uint64_t d_key = (pos == 0) ? 999 : (uint8_t)P[pos - 1];
        uint64_t a2_key = slice_h('A', A, 2);
        uint64_t a3_key = slice_h('B', A, 3);
        uint64_t a4_key = slice_h('C', A, 4);
        uint64_t s2_key = slice_h('S', P, 2);
        uint64_t a1_key = (pos < 4) ? 999 : (uint8_t)A[pos - 1];
        double approx_i = 5.0 + pos * 0.303;

        int ch = (uint8_t)P[pos];
        int o = 1;
        for (int bit = 6; bit >= 0; bit--) {
            int b = (ch >> bit) & 1;
            uint64_t wk[4];
            wk[0] = (uint64_t)o;
            wk[1] = d_key;
            wk[2] = a2_key * 131 + o;
            if (cfg.w4 == 1) wk[3] = (a1_key * 200 + (D + 100)) * 131 + o;
            else if (cfg.w4 == 2) wk[3] = a3_key * 131 + o;
            else if (cfg.w4 == 3) wk[3] = s2_key;
            else if (cfg.w4 == 4) wk[3] = (uint64_t)(D + 100) * 131 + o;
            else if (cfg.w4 == 5) wk[3] = a1_key * 200 + (D + 100);
            else if (cfg.w4 == 6) wk[3] = s2_key * 131 + o;
            else if (cfg.w4 == 7) wk[3] = a2_key;
            else if (cfg.w4 == 8) wk[3] = d_key * 131 + o;
            else if (cfg.w4 == 9) wk[3] = a4_key * 131 + o;

            double* ws[4];
            for (int wi = 0; wi < nw; wi++) ws[wi] = get_w(wi, wk[wi]);

            char obuf[4]; int olen = 0;
            if (o >= 100) { obuf[0]='0'+o/100; obuf[1]='0'+(o/10)%10; obuf[2]='0'+o%10; olen=3; }
            else if (o >= 10) { obuf[0]='0'+o/10; obuf[1]='0'+o%10; olen=2; }
            else { obuf[0]='0'+o; olen=1; }

            double t = 1.0, q[10];
            uint32_t idxs[10];
            for (int j = 0; j < 10; j++) {
                bool is_nan7 = (j == 7 && pos >= 1 && pos < 4);
                uint64_t hk = is_nan7 ? fnv1a("NaN", 3) : fnv1a(obuf, olen, ctx_h[j]);
                uint32_t idx = G_TBL.lookup(hk);
                idxs[j] = idx;
                double c = is_nan7 ? 1.0 : ((double)(-bit_not_js(G_TBL.g0[idx])) / (double)(-bit_not_js(G_TBL.g1[idx])));
                for (int wi = 0; wi < nw; wi++) t *= pow(c, ws[wi][j]);
                q[j] = 1.0 - pow(c, -cfg.alpha);
            }
            double p = 1.0 / (1.0 + t);
            total_bits -= log2(b ? p : (1.0 - p));
            double err = b - p;

            double lrs[4];
            if (cfg.mode == 5 || cfg.mode == 6) {
                for (int wi = 0; wi < nw; wi++) {
                    int L = ++wlen[wi][wk[wi]];
                    lrs[wi] = (cfg.mode == 5) ? (cfg.a * pow(L, cfg.p)) : (cfg.a + cfg.b * L);
                }
            }
            for (int j = 0; j < 10; j++) {
                for (int wi = 0; wi < nw; wi++) {
                    double lr = cfg.a;
                    if (cfg.mode == 1) { int L = ++wlen[wi][wk[wi]]; lr = cfg.a * pow(L, cfg.p); }
                    else if (cfg.mode == 2) { int L = ++wlen[wi][wk[wi]]; lr = cfg.a + cfg.b * L; }
                    else if (cfg.mode == 3) { lr = cfg.a * pow(approx_i, cfg.p); }
                    else if (cfg.mode == 4) { lr = cfg.a + cfg.b * approx_i; }
                    else if (cfg.mode == 5 || cfg.mode == 6) { lr = lrs[wi]; }
                    ws[wi][j] -= err * q[j] / lr;
                }
                uint32_t idx = idxs[j];
                if (b) { G_TBL.g1[idx] = cfg.win_add - bit_not_js(G_TBL.g1[idx] * cfg.win_mul); G_TBL.g0[idx] *= cfg.lose_mul; }
                else   { G_TBL.g0[idx] = cfg.win_add - bit_not_js(G_TBL.g0[idx] * cfg.win_mul); G_TBL.g1[idx] *= cfg.lose_mul; }
            }
            o += o + b;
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

    printf("=== A. Global i^p with a=1 (absorb into alpha!) ===\n");
    for (double al : {0.02, 0.03, 0.04, 0.05, 0.06, 0.08, 0.1})
    for (double p : {0.1, 0.15, 0.2, 0.25, 0.3, 0.35}) {
        Cfg c = base; c.mode = 3; c.alpha = al; c.a = 1.0; c.p = p;
        double v = eval_cfg(P, c);
        if (v < b0 - 4.0) printf("alpha=%.2f i^%.2f -> %.2f (%+.2f)\n", al, p, v, v - b0);
    }

    printf("\n=== B. q.push(1)^p with a=1 (absorb into alpha!) ===\n");
    double bestB = 1e9;
    Cfg bestBcfg;
    for (double al : {0.02, 0.03, 0.04, 0.05, 0.06, 0.07, 0.08, 0.09, 0.1})
    for (double p : {0.2, 0.25, 0.3, 0.35, 0.4, 0.45, 0.5}) {
        Cfg c = base; c.mode = 1; c.alpha = al; c.a = 1.0; c.p = p;
        double v = eval_cfg(P, c);
        if (v < b0 - 11.5) printf("push10: alpha=%.2f L^%.2f -> %.2f (%+.2f)\n", al, p, v, v - b0);
        if (v < bestB) { bestB = v; bestBcfg = c; }
    }
    printf("BEST B (push10 a=1): alpha=%.2f L^%.2f -> %.2f (%+.2f)\n", bestBcfg.alpha, bestBcfg.p, bestB, bestB - b0);

    printf("\n=== C. q.push(1) linear: a + b*L ===\n");
    for (double a : {5.0, 6.0, 7.0, 8.0, 9.0})
    for (double b : {0.0003, 0.0005, 0.0007, 0.001, 0.0015, 0.002}) {
        Cfg c = base; c.mode = 2; c.a = a; c.b = b;
        double v = eval_cfg(P, c);
        if (v < b0 - 12.0) printf("push10 lin: %.1f + %.4f*L -> %.2f (%+.2f)\n", a, b, v, v - b0);
    }

    printf("\n=== D. q.push(1) ONCE per bit (mode 5, a=1) ===\n");
    for (double al : {0.02, 0.03, 0.04, 0.05, 0.06, 0.08})
    for (double p : {0.2, 0.25, 0.3, 0.35, 0.4}) {
        Cfg c = base; c.mode = 5; c.alpha = al; c.a = 1.0; c.p = p;
        double v = eval_cfg(P, c);
        if (v < b0 - 12.0) printf("push1: alpha=%.2f L^%.2f -> %.2f (%+.2f)\n", al, p, v, v - b0);
    }

    printf("\n=== E. Best B + 4th weight set ===\n");
    const char* w4n[] = {"none","a3+D+o","A3+o","s2","D+o","a3+D","s2+o","A2","d+o","A4+o"};
    for (int w4 = 1; w4 <= 9; w4++) {
        for (double ini : {0.05, 0.06, 0.08}) {
            Cfg c = bestBcfg; c.w4 = w4; c.init = ini;
            double v = eval_cfg(P, c);
            if (v < bestB - 1.5) printf("w4=%-8s init=%.2f -> %.2f (%+.2f vs base, %+.2f vs bestB)\n", w4n[w4], ini, v, v - b0, v - bestB);
        }
    }

    printf("\n=== F. Best B + init/win/lose retune ===\n");
    Cfg cur = bestBcfg; double cv = bestB;
    for (double ini : {0.04, 0.05, 0.06, 0.07, 0.08, 0.09, 0.1}) {
        Cfg c = cur; c.init = ini;
        double v = eval_cfg(P, c);
        if (v < cv) { cv = v; cur = c; printf("init=%.2f -> %.2f (%+.2f)\n", ini, cv, cv - b0); }
    }
    for (double wa : {5.0, 6.0, 7.0, 8.0})
    for (double wm : {0.75, 0.8, 0.82, 0.85})
    for (double lm : {0.9, 0.92, 0.93, 0.94}) {
        Cfg c = cur; c.win_add = wa; c.win_mul = wm; c.lose_mul = lm;
        double v = eval_cfg(P, c);
        if (v < cv) { cv = v; cur = c; printf("wa=%.0f wm=%.2f lm=%.2f -> %.2f (%+.2f)\n", wa, wm, lm, cv, cv - b0); }
    }
    return 0;
}
