// TEST RADICAL WEIGHT SETS: x (all 10 ctx+o!), z (all 10 ctx!), x+z (all 20!), subsets of x & z, WITH adaptive LR!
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

// Each weight key is encoded as:
// 0..9:   x[k] = j+z[k]+o
// 10..19: z[k] = k+z[k] (without o)
// 20:     [A2, o]
// 21:     [A2]
// 22:     [A3, o]
// 23:     [A3]

double eval_multi(const string& P, const vector<int>& wkeys, bool adapt, double alpha, double p_exp, double init, double lr_fixed = 9.0, double lm = 0.90) {
    G_TBL.clear();
    const size_t N = P.size();
    string A(N, 0);
    for (size_t i = 0; i < N; i++) A[i] = cls_char(P[i]);

    int nw = (int)wkeys.size();
    vector<unordered_map<uint64_t, array<double, 10>>> wmap(nw);
    vector<unordered_map<uint64_t, int>> wlen(nw);

    auto get_w = [&](int wi, uint64_t k) -> double* {
        auto it = wmap[wi].find(k);
        if (it == wmap[wi].end()) {
            array<double, 10> a; a.fill(init);
            it = wmap[wi].emplace(k, a).first;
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

        uint64_t a2_key = slice_h('A', A, 2);
        uint64_t a3_key = slice_h('B', A, 3);

        int ch = (uint8_t)P[pos];
        int o = 1;
        for (int bit = 6; bit >= 0; bit--) {
            int b = (ch >> bit) & 1;

            char obuf[4]; int olen = 0;
            if (o >= 100) { obuf[0]='0'+o/100; obuf[1]='0'+(o/10)%10; obuf[2]='0'+o%10; olen=3; }
            else if (o >= 10) { obuf[0]='0'+o/10; obuf[1]='0'+o%10; olen=2; }
            else { obuf[0]='0'+o; olen=1; }

            uint64_t xh[10];
            for (int j = 0; j < 10; j++) {
                bool is_nan7 = (j == 7 && pos >= 1 && pos < 4);
                xh[j] = is_nan7 ? fnv1a("NaN", 3) : fnv1a(obuf, olen, ctx_h[j]);
            }

            uint64_t wk[24];
            double* ws[24];
            for (int wi = 0; wi < nw; wi++) {
                int t = wkeys[wi];
                uint64_t k = 0;
                if (t < 10) k = xh[t];
                else if (t < 20) k = ctx_h[t - 10];
                else if (t == 20) k = a2_key * 131 + o;
                else if (t == 21) k = a2_key;
                else if (t == 22) k = a3_key * 131 + o;
                else if (t == 23) k = a3_key;
                wk[wi] = k;
                ws[wi] = get_w(wi, k);
            }

            double t = 1.0, q[10];
            uint32_t idxs[10];
            for (int j = 0; j < 10; j++) {
                bool is_nan7 = (j == 7 && pos >= 1 && pos < 4);
                uint32_t idx = G_TBL.lookup(xh[j]);
                idxs[j] = idx;
                double c = is_nan7 ? 1.0 : ((double)(-bit_not_js(G_TBL.g0[idx])) / (double)(-bit_not_js(G_TBL.g1[idx])));
                double wsum = 0.0;
                for (int wi = 0; wi < nw; wi++) wsum += ws[wi][j];
                t *= pow(c, wsum);
                q[j] = 1.0 - pow(c, -alpha);
            }
            double p = 1.0 / (1.0 + t);
            total_bits -= log2(b ? p : (1.0 - p));
            double err = b - p;

            for (int j = 0; j < 10; j++) {
                for (int wi = 0; wi < nw; wi++) {
                    double lr = adapt ? pow(++wlen[wi][wk[wi]], p_exp) : lr_fixed;
                    ws[wi][j] -= err * q[j] / lr;
                }
                uint32_t idx = idxs[j];
                if (b) { G_TBL.g1[idx] = 6.0 - bit_not_js(G_TBL.g1[idx] * 0.8); G_TBL.g0[idx] *= lm; }
                else   { G_TBL.g0[idx] = 6.0 - bit_not_js(G_TBL.g0[idx] * 0.8); G_TBL.g1[idx] *= lm; }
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

    vector<pair<string, vector<int>>> tests = {
        {"w = x (all 10 x[j])",            {0,1,2,3,4,5,6,7,8,9}},
        {"w = [x[0],...z] (11)",           {0,10,11,12,13,14,15,16,17,18,19}},
        {"w = [...x,...z] (20)",           {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19}},
        {"w = [x[0],x[6],x[7],...z]",      {0,6,7,10,11,12,13,14,15,16,17,18,19}},
        {"w = [...x.slice(5),x[0],z[1]]",  {0,5,6,7,8,9,11}},
        {"w = [...x.slice(5),...z.slice(5),x[0],z[1]]", {0,5,6,7,8,9,11,15,16,17,18,19}},
        {"w = [x[0],z[1],...x.slice(5)]",  {0,11,5,6,7,8,9}},
        {"w = [x[0],z[1],...z.slice(5)]",  {0,11,15,16,17,18,19}},
        {"w = [x[0],z[1],x[6],x[7]]",      {0,11,6,7}},
        {"w = [x[0],z[1],x[6],x[7],z[5]]", {0,11,6,7,15}},
        {"w = [x[0],z[1],A2+o,A3,x[7]]",   {0,11,20,23,7}},
        {"w = [x[0],z[1],A2+o,A2,x[7],z[5]]",{0,11,20,21,7,15}},
        {"w = [x[0],z[1],A2+o,A3,x[7],z[5]]",{0,11,20,23,7,15}},
    };

    printf("=== WITH FIXED LR (no push! Saves 10-22 bytes of code!) ===\n");
    for (auto& [nm, ws] : tests) {
        double best = 1e9, ba = 0, blr = 0, bini = 0;
        double ini = 0.24 / ws.size();
        for (double lr : {9.0, 12.0, 16.0, 22.0, 30.0, 40.0}) {
            double v = eval_multi(P, ws, false, 0.1, 0.0, ini, lr, 0.92);
            if (v < best) { best = v; blr = lr; bini = ini; }
        }
        printf("%-45s -> %.2f (%+.2f) [lr=%.0f ini=%.3f]\n", nm.c_str(), best, best - 2763.68, blr, bini);
    }

    printf("\n=== WITH ADAPTIVE q.push(1)^p ===\n");
    for (auto& [nm, ws] : tests) {
        double best = 1e9, ba = 0, bp = 0, bini = 0;
        double ini = 0.24 / ws.size();
        for (double al : {0.02, 0.03, 0.04, 0.05, 0.06})
        for (double pe : {0.25, 0.30, 0.35}) {
            double v = eval_multi(P, ws, true, al, pe, ini, 9.0, 0.90);
            if (v < best) { best = v; ba = al; bp = pe; bini = ini; }
        }
        printf("%-45s -> %.2f (%+.2f) [a=%.2f p=%.2f ini=%.3f]\n", nm.c_str(), best, best - 2763.68, ba, bp, bini);
    }
    return 0;
}
