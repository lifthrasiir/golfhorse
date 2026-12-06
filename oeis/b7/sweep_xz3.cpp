// Sweep ALL new candidate contexts + drop-1 + hyperparameter tuning on A1+D (w=[...x,...z])!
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
static inline bool is_digit(char c) { return c >= '0' && c <= '9'; }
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
    CntTable() { memset(keys, 0, sizeof(keys)); touched.reserve(250000); }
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

// Base 12 contexts (A1+D):
// 0:'', 1:s1, 2:s2, 3:s3, 4:s5, 5:numre, 6:A4, 7:A8, 8:A1, 9:A1+D, 10:D, 11:word
// Extra candidates:
// 12: A.slice(-2)
// 13: A.slice(-3)
// 14: A.slice(-6)
// 15: s.slice(-4)
// 16: s.slice(-6)
// 17: s.slice(-7)
// 18: A.match(/0*$/)          (current digit run length)
// 19: s.match(/\W*$/)         (current non-word run)
// 20: s.match(/\D*$/)         (current non-digit run)
// 21: A.match(/.*$/)          (current line class prefix)
// 22: s.replace(/\d/g,0).slice(-6)  (digit-collapsed s[-6])
// 23: s.replace(/\d/g,0).slice(-4)  (digit-collapsed s[-4])
// 24: A.replace(/0+/g,0).slice(-6)  (run-collapsed A[-6])
// 25: A.slice(-2)+D
// 26: s.slice(-1)+D
// 27: A.slice(-4)+D
// 28: s.match(/\w*$/)+D
// 29: A.match(/1*$/)          (current letter run)
// 30: A.match(/[^0]*$/)       (non-digit class run)
// 31: s.slice(-2)+D
// 32: col (line length)

double eval_xz(const string& P, const vector<int>& ctxs, double alpha, double lr, double init,
               double wa=6.0, double wm=0.8, double lm=0.92) {
    G_TBL.clear();
    const size_t N = P.size();
    string A(N, 0), B0(N, 0);
    for (size_t i = 0; i < N; i++) {
        A[i] = cls_char(P[i]);
        B0[i] = is_digit(P[i]) ? '0' : P[i];
    }

    int nc = (int)ctxs.size();
    int nw = 2 * nc;
    vector<unordered_map<uint64_t, array<double, 16>>> wmap(nw);

    auto get_w = [&](int wi, uint64_t k) -> double* {
        auto it = wmap[wi].find(k);
        if (it == wmap[wi].end()) {
            array<double, 16> a; a.fill(init);
            it = wmap[wi].emplace(k, a).first;
        }
        return it->second.data();
    };

    int D = 0; bool D_empty = true;
    int line_start = 0;
    string A_rle; A_rle.reserve(N);
    double total_bits = 0.0;
    char buf[256];

    for (size_t pos = 0; pos < N; pos++) {
        auto slice_h = [&](char tag, const string& S, size_t k) {
            size_t len = min(k, pos);
            buf[0] = tag; memcpy(buf + 1, S.data() + pos - len, len);
            return fnv1a(buf, 1 + len);
        };

        uint64_t zh[16];
        for (int ci = 0; ci < nc; ci++) {
            int c = ctxs[ci];
            char tag = (char)('A' + ci);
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
            else if (c == 7) zh[ci] = slice_h(tag, A, 8);
            else if (c == 8) zh[ci] = slice_h(tag, A, 1);
            else if (c == 9) {
                string s(1, tag);
                if (pos > 0) s += A[pos - 1];
                if (!D_empty) s += to_string(D);
                zh[ci] = fnv1a(s.data(), s.size());
            }
            else if (c == 10) { string s(1, tag); if (!D_empty) s += to_string(D); zh[ci] = fnv1a(s.data(), s.size()); }
            else if (c == 11) {
                int i = (int)pos; while (i > 0 && is_word(P[i - 1])) i--;
                zh[ci] = fnv1a(P.data() + i, pos - i, fnv1a(&tag, 1));
            }
            else if (c == 12) zh[ci] = slice_h(tag, A, 2);
            else if (c == 13) zh[ci] = slice_h(tag, A, 3);
            else if (c == 14) zh[ci] = slice_h(tag, A, 6);
            else if (c == 15) zh[ci] = slice_h(tag, P, 4);
            else if (c == 16) zh[ci] = slice_h(tag, P, 6);
            else if (c == 17) zh[ci] = slice_h(tag, P, 7);
            else if (c == 18) {
                int i = (int)pos; while (i > 0 && A[i - 1] == '0') i--;
                zh[ci] = fnv1a(A.data() + i, pos - i, fnv1a(&tag, 1));
            }
            else if (c == 19) {
                int i = (int)pos; while (i > 0 && !is_word(P[i - 1])) i--;
                zh[ci] = fnv1a(P.data() + i, pos - i, fnv1a(&tag, 1));
            }
            else if (c == 20) {
                int i = (int)pos; while (i > 0 && !is_digit(P[i - 1])) i--;
                zh[ci] = fnv1a(P.data() + i, pos - i, fnv1a(&tag, 1));
            }
            else if (c == 21) {
                zh[ci] = fnv1a(A.data() + line_start, pos - line_start, fnv1a(&tag, 1));
            }
            else if (c == 22) zh[ci] = slice_h(tag, B0, 6);
            else if (c == 23) zh[ci] = slice_h(tag, B0, 4);
            else if (c == 24) {
                size_t len = min<size_t>(6, A_rle.size());
                buf[0] = tag; memcpy(buf + 1, A_rle.data() + A_rle.size() - len, len);
                zh[ci] = fnv1a(buf, 1 + len);
            }
            else if (c == 25) {
                string s(1, tag); size_t len = min<size_t>(2, pos);
                s.append(A.data() + pos - len, len);
                if (!D_empty) s += to_string(D);
                zh[ci] = fnv1a(s.data(), s.size());
            }
            else if (c == 26) {
                string s(1, tag); if (pos > 0) s += P[pos - 1];
                if (!D_empty) s += to_string(D);
                zh[ci] = fnv1a(s.data(), s.size());
            }
            else if (c == 27) {
                string s(1, tag); size_t len = min<size_t>(4, pos);
                s.append(A.data() + pos - len, len);
                if (!D_empty) s += to_string(D);
                zh[ci] = fnv1a(s.data(), s.size());
            }
            else if (c == 28) {
                int i = (int)pos; while (i > 0 && is_word(P[i - 1])) i--;
                string s(1, tag); s.append(P.data() + i, pos - i);
                if (!D_empty) s += to_string(D);
                zh[ci] = fnv1a(s.data(), s.size());
            }
            else if (c == 29) {
                int i = (int)pos; while (i > 0 && A[i - 1] == '1') i--;
                zh[ci] = fnv1a(A.data() + i, pos - i, fnv1a(&tag, 1));
            }
            else if (c == 30) {
                int i = (int)pos; while (i > 0 && A[i - 1] != '0') i--;
                zh[ci] = fnv1a(A.data() + i, pos - i, fnv1a(&tag, 1));
            }
            else if (c == 31) {
                string s(1, tag); size_t len = min<size_t>(2, pos);
                s.append(P.data() + pos - len, len);
                if (!D_empty) s += to_string(D);
                zh[ci] = fnv1a(s.data(), s.size());
            }
            else if (c == 32) {
                string s(1, tag); s += to_string((int)pos - line_start);
                zh[ci] = fnv1a(s.data(), s.size());
            }
        }

        int ch = (uint8_t)P[pos];
        int o = 1;
        for (int bit = 6; bit >= 0; bit--) {
            int b = (ch >> bit) & 1;
            char obuf[4]; int olen = 0;
            if (o >= 100) { obuf[0]='0'+o/100; obuf[1]='0'+(o/10)%10; obuf[2]='0'+o%10; olen=3; }
            else if (o >= 10) { obuf[0]='0'+o/10; obuf[1]='0'+o%10; olen=2; }
            else { obuf[0]='0'+o; olen=1; }

            uint64_t xh[16];
            double* ws[32];
            for (int j = 0; j < nc; j++) {
                xh[j] = fnv1a(obuf, olen, zh[j]);
                ws[j] = get_w(j, xh[j]);
                ws[nc + j] = get_w(nc + j, zh[j]);
            }

            double t = 1.0, q[16];
            uint32_t idxs[16];
            for (int j = 0; j < nc; j++) {
                uint32_t idx = G_TBL.lookup(xh[j]);
                idxs[j] = idx;
                double c = (double)(-bit_not_js(G_TBL.g0[idx])) / (double)(-bit_not_js(G_TBL.g1[idx]));
                double wsum = 0.0;
                for (int wi = 0; wi < nw; wi++) wsum += ws[wi][j];
                t *= pow(c, wsum);
                q[j] = 1.0 - pow(c, -alpha);
            }
            double p = 1.0 / (1.0 + t);
            total_bits -= log2(b ? p : (1.0 - p));
            double err = b - p;

            for (int j = 0; j < nc; j++) {
                double e = err * q[j] / lr;
                for (int wi = 0; wi < nw; wi++) ws[wi][j] -= e;
                uint32_t idx = idxs[j];
                if (b) { G_TBL.g1[idx] = wa - bit_not_js(G_TBL.g1[idx] * wm); G_TBL.g0[idx] *= lm; }
                else   { G_TBL.g0[idx] = wa - bit_not_js(G_TBL.g0[idx] * wm); G_TBL.g1[idx] *= lm; }
            }
            o += o + b;
        }
        D -= (o == 169) - (o == 168); D_empty = false;
        if (P[pos] == '\n') line_start = (int)pos + 1;
        if (A[pos] != '0' || A_rle.empty() || A_rle.back() != '0') A_rle.push_back(A[pos]);
    }
    return total_bits / log2(142.0);
}

int main() {
    ifstream ifs("src/prog.js");
    stringstream ss; ss << ifs.rdbuf();
    string P = ss.str();

    vector<int> base12 = {0,1,2,3,4,5,6,7,8,9,10,11};
    double b0 = eval_xz(P, base12, 0.1, 60.0, 0.01);
    printf("BASE12 (A1+D, lr=60, ini=.01): %.2f\n\n", b0);

    const char* names12[] = {"''","s1","s2","s3","s5","numre","A4","A8","A1","A1+D","D","word"};
    printf("=== Drop 1 from base12 ===\n");
    for (int i = 0; i < 12; i++) {
        vector<int> c;
        for (int j = 0; j < 12; j++) if (j != i) c.push_back(base12[j]);
        double v = min(eval_xz(P, c, 0.1, 50.0, 0.01), eval_xz(P, c, 0.1, 60.0, 0.01));
        printf("drop %-8s -> %.2f (%+.2f)\n", names12[i], v, v - b0);
    }

    const char* enames[] = {
        "A2","A3","A6","s4","s6","s7","A.match(/0*$/)","s.match(/\\W*$/)","s.match(/\\D*$/)",
        "A.match(/.*$/)","B0[-6]","B0[-4]","A_rle[-6]","A2+D","s1+D","A4+D","word+D","A.match(/1*$/)","A.match(/[^0]*$/)","s2+D","col"
    };
    printf("\n=== Add 1 to base12 ===\n");
    for (int e = 12; e <= 32; e++) {
        vector<int> c = base12; c.push_back(e);
        double v = min(eval_xz(P, c, 0.1, 70.0, 0.01), eval_xz(P, c, 0.1, 70.0, 0.008));
        printf("add %-22s -> %.2f (%+.2f)\n", enames[e - 12], v, v - b0);
    }
    return 0;
}
