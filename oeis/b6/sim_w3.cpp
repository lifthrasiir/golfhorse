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
    static constexpr size_t CAP = 1 << 19;
    static constexpr size_t MASK = CAP - 1;
    uint64_t keys[CAP];
    double g0[CAP], g1[CAP];
    vector<uint32_t> touched;
    CntTable() { memset(keys, 0, sizeof(keys)); touched.reserve(120000); }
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

struct Params {
    double init = 0.08;
    double alpha = 0.1;
    double lr = 12.0;
    double wa = 6.0;
    double wm = 0.8;
    double lm = 0.92;
    int w3_type = 0; // 0=A2+o, 1=A3+o, 2=d+o, 3=A2+(o>>1), 4=A2+(o>>2), 5=A2+o & A2
};

double eval_w3(const string& P, const Params& pr) {
    G_TBL.clear();
    const size_t N = P.size();
    string A(N, 0);
    for (size_t i = 0; i < N; i++) A[i] = cls_char(P[i]);

    unordered_map<uint64_t, array<double, 10>> wm_w, wm_v, wm_u, wm_u2;
    auto get_w = [&](unordered_map<uint64_t, array<double, 10>>& m, uint64_t k) -> double* {
        auto it = m.find(k);
        if (it == m.end()) {
            array<double, 10> a; a.fill(pr.init);
            it = m.emplace(k, a).first;
        }
        return it->second.data();
    };

    int D = 0; bool D_empty = true;
    double total_bits = 0.0;
    char buf[128];
    uint64_t ctx_h[10];

    for (size_t pos = 0; pos < N; pos++) {
        ctx_h[0] = fnv1a("0", 1);
        if (pos == 0) ctx_h[1] = fnv1a("1", 1);
        else { buf[0] = '1'; buf[1] = P[pos - 1]; ctx_h[1] = fnv1a(buf, 2); }
        auto slice_h = [&](char tag, const string& S, size_t k) {
            size_t len = min(k, pos);
            buf[0] = tag; memcpy(buf + 1, S.data() + pos - len, len);
            return fnv1a(buf, 1 + len);
        };
        ctx_h[2] = slice_h('2', P, 2);
        ctx_h[3] = slice_h('3', P, 3);
        ctx_h[4] = slice_h('4', P, 5);
        // /0*.?.?0*$/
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
            if (pos < 4) s7 += "undefined"; else s7 += A[pos - 1];
            if (!D_empty) s7 += to_string(D);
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
        double* v = get_w(wm_v, d_key);

        int ch = (uint8_t)P[pos];
        int o = 1;
        for (int bit = 6; bit >= 0; bit--) {
            int b = (ch >> bit) & 1;
            double* w = get_w(wm_w, o);
            uint64_t uk = a2_key * 131 + o;
            if (pr.w3_type == 1) uk = a3_key * 131 + o;
            else if (pr.w3_type == 2) uk = d_key * 131 + o;
            else if (pr.w3_type == 3) uk = a2_key * 131 + (o >> 1);
            else if (pr.w3_type == 4) uk = a2_key * 131 + (o >> 2);
            double* u = get_w(wm_u, uk);

            char obuf[4]; int olen = 0;
            if (o >= 100) { obuf[0]='0'+o/100; obuf[1]='0'+(o/10)%10; obuf[2]='0'+o%10; olen=3; }
            else if (o >= 10) { obuf[0]='0'+o/10; obuf[1]='0'+o%10; olen=2; }
            else { obuf[0]='0'+o; olen=1; }

            double t = 1.0, q[10];
            uint32_t idxs[10];
            for (int j = 0; j < 10; j++) {
                uint64_t hk = fnv1a(obuf, olen, ctx_h[j]);
                uint32_t idx = G_TBL.lookup(hk);
                idxs[j] = idx;
                double c0 = -bit_not_js(G_TBL.g0[idx]);
                double c1 = -bit_not_js(G_TBL.g1[idx]);
                double c = c0 / c1;
                t *= pow(c, w[j] + v[j] + u[j]);
                q[j] = 1.0 - pow(c, -pr.alpha);
            }
            double p = 1.0 / (1.0 + t);
            total_bits -= log2(b ? p : (1.0 - p));
            double err = b - p;
            for (int j = 0; j < 10; j++) {
                double e = err * q[j] / pr.lr;
                w[j] -= e; v[j] -= e; u[j] -= e;
                uint32_t idx = idxs[j];
                if (b) { G_TBL.g1[idx] = pr.wa - bit_not_js(G_TBL.g1[idx] * pr.wm); G_TBL.g0[idx] *= pr.lm; }
                else   { G_TBL.g0[idx] = pr.wa - bit_not_js(G_TBL.g0[idx] * pr.wm); G_TBL.g1[idx] *= pr.lm; }
            }
            o += o + b;
        }
        if (o == 169) { D -= 1; D_empty = false; }
        else if (o == 168) { D += 1; D_empty = false; }
    }
    return total_bits / log2(141.0);
}

int main() {
    ifstream ifs("src/prog.js");
    stringstream ss; ss << ifs.rdbuf();
    string P = ss.str();

    Params pr;
    for (int t = 0; t <= 4; t++) {
        pr.w3_type = t;
        printf("w3_type=%d: %.3f\n", t, eval_w3(P, pr));
    }
    pr.w3_type = 0;
    double best = eval_w3(P, pr);
    for (double init : {0.04, 0.06, 0.07, 0.08, 0.09, 0.1}) {
        for (double lr : {8.0, 9.0, 10.0, 11.0, 12.0, 13.0, 14.0, 15.0, 16.0}) {
            Params t = pr; t.init = init; t.lr = lr;
            double v = eval_w3(P, t);
            if (v < best) { best = v; pr = t; printf("init=%.2f lr=%.1f -> %.3f\n", init, lr, best); }
        }
    }
    for (double alpha : {0.06, 0.08, 0.1, 0.12, 0.15}) {
        for (double mult : {100.0, 110.0, 120.0, 130.0, 140.0}) {
            Params t = pr; t.alpha = alpha; t.lr = alpha * mult;
            double v = eval_w3(P, t);
            if (v < best) { best = v; pr = t; printf("alpha=%.2f lr=%.2f -> %.3f\n", alpha, t.lr, best); }
        }
    }
    for (double wa : {5.0, 6.0, 7.0, 8.0}) {
        for (double wm : {0.74, 0.78, 0.8, 0.82, 0.85}) {
            for (double lm : {0.88, 0.9, 0.92, 0.94}) {
                Params t = pr; t.wa = wa; t.wm = wm; t.lm = lm;
                double v = eval_w3(P, t);
                if (v < best) { best = v; pr = t; printf("wa=%.0f wm=%.2f lm=%.2f -> %.3f\n", wa, wm, lm, best); }
            }
        }
    }
    printf("BEST w3: %.3f (init=%.2f alpha=%.2f lr=%.2f wa=%.0f wm=%.2f lm=%.2f)\n",
           best, pr.init, pr.alpha, pr.lr, pr.wa, pr.wm, pr.lm);
    return 0;
}
