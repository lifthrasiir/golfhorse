#include <array>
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

static inline bool is_word(char c) {
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}
static inline char cls_char(char c, bool split_case = false) {
    if (c >= '0' && c <= '9') return '0';
    if (split_case) {
        if (c >= 'A' && c <= 'Z') return '2';
        if ((c >= 'a' && c <= 'z') || c == '_') return '1';
    } else {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_') return '1';
    }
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

struct WeightMap {
    unordered_map<uint64_t, array<double, 12>> m;
    unordered_map<uint64_t, int> cnt;
    double init_val = 0.12;
    void clear() { m.clear(); cnt.clear(); }
    double* get(uint64_t k, int nctx) {
        auto it = m.find(k);
        if (it == m.end()) {
            array<double, 12> a;
            for (int i = 0; i < nctx; i++) a[i] = init_val;
            it = m.emplace(k, a).first;
            cnt[k] = 0;
        }
        return it->second.data();
    }
};

struct Config {
    string name;
    int extra_ctx = 0; // 0=none, 1=skip31, 2=skip41, 3=A2+D, 4=s2+D, 5=A12, 6=nondig3, 7=lastpunct, 8=prevnumlen, 9=d+digrun, 10=word+D, 11=s4, 12=s6
    int w3_mode = 0;   // 0=none, 1=a3+o, 2=A2, 3=d+(o>1), 4=d+(o>7), 5=D, 6=a3+D, 7=A2+o
    int v_mode = 0;    // 0=d, 1=A2, 2=a3+o, 3=d+(o>1), 4=d+(o>7)
    bool split_case = false;
    bool adaptive_lr = false;
    bool sse = false;
};

double run_cfg(const string& P, const Config& cfg) {
    G_TBL.clear();
    const size_t N = P.size();
    string A(N, 0);
    for (size_t i = 0; i < N; i++) A[i] = cls_char(P[i], cfg.split_case);

    int nctx = cfg.extra_ctx ? 11 : 10;
    WeightMap wm_w, wm_v, wm_u;
    if (cfg.w3_mode) { wm_w.init_val = wm_v.init_val = wm_u.init_val = 0.08; }

    // Simple SSE: 32 prob buckets x 128 o-states (or 16 buckets x a3)
    double sse_c[128][33][2];
    if (cfg.sse) {
        for (int o = 0; o < 128; o++)
            for (int q = 0; q <= 32; q++) {
                double p0 = (q + 0.5) / 33.0;
                sse_c[o][q][1] = p0 * 8.0;
                sse_c[o][q][0] = (1.0 - p0) * 8.0;
            }
    }

    int D = 0; bool D_empty = true;
    double total_bits = 0.0;
    char buf[256];
    uint64_t ctx_h[12];
    string nondig; nondig.reserve(N);

    for (size_t pos = 0; pos < N; pos++) {
        // Compute base 10 contexts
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
        {
            int i = (int)pos;
            while (i > 0 && A[i - 1] == '0') i--;
            if (i > 0 && A[i - 1] != '\n') i--;
            while (i > 0 && A[i - 1] == '0') i--;
            if (i > 0 && A[i - 1] != '\n') i--;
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

        if (cfg.extra_ctx) {
            string ex = "X";
            if (cfg.extra_ctx == 1) { // skip31: P[pos-3] + P[pos-1]
                if (pos >= 3) ex += P[pos - 3];
                if (pos >= 1) ex += P[pos - 1];
            } else if (cfg.extra_ctx == 2) { // skip41
                if (pos >= 4) ex += P[pos - 4];
                if (pos >= 1) ex += P[pos - 1];
            } else if (cfg.extra_ctx == 3) { // A2 + D
                size_t len = min<size_t>(2, pos);
                ex.append(A.data() + pos - len, len);
                if (!D_empty) ex += to_string(D);
            } else if (cfg.extra_ctx == 4) { // s2 + D
                size_t len = min<size_t>(2, pos);
                ex.append(P.data() + pos - len, len);
                if (!D_empty) ex += to_string(D);
            } else if (cfg.extra_ctx == 5) { // A.slice(-12)
                size_t len = min<size_t>(12, pos);
                ex.append(A.data() + pos - len, len);
            } else if (cfg.extra_ctx == 6) { // last 3 non-digit chars
                size_t len = min<size_t>(3, nondig.size());
                ex.append(nondig.data() + nondig.size() - len, len);
            } else if (cfg.extra_ctx == 7) { // last non-word char
                int i = (int)pos - 1;
                while (i >= 0 && is_word(P[i])) i--;
                if (i >= 0) ex += P[i];
            } else if (cfg.extra_ctx == 8) { // prev number length + cur dig len
                int i = (int)pos;
                while (i > 0 && A[i - 1] == '0') i--;
                int cur_len = (int)pos - i;
                int j = i;
                while (j > 0 && A[j - 1] != '0' && A[j - 1] != '\n') j--;
                int k = j;
                while (k > 0 && A[k - 1] == '0') k--;
                int prev_len = j - k;
                ex += to_string(prev_len) + ":" + to_string(cur_len);
            } else if (cfg.extra_ctx == 9) { // d + cur dig run
                if (pos > 0) ex += P[pos - 1];
                int i = (int)pos; while (i > 0 && A[i - 1] == '0') i--;
                ex += to_string((int)pos - i);
            } else if (cfg.extra_ctx == 10) { // word + D
                int i = (int)pos; while (i > 0 && is_word(P[i - 1])) i--;
                ex.append(P.data() + i, pos - i);
                if (!D_empty) ex += to_string(D);
            } else if (cfg.extra_ctx == 11) { // s.slice(-4)
                size_t len = min<size_t>(4, pos);
                ex.append(P.data() + pos - len, len);
            } else if (cfg.extra_ctx == 12) { // s.slice(-6)
                size_t len = min<size_t>(6, pos);
                ex.append(P.data() + pos - len, len);
            }
            ctx_h[10] = fnv1a(ex.data(), ex.size());
        }

        uint64_t a3 = (pos < 4) ? 999 : (uint8_t)A[pos - 1];
        uint64_t a2 = (pos == 0) ? 99999 : (pos == 1 ? (uint8_t)A[0] : ((uint8_t)A[pos - 2] * 256 + (uint8_t)A[pos - 1]));
        uint64_t d_key = (pos == 0) ? 999 : (uint8_t)P[pos - 1];

        int ch = (uint8_t)P[pos];
        int o = 1;
        for (int bit = 6; bit >= 0; bit--) {
            int b = (ch >> bit) & 1;
            double* w = wm_w.get(o, nctx);
            uint64_t vk = d_key;
            if (cfg.v_mode == 1) vk = a2;
            else if (cfg.v_mode == 2) vk = a3 * 256 + o;
            else if (cfg.v_mode == 3) vk = d_key * 2 + (o > 1);
            else if (cfg.v_mode == 4) vk = d_key * 2 + (o > 7);
            double* v = wm_v.get(vk, nctx);

            double* u = nullptr;
            uint64_t uk = 0;
            if (cfg.w3_mode) {
                if (cfg.w3_mode == 1) uk = a3 * 256 + o;
                else if (cfg.w3_mode == 2) uk = a2;
                else if (cfg.w3_mode == 3) uk = d_key * 2 + (o > 1);
                else if (cfg.w3_mode == 4) uk = d_key * 2 + (o > 7);
                else if (cfg.w3_mode == 5) uk = (uint64_t)(D + 100);
                else if (cfg.w3_mode == 6) uk = a3 * 256 + (D + 100);
                else if (cfg.w3_mode == 7) uk = a2 * 256 + o;
                u = wm_u.get(uk, nctx);
            }

            char obuf[4]; int olen = 0;
            if (o >= 100) { obuf[0]='0'+o/100; obuf[1]='0'+(o/10)%10; obuf[2]='0'+o%10; olen=3; }
            else if (o >= 10) { obuf[0]='0'+o/10; obuf[1]='0'+o%10; olen=2; }
            else { obuf[0]='0'+o; olen=1; }

            double t = 1.0, q[12];
            uint32_t idxs[12];
            for (int j = 0; j < nctx; j++) {
                uint64_t hk = fnv1a(obuf, olen, ctx_h[j]);
                uint32_t idx = G_TBL.lookup(hk);
                idxs[j] = idx;
                double c0 = -bit_not_js(G_TBL.g0[idx]);
                double c1 = -bit_not_js(G_TBL.g1[idx]);
                double c = c0 / c1;
                double wt = w[j] + v[j] + (u ? u[j] : 0.0);
                t *= pow(c, wt);
                q[j] = 1.0 - pow(c, -0.1);
            }
            double p = 1.0 / (1.0 + t);
            double p_final = p;
            int sq = 0;
            if (cfg.sse) {
                sq = min(32, max(0, (int)(p * 32.0 + 0.5)));
                double ps = sse_c[o][sq][1] / (sse_c[o][sq][0] + sse_c[o][sq][1]);
                p_final = 0.75 * p + 0.25 * ps;
                sse_c[o][sq][b] += 1.0;
                if (sse_c[o][sq][0] + sse_c[o][sq][1] > 64) { sse_c[o][sq][0] *= 0.9; sse_c[o][sq][1] *= 0.9; }
            }
            total_bits -= log2(b ? p_final : (1.0 - p_final));

            double err = b - p;
            double lr_w = 9.0, lr_v = 9.0;
            if (cfg.adaptive_lr) {
                int cw = ++wm_w.cnt[o];
                int cv = ++wm_v.cnt[vk];
                lr_w = 5.0 + 0.02 * cw;
                lr_v = 5.0 + 0.02 * cv;
            }
            for (int j = 0; j < nctx; j++) {
                w[j] -= err * q[j] / lr_w;
                v[j] -= err * q[j] / lr_v;
                if (u) u[j] -= err * q[j] / 9.0;
                uint32_t idx = idxs[j];
                if (b) { G_TBL.g1[idx] = 6.0 - bit_not_js(G_TBL.g1[idx] * 0.8); G_TBL.g0[idx] *= 0.92; }
                else   { G_TBL.g0[idx] = 6.0 - bit_not_js(G_TBL.g0[idx] * 0.8); G_TBL.g1[idx] *= 0.92; }
            }
            o += o + b;
        }
        if (o == 169) { D -= 1; D_empty = false; }
        else if (o == 168) { D += 1; D_empty = false; }
        if (P[pos] < '0' || P[pos] > '9') nondig.push_back(P[pos]);
    }
    return total_bits / log2(141.0);
}

int main() {
    ifstream ifs("src/prog.js");
    stringstream ss; ss << ifs.rdbuf();
    string P = ss.str();

    vector<Config> cfgs = {
        {"baseline", 0, 0, 0, false, false, false},
        {"extra: skip31", 1, 0, 0, false, false, false},
        {"extra: skip41", 2, 0, 0, false, false, false},
        {"extra: A2+D", 3, 0, 0, false, false, false},
        {"extra: s2+D", 4, 0, 0, false, false, false},
        {"extra: A12", 5, 0, 0, false, false, false},
        {"extra: nondig3", 6, 0, 0, false, false, false},
        {"extra: lastpunct", 7, 0, 0, false, false, false},
        {"extra: prevnumlen", 8, 0, 0, false, false, false},
        {"extra: d+digrun", 9, 0, 0, false, false, false},
        {"extra: word+D", 10, 0, 0, false, false, false},
        {"extra: s4", 11, 0, 0, false, false, false},
        {"extra: s6", 12, 0, 0, false, false, false},
        {"w3: a3+o", 0, 1, 0, false, false, false},
        {"w3: A2", 0, 2, 0, false, false, false},
        {"w3: d+(o>1)", 0, 3, 0, false, false, false},
        {"w3: d+(o>7)", 0, 4, 0, false, false, false},
        {"w3: D", 0, 5, 0, false, false, false},
        {"w3: a3+D", 0, 6, 0, false, false, false},
        {"w3: A2+o", 0, 7, 0, false, false, false},
        {"v=A2", 0, 0, 1, false, false, false},
        {"v=a3+o", 0, 0, 2, false, false, false},
        {"v=d+(o>1)", 0, 0, 3, false, false, false},
        {"v=d+(o>7)", 0, 0, 4, false, false, false},
        {"split_case (0/1/2)", 0, 0, 0, true, false, false},
        {"adaptive_lr", 0, 0, 0, false, true, false},
        {"SSE (32x128)", 0, 0, 0, false, false, true},
    };
    double base = 0;
    for (size_t i = 0; i < cfgs.size(); i++) {
        double v = run_cfg(P, cfgs[i]);
        if (i == 0) base = v;
        printf("%-22s %.2f  (%+.2f)\n", cfgs[i].name.c_str(), v, v - base);
    }
    return 0;
}
