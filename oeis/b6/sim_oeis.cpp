#include <algorithm>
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

// Exact replica of entry.tmpl.js (no-p, 1-c**-alpha / lr):
// z = ['', d, s.slice(-2), s.slice(-3), s.slice(-5), A.match(/.?0*.?0*$/), a=A.slice(-4), a[3]+D, s.match(/\w*$/), A.slice(-8)]
// where A = s.replace(/\w/g, c => 1/c ? 0 : 1)
// Note: in JS, /\w/ matches [A-Za-z0-9_], and 1/c is truthy (non-zero, non-NaN) iff c is '0'..'9'!
// Wait: 1/'0' = Infinity (truthy!), 1/'1'..'9' = 1..0.111 (truthy!), 1/'a' = NaN (falsy!).
// So A maps '0'..'9' -> '0', [A-Za-z_] -> '1', everything else -> unchanged!
// And D starts at '' (0 when coerced), D -= (o==169)-(o==168), i.e., '(' (40) -> D+=1, ')' (41) -> D-=1.
// Note: before first char, D is '', so a[3]+D is "undefined" (because a="" and a[3]=undefined, undefined+''="undefined").
// Once a.length >= 4, a[3] is the last char of A!

struct Params {
    double w_init = 0.12;
    double v_init = 0.12;
    double alpha = 0.1;     // if alpha == 0, use Math.log(c); else 1 - c**(-alpha)
    double lr_w = 9.0;      // w[j] -= (b - 1/t) * q[j] / lr_w
    double lr_v = 9.0;      // v[j] -= (b - 1/t) * q[j] / lr_v
    double win_add = 6.0;   // g[c+b] = win_add - ~(g[c+b] * win_mul)
    double win_mul = 0.8;
    double lose_mul = 0.92;
    double base = 141.0;
    bool use_log = false;
};

static inline bool is_word(char c) {
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}
static inline char cls_char(char c) {
    if (c >= '0' && c <= '9') return '0';
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_') return '1';
    return c;
}

// Fast 64-bit hash for string keys
static inline uint64_t fnv1a(const char* s, size_t n, uint64_t h = 14695981039346656037ULL) {
    for (size_t i = 0; i < n; i++) {
        h ^= (uint8_t)s[i];
        h *= 1099511628211ULL;
    }
    return h;
}

// Open-addressing hash table for (key -> [g0, g1])
struct CntTable {
    static constexpr size_t CAP = 1 << 19; // 524288 slots
    static constexpr size_t MASK = CAP - 1;
    uint64_t keys[CAP];
    double g0[CAP]; // NaN means unset
    double g1[CAP];
    vector<uint32_t> touched;

    CntTable() {
        memset(keys, 0, sizeof(keys));
        touched.reserve(100000);
    }
    void clear() {
        for (uint32_t idx : touched) keys[idx] = 0;
        touched.clear();
    }
    inline uint32_t lookup(uint64_t k) {
        if (k == 0) k = 1;
        uint32_t idx = (uint32_t)(k & MASK);
        while (keys[idx] != 0 && keys[idx] != k) idx = (idx + 1) & MASK;
        if (keys[idx] == 0) {
            keys[idx] = k;
            g0[idx] = NAN;
            g1[idx] = NAN;
            touched.push_back(idx);
        }
        return idx;
    }
};

static CntTable G_TBL;

static inline int bit_not_js(double x) {
    if (std::isnan(x)) return -1; // ~NaN == -1 in JS
    int32_t i = (int32_t)(int64_t)x;
    return ~i;
}

double eval_model(const string& P, const Params& pr) {
    G_TBL.clear();
    const size_t N = P.size();
    string A;
    A.resize(N);
    for (size_t i = 0; i < N; i++) A[i] = cls_char(P[i]);

    // w[o] for o in 1..127
    double w_arr[128][10];
    bool w_init_flag[128] = {false};
    // v[d] for d in 0..128 (128 = empty string '')
    double v_arr[129][10];
    bool v_init_flag[129] = {false};

    int D = 0;
    bool D_is_empty = true;
    double total_bits = 0.0;

    // Pre-allocate scratch buffer for keys
    char buf[128];
    uint64_t ctx_h[10];

    for (size_t pos = 0; pos < N; pos++) {
        int d_idx = (pos == 0) ? 128 : (uint8_t)P[pos - 1];
        if (!v_init_flag[d_idx]) {
            v_init_flag[d_idx] = true;
            for (int j = 0; j < 10; j++) v_arr[d_idx][j] = pr.v_init;
        }
        double* v = v_arr[d_idx];

        // Compute the 10 base context hashes (j + c)
        // j=0: ''
        ctx_h[0] = fnv1a("0", 1);
        // j=1: d
        if (pos == 0) ctx_h[1] = fnv1a("1", 1);
        else { buf[0] = '1'; buf[1] = P[pos - 1]; ctx_h[1] = fnv1a(buf, 2); }
        // j=2: s.slice(-2)
        {
            size_t len = min<size_t>(2, pos);
            buf[0] = '2';
            memcpy(buf + 1, P.data() + pos - len, len);
            ctx_h[2] = fnv1a(buf, 1 + len);
        }
        // j=3: s.slice(-3)
        {
            size_t len = min<size_t>(3, pos);
            buf[0] = '3';
            memcpy(buf + 1, P.data() + pos - len, len);
            ctx_h[3] = fnv1a(buf, 1 + len);
        }
        // j=4: s.slice(-5)
        {
            size_t len = min<size_t>(5, pos);
            buf[0] = '4';
            memcpy(buf + 1, P.data() + pos - len, len);
            ctx_h[4] = fnv1a(buf, 1 + len);
        }
        // j=5: A.slice(0, pos).match(/.?0*.?0*$/)
        {
            // Match from end of A[0..pos): greedy left-to-right!
            // Actually regex /.?0*.?0*$/ matches the LONGEST suffix of form (.?)(0*)(.?)(0*)
            // Note '.' does not match '\n'!
            int i = (int)pos;
            while (i > 0 && A[i - 1] == '0') i--;
            if (i > 0 && A[i - 1] != '\n') i--;
            while (i > 0 && A[i - 1] == '0') i--;
            if (i > 0 && A[i - 1] != '\n') i--;
            size_t len = pos - i;
            buf[0] = '5';
            if (len < 120) {
                memcpy(buf + 1, A.data() + i, len);
                ctx_h[5] = fnv1a(buf, 1 + len);
            } else {
                ctx_h[5] = fnv1a(A.data() + i, len, fnv1a("5", 1));
            }
        }
        // j=6: a = A.slice(-4)
        {
            size_t len = min<size_t>(4, pos);
            buf[0] = '6';
            memcpy(buf + 1, A.data() + pos - len, len);
            ctx_h[6] = fnv1a(buf, 1 + len);
        }
        // j=7: a[3] + D
        {
            string s7 = "7";
            if (pos < 4) {
                s7 += "undefined";
                if (!D_is_empty) s7 += to_string(D);
            } else {
                s7 += A[pos - 1];
                if (!D_is_empty) s7 += to_string(D);
            }
            ctx_h[7] = fnv1a(s7.data(), s7.size());
        }
        // j=8: s.match(/\w*$/)
        {
            int i = (int)pos;
            while (i > 0 && is_word(P[i - 1])) i--;
            size_t len = pos - i;
            buf[0] = '8';
            if (len < 120) {
                memcpy(buf + 1, P.data() + i, len);
                ctx_h[8] = fnv1a(buf, 1 + len);
            } else {
                ctx_h[8] = fnv1a(P.data() + i, len, fnv1a("8", 1));
            }
        }
        // j=9: A.slice(-8)
        {
            size_t len = min<size_t>(8, pos);
            buf[0] = '9';
            memcpy(buf + 1, A.data() + pos - len, len);
            ctx_h[9] = fnv1a(buf, 1 + len);
        }

        int ch = (uint8_t)P[pos];
        int o = 1;
        for (int bit = 6; bit >= 0; bit--) {
            int b = (ch >> bit) & 1;
            if (!w_init_flag[o]) {
                w_init_flag[o] = true;
                for (int j = 0; j < 10; j++) w_arr[o][j] = pr.w_init;
            }
            double* w = w_arr[o];

            // Suffix o as decimal string
            char obuf[4];
            int olen = 0;
            if (o >= 100) { obuf[0] = '0' + o / 100; obuf[1] = '0' + (o / 10) % 10; obuf[2] = '0' + o % 10; olen = 3; }
            else if (o >= 10) { obuf[0] = '0' + o / 10; obuf[1] = '0' + o % 10; olen = 2; }
            else { obuf[0] = '0' + o; olen = 1; }

            double t = 1.0;
            double q[10];
            uint32_t idxs[10];
            for (int j = 0; j < 10; j++) {
                uint64_t hk = fnv1a(obuf, olen, ctx_h[j]);
                uint32_t idx = G_TBL.lookup(hk);
                idxs[j] = idx;
                double c0 = -bit_not_js(G_TBL.g0[idx]);
                double c1 = -bit_not_js(G_TBL.g1[idx]);
                double c = c0 / c1;
                t *= pow(c, w[j] + v[j]);
                q[j] = pr.use_log ? log(c) : (1.0 - pow(c, -pr.alpha));
            }
            double p = 1.0 / (1.0 + t);
            total_bits -= log2(b ? p : (1.0 - p));

            double err = b - p;
            for (int j = 0; j < 10; j++) {
                w[j] -= err * q[j] / pr.lr_w;
                v[j] -= err * q[j] / pr.lr_v;
                uint32_t idx = idxs[j];
                if (b) {
                    G_TBL.g1[idx] = pr.win_add - bit_not_js(G_TBL.g1[idx] * pr.win_mul);
                    G_TBL.g0[idx] *= pr.lose_mul;
                } else {
                    G_TBL.g0[idx] = pr.win_add - bit_not_js(G_TBL.g0[idx] * pr.win_mul);
                    G_TBL.g1[idx] *= pr.lose_mul;
                }
            }
            o += o + b;
        }
        if (o == 169) { D -= 1; D_is_empty = false; }
        else if (o == 168) { D += 1; D_is_empty = false; }
    }
    return total_bits / log2(pr.base);
}

int main(int argc, char** argv) {
    if (argc < 3) return 1;
    string mode = argv[1];
    ifstream ifs(argv[2]);
    stringstream ss; ss << ifs.rdbuf();
    string P = ss.str();
    Params pr;
    if (mode == "eval") {
        printf("pow(.1,/9): %.4f\n", eval_model(P, pr));
        pr.use_log = true; pr.lr_w = pr.lr_v = 95.0;
        printf("log(/95):   %.4f\n", eval_model(P, pr));
    } else if (mode == "sweep") {
        double best = eval_model(P, pr);
        printf("start: %.4f\n", best);
        // Coordinate descent on w_init, v_init, alpha, lr_w, lr_v, win_add, win_mul, lose_mul
        for (int round = 0; round < 3; round++) {
            for (double x : {0.06, 0.08, 0.09, 0.1, 0.11, 0.12, 0.13, 0.14, 0.15, 0.16, 0.18}) {
                Params t = pr; t.w_init = t.v_init = x;
                double v = eval_model(P, t);
                if (v < best) { best = v; pr = t; printf("init=%.2f -> %.4f\n", x, best); }
            }
            for (double a : {0.02, 0.04, 0.05, 0.06, 0.07, 0.08, 0.09, 0.1, 0.11, 0.12, 0.14, 0.16, 0.2}) {
                for (double lr_mult : {70.0, 80.0, 85.0, 90.0, 95.0, 100.0, 110.0}) {
                    Params t = pr; t.alpha = a; t.lr_w = t.lr_v = a * lr_mult;
                    double v = eval_model(P, t);
                    if (v < best) { best = v; pr = t; printf("alpha=%.2f lr=%.2f -> %.4f\n", a, t.lr_w, best); }
                }
            }
            for (double wa : {4.0, 5.0, 6.0, 7.0, 8.0, 9.0}) {
                for (double wm : {0.72, 0.75, 0.78, 0.8, 0.82, 0.85, 0.88}) {
                    for (double lm : {0.86, 0.88, 0.9, 0.91, 0.92, 0.93, 0.94, 0.95}) {
                        Params t = pr; t.win_add = wa; t.win_mul = wm; t.lose_mul = lm;
                        double v = eval_model(P, t);
                        if (v < best) { best = v; pr = t; printf("wa=%.0f wm=%.2f lm=%.2f -> %.4f\n", wa, wm, lm, best); }
                    }
                }
            }
        }
        printf("BEST: %.4f (init=%.2f alpha=%.2f lr=%.2f wa=%.0f wm=%.2f lm=%.2f)\n",
               best, pr.w_init, pr.alpha, pr.lr_w, pr.win_add, pr.win_mul, pr.lose_mul);
    }
    return 0;
}
