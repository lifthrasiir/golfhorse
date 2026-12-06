// Test weight-set combinations WITH per-weight-set adaptive LR (q.push(1)^p)!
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

// Weight key types:
// 0: -o
// 1: d
// 2: [A2, o]
// 3: [a, o]       (a = A.slice(-4), ALREADY COMPUTED!)
// 4: [d, o]       (d ALREADY COMPUTED!)
// 5: [a[3], o]
// 6: [a[3]+D, o]  (a[3]+D ALREADY COMPUTED!)
// 7: [D, o]
// 8: [A3, o]
// 9: [a]          (A.slice(-4), ALREADY COMPUTED!)
// 10: [A2]
// 11: [s2]
// 12: [s2, o]
// 13: [D]
// 14: [a[3]+D]
// 15: [z[5]]      (numre)
// 16: [z[5], o]
// 17: [z[8]]      (word)
// 18: [z[9]]      (A8)

const char* WK_NAME[] = {
    "-o","d","[A2,o]","[a,o]","[d,o]","[a3,o]","[a3+D,o]","[D,o]","[A3,o]",
    "[a]","[A2]","[s2]","[s2,o]","[D]","[a3+D]","[numre]","[numre,o]","[word]","[A8]"
};

double eval_ws(const string& P, const vector<int>& wkeys, bool adapt, double alpha, double p_exp, double init, double lm = 0.90) {
    G_TBL.clear();
    const size_t N = P.size();
    string A(N, 0);
    for (size_t i = 0; i < N; i++) A[i] = cls_char(P[i]);

    int nw = (int)wkeys.size();
    unordered_map<uint64_t, array<double, 10>> wm[6];
    unordered_map<uint64_t, int> wlen[6];

    auto get_w = [&](int wi, uint64_t k) -> double* {
        auto it = wm[wi].find(k);
        if (it == wm[wi].end()) {
            array<double, 10> a; a.fill(init);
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
        uint64_t a4_key = ctx_h[6];
        uint64_t s2_key = ctx_h[2];
        uint64_t a1_key = (pos < 4) ? 999 : (uint8_t)A[pos - 1];
        uint64_t a1D_key = ctx_h[7];
        uint64_t D_key = (uint64_t)(D + 100);

        int ch = (uint8_t)P[pos];
        int o = 1;
        for (int bit = 6; bit >= 0; bit--) {
            int b = (ch >> bit) & 1;
            uint64_t wk[6];
            double* ws[6];
            for (int wi = 0; wi < nw; wi++) {
                int t = wkeys[wi];
                uint64_t k = 0;
                if (t == 0) k = o;
                else if (t == 1) k = d_key;
                else if (t == 2) k = a2_key * 131 + o;
                else if (t == 3) k = a4_key * 131 + o;
                else if (t == 4) k = d_key * 131 + o;
                else if (t == 5) k = a1_key * 131 + o;
                else if (t == 6) k = a1D_key * 131 + o;
                else if (t == 7) k = D_key * 131 + o;
                else if (t == 8) k = a3_key * 131 + o;
                else if (t == 9) k = a4_key;
                else if (t == 10) k = a2_key;
                else if (t == 11) k = s2_key;
                else if (t == 12) k = s2_key * 131 + o;
                else if (t == 13) k = D_key;
                else if (t == 14) k = a1D_key;
                else if (t == 15) k = ctx_h[5];
                else if (t == 16) k = ctx_h[5] * 131 + o;
                else if (t == 17) k = ctx_h[8];
                else if (t == 18) k = ctx_h[9];
                wk[wi] = k;
                ws[wi] = get_w(wi, k);
            }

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
                q[j] = 1.0 - pow(c, -alpha);
            }
            double p = 1.0 / (1.0 + t);
            total_bits -= log2(b ? p : (1.0 - p));
            double err = b - p;

            for (int j = 0; j < 10; j++) {
                for (int wi = 0; wi < nw; wi++) {
                    double lr = adapt ? pow(++wlen[wi][wk[wi]], p_exp) : 9.0;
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

    double b0 = eval_ws(P, {0, 1, 2}, false, 0.1, 0.0, 0.08, 0.92);
    printf("BASELINE (fixed lr=9, [-o,d,[A2,o]]): %.2f\n\n", b0);

    // Test 3-weight sets with adapt (p=0.3, a=0.09, init=0.08, lm=0.9)
    printf("=== 3 weight sets WITH q.push(1)^.3 (a=.09, lm=.9) ===\n");
    for (int k3 : {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 14, 15, 16, 17, 18}) {
        double v = eval_ws(P, {0, 1, k3}, true, 0.09, 0.3, 0.08, 0.90);
        printf("[-o, d, %-9s] -> %.2f (%+.2f)\n", WK_NAME[k3], v, v - b0);
    }

    printf("\n=== 4 weight sets WITH q.push(1)^.3 (a=.08, init=.06, lm=.9) ===\n");
    vector<vector<int>> w4s = {
        {0, 1, 3, 4},   // -o, d, [a,o], [d,o]   (NO A.slice(-2)!! Saves 10 chars!)
        {0, 1, 3, 9},   // -o, d, [a,o], [a]     (NO A.slice(-2)!!)
        {0, 1, 4, 9},   // -o, d, [d,o], [a]     (NO A.slice(-2)!!)
        {0, 1, 3, 5},   // -o, d, [a,o], [a3,o]
        {0, 1, 4, 5},   // -o, d, [d,o], [a3,o]
        {0, 1, 4, 6},   // -o, d, [d,o], [a3+D,o]
        {0, 1, 3, 6},   // -o, d, [a,o], [a3+D,o]
        {0, 1, 4, 14},  // -o, d, [d,o], [a3+D]
        {0, 1, 3, 14},  // -o, d, [a,o], [a3+D]
        {0, 1, 4, 11},  // -o, d, [d,o], [s2]
        {0, 1, 3, 11},  // -o, d, [a,o], [s2]
        {0, 1, 4, 15},  // -o, d, [d,o], [numre]
        {0, 1, 3, 15},  // -o, d, [a,o], [numre]
        {0, 1, 2, 4},   // -o, d, [A2,o], [d,o]
        {0, 1, 2, 3},   // -o, d, [A2,o], [a,o]
        {0, 1, 2, 9},   // -o, d, [A2,o], [a]
        {0, 1, 2, 10},  // -o, d, [A2,o], [A2]
        {0, 1, 2, 14},  // -o, d, [A2,o], [a3+D]
        {0, 1, 2, 15},  // -o, d, [A2,o], [numre]
        {0, 1, 3, 4, 9},// 5 weight sets (NO A.slice(-2)!)
        {0, 1, 3, 4, 14},// 5 weight sets (NO A.slice(-2)!)
        {0, 1, 2, 3, 4},// 5 weight sets
    };
    for (auto& ws : w4s) {
        double ini = 0.24 / ws.size();
        double al = (ws.size() == 4) ? 0.07 : 0.06;
        double v = eval_ws(P, ws, true, al, 0.3, ini, 0.90);
        string nm;
        for (int k : ws) nm += string(WK_NAME[k]) + ",";
        printf("%-36s -> %.2f (%+.2f)\n", nm.c_str(), v, v - b0);
    }

    printf("\n=== 4 weight sets WITHOUT adapt (fixed lr=9, init=.06) ===\n");
    for (auto& ws : w4s) {
        double ini = 0.24 / ws.size();
        double v = eval_ws(P, ws, false, 0.1, 0.0, ini, 0.92);
        string nm;
        for (int k : ws) nm += string(WK_NAME[k]) + ",";
        if (v < b0 - 3.0) printf("%-36s -> %.2f (%+.2f)\n", nm.c_str(), v, v - b0);
    }
    return 0;
}
