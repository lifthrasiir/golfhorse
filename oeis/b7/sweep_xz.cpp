// Sweep contexts + hyperparameters for the breakthrough w = [...x, ...z] architecture!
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
    CntTable() { memset(keys, 0, sizeof(keys)); touched.reserve(200000); }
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

// Context catalog:
// 0: ''
// 1: d = s.slice(-1)
// 2: s.slice(-2)
// 3: s.slice(-3)
// 4: s.slice(-5)
// 5: A.match(/0*.?.?0*$/)
// 6: a = A.slice(-4)
// 7: a[3] + D
// 8: s.match(/\w*$/)
// 9: A.slice(-8)
// 10: A.slice(-2)
// 11: A.slice(-3)
// 12: A.slice(-1) (or a[3])
// 13: D
// 14: s.slice(-4)
// 15: s.slice(-6)
// 16: A.slice(-6)
// 17: A.slice(-12)

double eval_xz(const string& P, const vector<int>& ctxs, double alpha, double lr, double init,
               double wa=6.0, double wm=0.8, double lm=0.92, bool adapt=false, double p_exp=0.0) {
    G_TBL.clear();
    const size_t N = P.size();
    string A(N, 0);
    for (size_t i = 0; i < N; i++) A[i] = cls_char(P[i]);

    int nc = (int)ctxs.size();
    int nw = 2 * nc; // w = [...x, ...z]
    vector<unordered_map<uint64_t, array<double, 14>>> wmap(nw);
    vector<unordered_map<uint64_t, int>> wlen(nw);

    auto get_w = [&](int wi, uint64_t k) -> double* {
        auto it = wmap[wi].find(k);
        if (it == wmap[wi].end()) {
            array<double, 14> a; a.fill(init);
            it = wmap[wi].emplace(k, a).first;
            wlen[wi][k] = nc;
        }
        return it->second.data();
    };

    int D = 0; bool D_empty = true;
    double total_bits = 0.0;
    char buf[128];

    for (size_t pos = 0; pos < N; pos++) {
        auto slice_h = [&](char tag, const string& S, size_t k) {
            size_t len = min(k, pos);
            buf[0] = tag; memcpy(buf + 1, S.data() + pos - len, len);
            return fnv1a(buf, 1 + len);
        };

        uint64_t zh[14];
        bool is_nan7_idx[14];
        for (int ci = 0; ci < nc; ci++) {
            int c = ctxs[ci];
            char tag = (char)('A' + ci);
            is_nan7_idx[ci] = (c == 7 && pos >= 1 && pos < 4);
            if (c == 0) zh[ci] = fnv1a(&tag, 1);
            else if (c == 1) zh[ci] = slice_h(tag, P, 1);
            else if (c == 2) zh[ci] = slice_h(tag, P, 2);
            else if (c == 3) zh[ci] = slice_h(tag, P, 3);
            else if (c == 4) zh[ci] = slice_h(tag, P, 5);
            else if (c == 5) {
                int i = (int)pos;
                while (i > 0 && A[i - 1] == '0') i--;
                if (i > 0 && A[i - 1] != '\n') i--;
                if (i > 0 && A[i - 1] != '\n' && A[i - 1] != '0') i--;
                while (i > 0 && A[i - 1] == '0') i--;
                zh[ci] = fnv1a(A.data() + i, pos - i, fnv1a(&tag, 1));
            }
            else if (c == 6) zh[ci] = slice_h(tag, A, 4);
            else if (c == 7) {
                string s7(1, tag);
                if (pos < 4) s7 += D_empty ? "undefined" : "NaN";
                else { s7 += A[pos - 1]; if (!D_empty) s7 += to_string(D); }
                zh[ci] = fnv1a(s7.data(), s7.size());
            }
            else if (c == 8) {
                int i = (int)pos;
                while (i > 0 && is_word(P[i - 1])) i--;
                zh[ci] = fnv1a(P.data() + i, pos - i, fnv1a(&tag, 1));
            }
            else if (c == 9) zh[ci] = slice_h(tag, A, 8);
            else if (c == 10) zh[ci] = slice_h(tag, A, 2);
            else if (c == 11) zh[ci] = slice_h(tag, A, 3);
            else if (c == 12) zh[ci] = slice_h(tag, A, 1);
            else if (c == 13) { string s(1, tag); if (!D_empty) s += to_string(D); zh[ci] = fnv1a(s.data(), s.size()); }
            else if (c == 14) zh[ci] = slice_h(tag, P, 4);
            else if (c == 15) zh[ci] = slice_h(tag, P, 6);
            else if (c == 16) zh[ci] = slice_h(tag, A, 6);
            else if (c == 17) zh[ci] = slice_h(tag, A, 12);
        }

        int ch = (uint8_t)P[pos];
        int o = 1;
        for (int bit = 6; bit >= 0; bit--) {
            int b = (ch >> bit) & 1;
            char obuf[4]; int olen = 0;
            if (o >= 100) { obuf[0]='0'+o/100; obuf[1]='0'+(o/10)%10; obuf[2]='0'+o%10; olen=3; }
            else if (o >= 10) { obuf[0]='0'+o/10; obuf[1]='0'+o%10; olen=2; }
            else { obuf[0]='0'+o; olen=1; }

            uint64_t xh[14];
            double* ws[28];
            uint64_t wk[28];
            for (int j = 0; j < nc; j++) {
                xh[j] = is_nan7_idx[j] ? fnv1a("NaN", 3) : fnv1a(obuf, olen, zh[j]);
                wk[j] = xh[j];
                ws[j] = get_w(j, wk[j]);
                wk[nc + j] = zh[j];
                ws[nc + j] = get_w(nc + j, wk[nc + j]);
            }

            double t = 1.0, q[14];
            uint32_t idxs[14];
            for (int j = 0; j < nc; j++) {
                uint32_t idx = G_TBL.lookup(xh[j]);
                idxs[j] = idx;
                double c = is_nan7_idx[j] ? 1.0 : ((double)(-bit_not_js(G_TBL.g0[idx])) / (double)(-bit_not_js(G_TBL.g1[idx])));
                double wsum = 0.0;
                for (int wi = 0; wi < nw; wi++) wsum += ws[wi][j];
                t *= pow(c, wsum);
                q[j] = 1.0 - pow(c, -alpha);
            }
            double p = 1.0 / (1.0 + t);
            total_bits -= log2(b ? p : (1.0 - p));
            double err = b - p;

            for (int j = 0; j < nc; j++) {
                for (int wi = 0; wi < nw; wi++) {
                    double lru = adapt ? pow(++wlen[wi][wk[wi]], p_exp) : lr;
                    ws[wi][j] -= err * q[j] / lru;
                }
                uint32_t idx = idxs[j];
                if (b) { G_TBL.g1[idx] = wa - bit_not_js(G_TBL.g1[idx] * wm); G_TBL.g0[idx] *= lm; }
                else   { G_TBL.g0[idx] = wa - bit_not_js(G_TBL.g0[idx] * wm); G_TBL.g1[idx] *= lm; }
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

    vector<int> base10 = {0,1,2,3,4,5,6,7,8,9};

    printf("=== 1. Sweep lr & init & alpha on base10 [...x,...z] ===\n");
    double best1 = 1e9, ba=0.1, blr=30, bini=0.01;
    for (double ini : {0.005, 0.008, 0.01, 0.012, 0.015, 0.02})
    for (double lr : {16.0, 20.0, 24.0, 28.0, 32.0, 36.0, 40.0}) {
        double v = eval_xz(P, base10, 0.1, lr, ini, 6.0, 0.8, 0.92);
        if (v < best1) { best1 = v; blr = lr; bini = ini; printf("ini=%.3f lr=%.0f -> %.2f (%+.2f)\n", ini, lr, v, v - 2763.68); }
    }
    for (double al : {0.03, 0.04, 0.05, 0.06, 0.08, 0.1, 0.12, 0.15, 0.2})
    for (double lr : {8.0, 9.0, 12.0, 16.0, 20.0, 25.0, 30.0, 40.0, 50.0}) {
        double v = eval_xz(P, base10, al, lr, bini, 6.0, 0.8, 0.92);
        if (v < best1) { best1 = v; ba = al; blr = lr; printf("al=%.2f lr=%.0f -> %.2f (%+.2f)\n", al, lr, v, v - 2763.68); }
    }
    // Also test absorbing lr completely: lr=1, small alpha!
    for (double al : {0.002, 0.003, 0.004, 0.005, 0.006}) {
        double v = eval_xz(P, base10, al, 1.0, bini, 6.0, 0.8, 0.92);
        printf("NO-DIV al=%.3f lr=1 -> %.2f (%+.2f)\n", al, v, v - 2763.68);
    }

    printf("\n=== 2. Add/replace contexts in z (w=[...x,...z]) ===\n");
    auto test_ctxs = [&](string nm, vector<int> cs) {
        double best = 1e9, lr_b = 0;
        for (double lr : {20.0, 28.0, 35.0, 45.0}) {
            double v = eval_xz(P, cs, 0.1, lr, bini, 6.0, 0.8, 0.92);
            if (v < best) { best = v; lr_b = lr; }
        }
        printf("%-30s -> %.2f (%+.2f vs 2763.68, %+.2f vs base10) [lr=%.0f]\n",
               nm.c_str(), best, best - 2763.68, best - best1, lr_b);
    };
    test_ctxs("base10 + A2",       {0,1,2,3,4,5,6,7,8,9,10});
    test_ctxs("base10 + A3",       {0,1,2,3,4,5,6,7,8,9,11});
    test_ctxs("base10 + A2 + A3",  {0,1,2,3,4,5,6,7,8,9,10,11});
    test_ctxs("base10 + A1",       {0,1,2,3,4,5,6,7,8,9,12});
    test_ctxs("base10 + D",        {0,1,2,3,4,5,6,7,8,9,13});
    test_ctxs("base10 + s4",       {0,1,2,3,4,5,6,7,8,9,14});
    test_ctxs("base10 + s6",       {0,1,2,3,4,5,6,7,8,9,15});
    test_ctxs("base10 + A6",       {0,1,2,3,4,5,6,7,8,9,16});
    test_ctxs("base10 + A12",      {0,1,2,3,4,5,6,7,8,9,17});
    test_ctxs("base10 - s3 + A2",  {0,1,2,4,5,6,7,8,9,10});
    test_ctxs("base10 - s3 + A3",  {0,1,2,4,5,6,7,8,9,11});
    test_ctxs("base10 - s3",       {0,1,2,4,5,6,7,8,9});
    test_ctxs("base10 + A2 + A6",  {0,1,2,3,4,5,6,7,8,9,10,16});
    test_ctxs("base10 + A2 + s6",  {0,1,2,3,4,5,6,7,8,9,10,15});
    test_ctxs("base10 + A2 + A3 + s6",{0,1,2,3,4,5,6,7,8,9,10,11,15});

    printf("\n=== 3. Sweep wa, wm, lm on base10 + A2 ===\n");
    vector<int> c11 = {0,1,2,3,4,5,6,7,8,9,10};
    double best3 = 1e9;
    for (double wa : {5.0, 6.0, 7.0, 8.0})
    for (double wm : {0.75, 0.8, 0.82, 0.85})
    for (double lm : {0.88, 0.9, 0.92, 0.94}) {
        double v = eval_xz(P, c11, 0.1, 32.0, 0.01, wa, wm, lm);
        if (v < best3) { best3 = v; printf("A2 wa=%.0f wm=%.2f lm=%.2f -> %.2f (%+.2f)\n", wa, wm, lm, v, v - 2763.68); }
    }
    return 0;
}
