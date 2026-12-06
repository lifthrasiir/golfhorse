// Bit-exact C++ simulator & model probe matching current entry.tmpl.js (base 142, 3 weight sets)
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
static inline char cls_char(char c, int mode = 0) {
    if (c >= '0' && c <= '9') return '0';
    if (mode == 1) {
        if (c >= 'A' && c <= 'Z') return '2';
        if ((c >= 'a' && c <= 'z') || c == '_') return '1';
    } else if (mode == 2) {
        if (c >= 'A' && c <= 'Z') return '1';
        if ((c >= 'a' && c <= 'z') || c == '_') return '2';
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
    string name;
    double init = 0.08;
    double alpha = 0.1;
    double lr = 9.0;
    double win_add = 6.0;
    double win_mul = 0.8;
    double lose_mul = 0.92;
    int q_mode = 0;    // 0: 1-c^-a, 1: (c-1)/(c+1), 2: c^a - c^-a, 3: log(c), 4: c^a - 1
    int drop_ctx = -1; // -1 none, 0..9 drop that context
    int add_ctx = 0;   // 0 none, 1=match3, 2=match4, 3=match3+len, 4=match4+len, 5=match_best(3..6),
                       // 6=col_mod/len, 7=line_head2, 8=prev_line_same_col, 9=num_shape_2prev,
                       // 10=comma_idx_in_line, 11=s4, 12=s6, 13=skip(s[-3]+d), 14=skip(s[-4]+d),
                       // 15=A[-2]+d, 16=A[-2]+D, 17=d+D, 18=s2+D, 19=A[-12], 20=word_len,
                       // 21=match3_next2, 22=match2_next, 23=match_all_char_only, 24=A[-6]
    int w3_mode = 0;   // 0=A2+o (base), 1=A3+o, 2=a3+o, 3=D+o, 4=d+(o>7), 5=d+o, 6=s2, 7=A2
    int w4_mode = 0;   // 0=none, 1=D+o, 2=a3+D+o, 3=A3+o, 4=s2, 5=d+(o>7), 6=d+(o>15), 7=A2, 8=a3+D, 9=d+o
    int adapt_lr = 0;  // 0=none, 1=per-wset count, 2=separate lr per wset (0.5/1/1.5), 3=1/(lr+cnt*c)
    double adapt_c = 0.05;
    int num_regex = 0; // 0=/0*.?.?0*$/, 1=/0*.?.?0*.?.?0*$/, 2=/0*\D?0*\D?0*$/, 3=/.?0*.?.?0*$/
    int cls_mode = 0;
    int bit_xor = 0;   // XOR char with bit_xor before 7-bit coding
};

double eval_cfg(const string& P, const Cfg& cfg) {
    G_TBL.clear();
    const size_t N = P.size();
    string A(N, 0);
    for (size_t i = 0; i < N; i++) A[i] = cls_char(P[i], cfg.cls_mode);

    int nctx = 10 - (cfg.drop_ctx >= 0 ? 1 : 0) + (cfg.add_ctx > 0 ? 1 : 0);
    unordered_map<uint64_t, array<double, 12>> wm[4];
    unordered_map<uint64_t, int> wcnt[4];
    int nw = cfg.w4_mode ? 4 : 3;

    auto get_w = [&](int wi, uint64_t k) -> double* {
        auto it = wm[wi].find(k);
        if (it == wm[wi].end()) {
            array<double, 12> a;
            a.fill(cfg.init);
            it = wm[wi].emplace(k, a).first;
            wcnt[wi][k] = 0;
        }
        return it->second.data();
    };

    // For fast match-model lookup: map 3-gram / 4-gram / 2-gram -> last position
    unordered_map<uint64_t, int> last2, last3, last4, last5, last6;

    int D = 0; bool D_empty = true;
    int line_start = 0, prev_line_start = -1, prev_line_len = 0;
    int commas_in_line = 0;
    double total_bits = 0.0;
    char buf[256];
    uint64_t ctx_h[12];

    for (size_t pos = 0; pos < N; pos++) {
        auto slice_h = [&](char tag, const string& S, size_t k) {
            size_t len = min(k, pos);
            buf[0] = tag; memcpy(buf + 1, S.data() + pos - len, len);
            return fnv1a(buf, 1 + len);
        };

        uint64_t base_h[10];
        base_h[0] = fnv1a("0", 1);
        if (pos == 0) base_h[1] = fnv1a("1", 1);
        else { buf[0] = '1'; buf[1] = P[pos - 1]; base_h[1] = fnv1a(buf, 2); }
        base_h[2] = slice_h('2', P, 2);
        base_h[3] = slice_h('3', P, 3);
        base_h[4] = slice_h('4', P, 5);
        {
            int i = (int)pos;
            if (cfg.num_regex == 0) {
                // /0*.?.?0*$/
                while (i > 0 && A[i - 1] == '0') i--;
                if (i > 0 && A[i - 1] != '\n') i--;
                if (i > 0 && A[i - 1] != '\n' && A[i - 1] != '0') i--;
                while (i > 0 && A[i - 1] == '0') i--;
            } else if (cfg.num_regex == 1) {
                // /0*.?.?0*.?.?0*$/
                while (i > 0 && A[i - 1] == '0') i--;
                if (i > 0 && A[i - 1] != '\n') i--;
                if (i > 0 && A[i - 1] != '\n' && A[i - 1] != '0') i--;
                while (i > 0 && A[i - 1] == '0') i--;
                if (i > 0 && A[i - 1] != '\n') i--;
                if (i > 0 && A[i - 1] != '\n' && A[i - 1] != '0') i--;
                while (i > 0 && A[i - 1] == '0') i--;
            } else if (cfg.num_regex == 2) {
                // /0*\D?0*\D?0*$/
                while (i > 0 && A[i - 1] == '0') i--;
                if (i > 0 && A[i - 1] != '0') i--;
                while (i > 0 && A[i - 1] == '0') i--;
                if (i > 0 && A[i - 1] != '0') i--;
                while (i > 0 && A[i - 1] == '0') i--;
            } else if (cfg.num_regex == 3) {
                // /.?0*.?.?0*$/
                while (i > 0 && A[i - 1] == '0') i--;
                if (i > 0 && A[i - 1] != '\n') i--;
                if (i > 0 && A[i - 1] != '\n' && A[i - 1] != '0') i--;
                while (i > 0 && A[i - 1] == '0') i--;
                if (i > 0 && A[i - 1] != '\n') i--;
            }
            base_h[5] = fnv1a(A.data() + i, pos - i, fnv1a("5", 1));
        }
        base_h[6] = slice_h('6', A, 4);
        {
            string s7 = "7";
            if (pos < 4) s7 += D_empty ? "undefined" : "NaN";
            else { s7 += A[pos - 1]; if (!D_empty) s7 += to_string(D); }
            base_h[7] = fnv1a(s7.data(), s7.size());
        }
        {
            int i = (int)pos;
            while (i > 0 && is_word(P[i - 1])) i--;
            base_h[8] = fnv1a(P.data() + i, pos - i, fnv1a("8", 1));
        }
        base_h[9] = slice_h('9', A, 8);

        int ci = 0;
        int orig_idx[12];
        for (int j = 0; j < 10; j++) {
            if (j == cfg.drop_ctx) continue;
            orig_idx[ci] = j;
            ctx_h[ci++] = base_h[j];
        }
        if (cfg.add_ctx > 0) {
            orig_idx[ci] = 10;
            string ex = "X";
            int ac = cfg.add_ctx;
            auto lookup_gram = [&](unordered_map<uint64_t, int>& mp, int k) -> int {
                if ((int)pos < k) return -1;
                uint64_t h = fnv1a(P.data() + pos - k, k);
                auto it = mp.find(h);
                if (it == mp.end()) return -1;
                return it->second; // position right after match
            };
            if (ac == 1) { // match3 -> predicted next char
                int mp = lookup_gram(last3, 3);
                if (mp >= 0 && mp < (int)pos) ex += P[mp];
            } else if (ac == 2) { // match4 -> predicted next char
                int mp = lookup_gram(last4, 4);
                if (mp >= 0 && mp < (int)pos) ex += P[mp];
            } else if (ac == 3) { // match3 -> predicted char + d
                int mp = lookup_gram(last3, 3);
                if (mp >= 0 && mp < (int)pos) { ex += P[mp]; ex += P[pos - 1]; }
            } else if (ac == 4) { // match4 -> predicted char + d
                int mp = lookup_gram(last4, 4);
                if (mp >= 0 && mp < (int)pos) { ex += P[mp]; ex += P[pos - 1]; }
            } else if (ac == 5) { // longest match (6,5,4,3) -> predicted char + len bucket
                int mp = -1, ml = 0;
                if ((mp = lookup_gram(last6, 6)) >= 0) ml = 6;
                else if ((mp = lookup_gram(last5, 5)) >= 0) ml = 5;
                else if ((mp = lookup_gram(last4, 4)) >= 0) ml = 4;
                else if ((mp = lookup_gram(last3, 3)) >= 0) ml = 3;
                if (mp >= 0 && mp < (int)pos) { ex += (char)('0' + ml); ex += P[mp]; }
            } else if (ac == 6) { // col = pos - line_start (capped at 16)
                ex += to_string(min(16, (int)pos - line_start));
            } else if (ac == 7) { // line head (first 2 chars of line) + d
                int lh = min(2, (int)pos - line_start);
                ex.append(P.data() + line_start, lh);
                if (pos > 0) ex += P[pos - 1];
            } else if (ac == 8) { // prev line same col char + d
                int col = (int)pos - line_start;
                if (prev_line_start >= 0 && col < prev_line_len) ex += P[prev_line_start + col];
                if (pos > 0) ex += P[pos - 1];
            } else if (ac == 9) { // num_shape with 2 prev numbers: /0*.?.?0*.?.?0*$/
                int i = (int)pos;
                while (i > 0 && A[i - 1] == '0') i--;
                if (i > 0 && A[i - 1] != '\n') i--;
                if (i > 0 && A[i - 1] != '\n' && A[i - 1] != '0') i--;
                while (i > 0 && A[i - 1] == '0') i--;
                if (i > 0 && A[i - 1] != '\n') i--;
                if (i > 0 && A[i - 1] != '\n' && A[i - 1] != '0') i--;
                while (i > 0 && A[i - 1] == '0') i--;
                ex.append(A.data() + i, pos - i);
            } else if (ac == 10) { // commas_in_line + A[-1]
                ex += to_string(commas_in_line);
                if (pos > 0) ex += A[pos - 1];
            } else if (ac == 11) { // s.slice(-4)
                size_t len = min<size_t>(4, pos);
                ex.append(P.data() + pos - len, len);
            } else if (ac == 12) { // s.slice(-6)
                size_t len = min<size_t>(6, pos);
                ex.append(P.data() + pos - len, len);
            } else if (ac == 13) { // skip s[-3] + s[-1]
                if (pos >= 3) ex += P[pos - 3];
                if (pos >= 1) ex += P[pos - 1];
            } else if (ac == 14) { // skip s[-4] + s[-1]
                if (pos >= 4) ex += P[pos - 4];
                if (pos >= 1) ex += P[pos - 1];
            } else if (ac == 15) { // A[-2] + d
                size_t len = min<size_t>(2, pos);
                ex.append(A.data() + pos - len, len);
                if (pos > 0) ex += P[pos - 1];
            } else if (ac == 16) { // A[-2] + D
                size_t len = min<size_t>(2, pos);
                ex.append(A.data() + pos - len, len);
                if (!D_empty) ex += to_string(D);
            } else if (ac == 17) { // d + D
                if (pos > 0) ex += P[pos - 1];
                if (!D_empty) ex += to_string(D);
            } else if (ac == 18) { // s[-2] + D
                size_t len = min<size_t>(2, pos);
                ex.append(P.data() + pos - len, len);
                if (!D_empty) ex += to_string(D);
            } else if (ac == 19) { // A[-12]
                size_t len = min<size_t>(12, pos);
                ex.append(A.data() + pos - len, len);
            } else if (ac == 20) { // current digit run length + prev char before run
                int i = (int)pos;
                while (i > 0 && A[i - 1] == '0') i--;
                ex += to_string((int)pos - i);
                if (i > 0) ex += P[i - 1];
            } else if (ac == 21) { // match3 -> predicted char + cls(pred)
                int mp = lookup_gram(last3, 3);
                if (mp >= 0 && mp < (int)pos) { ex += P[mp]; if (mp + 1 < (int)pos) ex += A[mp + 1]; }
            } else if (ac == 22) { // match2 -> predicted char
                int mp = lookup_gram(last2, 2);
                if (mp >= 0 && mp < (int)pos) ex += P[mp];
            } else if (ac == 23) { // longest match (5,4,3,2) -> ONLY predicted char!
                int mp = -1;
                if ((mp = lookup_gram(last5, 5)) >= 0) {}
                else if ((mp = lookup_gram(last4, 4)) >= 0) {}
                else if ((mp = lookup_gram(last3, 3)) >= 0) {}
                else if ((mp = lookup_gram(last2, 2)) >= 0) {}
                if (mp >= 0 && mp < (int)pos) ex += P[mp];
            } else if (ac == 24) { // A[-6]
                size_t len = min<size_t>(6, pos);
                ex.append(A.data() + pos - len, len);
            }
            ctx_h[ci++] = fnv1a(ex.data(), ex.size());
        }

        uint64_t d_key = (pos == 0) ? 999 : (uint8_t)P[pos - 1];
        uint64_t a2_key = slice_h('A', A, 2);
        uint64_t a3_key = slice_h('B', A, 3);
        uint64_t s2_key = slice_h('S', P, 2);
        uint64_t a1_key = (pos < 4) ? 999 : (uint8_t)A[pos - 1];

        int ch = ((uint8_t)P[pos]) ^ cfg.bit_xor;
        int o = 1;
        for (int bit = 6; bit >= 0; bit--) {
            int b = (ch >> bit) & 1;
            uint64_t wk[4];
            wk[0] = (uint64_t)o;
            wk[1] = d_key;
            if (cfg.w3_mode == 0) wk[2] = a2_key * 131 + o;
            else if (cfg.w3_mode == 1) wk[2] = a3_key * 131 + o;
            else if (cfg.w3_mode == 2) wk[2] = a1_key * 131 + o;
            else if (cfg.w3_mode == 3) wk[2] = (uint64_t)(D + 100) * 131 + o;
            else if (cfg.w3_mode == 4) wk[2] = d_key * 2 + (o > 7);
            else if (cfg.w3_mode == 5) wk[2] = d_key * 131 + o;
            else if (cfg.w3_mode == 6) wk[2] = s2_key;
            else if (cfg.w3_mode == 7) wk[2] = a2_key;

            if (cfg.w4_mode == 1) wk[3] = (uint64_t)(D + 100) * 131 + o;
            else if (cfg.w4_mode == 2) wk[3] = (a1_key * 200 + (D + 100)) * 131 + o;
            else if (cfg.w4_mode == 3) wk[3] = a3_key * 131 + o;
            else if (cfg.w4_mode == 4) wk[3] = s2_key;
            else if (cfg.w4_mode == 5) wk[3] = d_key * 2 + (o > 7);
            else if (cfg.w4_mode == 6) wk[3] = d_key * 2 + (o > 15);
            else if (cfg.w4_mode == 7) wk[3] = a2_key;
            else if (cfg.w4_mode == 8) wk[3] = a1_key * 200 + (D + 100);
            else if (cfg.w4_mode == 9) wk[3] = d_key * 131 + o;

            double* ws[4];
            for (int wi = 0; wi < nw; wi++) ws[wi] = get_w(wi, wk[wi]);

            char obuf[4]; int olen = 0;
            if (o >= 100) { obuf[0]='0'+o/100; obuf[1]='0'+(o/10)%10; obuf[2]='0'+o%10; olen=3; }
            else if (o >= 10) { obuf[0]='0'+o/10; obuf[1]='0'+o%10; olen=2; }
            else { obuf[0]='0'+o; olen=1; }

            double t = 1.0, q[12];
            uint32_t idxs[12];
            for (int j = 0; j < nctx; j++) {
                bool is_nan7 = (orig_idx[j] == 7 && pos >= 1 && pos < 4);
                uint64_t hk = is_nan7 ? fnv1a("NaN", 3) : fnv1a(obuf, olen, ctx_h[j]);
                uint32_t idx = G_TBL.lookup(hk);
                idxs[j] = idx;
                double c = is_nan7 ? 1.0 : ((double)(-bit_not_js(G_TBL.g0[idx])) / (double)(-bit_not_js(G_TBL.g1[idx])));
                for (int wi = 0; wi < nw; wi++) t *= pow(c, ws[wi][j]);
                if (cfg.q_mode == 0) q[j] = 1.0 - pow(c, -cfg.alpha);
                else if (cfg.q_mode == 1) q[j] = (c - 1.0) / (c + 1.0);
                else if (cfg.q_mode == 2) q[j] = pow(c, cfg.alpha) - pow(c, -cfg.alpha);
                else if (cfg.q_mode == 3) q[j] = log(c);
                else if (cfg.q_mode == 4) q[j] = pow(c, cfg.alpha) - 1.0;
            }
            double p = 1.0 / (1.0 + t);
            total_bits -= log2(b ? p : (1.0 - p));
            double err = b - p;

            double lrs[4];
            for (int wi = 0; wi < nw; wi++) {
                if (cfg.adapt_lr == 1) {
                    int cnt = ++wcnt[wi][wk[wi]];
                    lrs[wi] = cfg.lr + cfg.adapt_c * cnt;
                } else if (cfg.adapt_lr == 3) {
                    int cnt = ++wcnt[wi][wk[wi]];
                    lrs[wi] = cfg.lr * pow(cnt, cfg.adapt_c);
                } else {
                    lrs[wi] = cfg.lr;
                }
            }

            for (int j = 0; j < nctx; j++) {
                for (int wi = 0; wi < nw; wi++) ws[wi][j] -= err * q[j] / lrs[wi];
                uint32_t idx = idxs[j];
                if (b) { G_TBL.g1[idx] = cfg.win_add - bit_not_js(G_TBL.g1[idx] * cfg.win_mul); G_TBL.g0[idx] *= cfg.lose_mul; }
                else   { G_TBL.g0[idx] = cfg.win_add - bit_not_js(G_TBL.g0[idx] * cfg.win_mul); G_TBL.g1[idx] *= cfg.lose_mul; }
            }
            o += o + b;
        }
        // Update match tables AFTER processing pos
        if (pos >= 2) last2[fnv1a(P.data() + pos - 2, 2)] = (int)pos;
        if (pos >= 3) last3[fnv1a(P.data() + pos - 3, 3)] = (int)pos;
        if (pos >= 4) last4[fnv1a(P.data() + pos - 4, 4)] = (int)pos;
        if (pos >= 5) last5[fnv1a(P.data() + pos - 5, 5)] = (int)pos;
        if (pos >= 6) last6[fnv1a(P.data() + pos - 6, 6)] = (int)pos;

        int raw_o = 128 + (uint8_t)P[pos];
        D -= (raw_o == 169) - (raw_o == 168); D_empty = false;
        if (P[pos] == '\n') {
            prev_line_start = line_start;
            prev_line_len = (int)pos - line_start;
            line_start = (int)pos + 1;
            commas_in_line = 0;
        } else if (P[pos] == ',') {
            commas_in_line++;
        }
    }
    return total_bits / log2(142.0);
}

int main() {
    ifstream ifs("src/prog.js");
    stringstream ss; ss << ifs.rdbuf();
    string P = ss.str();

    Cfg base; base.name = "baseline";
    double b0 = eval_cfg(P, base);
    printf("%-32s %.2f  (baseline)\n", base.name.c_str(), b0);

    vector<Cfg> tests;
    auto add = [&](string name, auto fn) { Cfg c = base; c.name = name; fn(c); tests.push_back(c); };

    // 1. Test dropping each of the 10 contexts
    const char* cnames[10] = {"''","d","s2","s3","s5","numre","A4","a3+D","word","A8"};
    for (int i = 0; i < 10; i++) add(string("drop:") + cnames[i], [i](Cfg& c){ c.drop_ctx = i; });

    // 2. Test adding new contexts
    const char* anames[] = {"", "match3->ch", "match4->ch", "match3->ch+d", "match4->ch+d", "match_best(3..6)+len",
        "col(0..16)", "line_head2+d", "prev_line_col+d", "num_2prev", "commas_in_line+a1",
        "s4", "s6", "skip(s3+d)", "skip(s4+d)", "A2+d", "A2+D", "d+D", "s2+D", "A12", "digrun+prev",
        "match3->ch+nextA", "match2->ch", "match_best(2..5)_ch", "A6"};
    for (int i = 1; i <= 24; i++) add(string("add:") + anames[i], [i](Cfg& c){ c.add_ctx = i; });

    // 3. Test num_regex variants
    add("num_re: 2prev", [](Cfg& c){ c.num_regex = 1; });
    add("num_re: 0*\\D?0*\\D?0*", [](Cfg& c){ c.num_regex = 2; });
    add("num_re: .?0*.?.?0*", [](Cfg& c){ c.num_regex = 3; });

    // 4. Test q_mode variants
    add("q: (c-1)/(c+1) lr=4.5", [](Cfg& c){ c.q_mode = 1; c.lr = 4.5; });
    add("q: (c-1)/(c+1) lr=15", [](Cfg& c){ c.q_mode = 1; c.lr = 15.0; });
    add("q: (c-1)/(c+1) lr=25", [](Cfg& c){ c.q_mode = 1; c.lr = 25.0; });
    add("q: (c-1)/(c+1) lr=35", [](Cfg& c){ c.q_mode = 1; c.lr = 35.0; });
    add("q: (c-1)/(c+1) lr=45", [](Cfg& c){ c.q_mode = 1; c.lr = 45.0; });
    add("q: (c-1)/(c+1) lr=60", [](Cfg& c){ c.q_mode = 1; c.lr = 60.0; });
    add("q: c^.05-c^-.05 lr=9", [](Cfg& c){ c.q_mode = 2; c.alpha = 0.05; c.lr = 9.0; });
    add("q: c^.1-c^-.1 lr=18", [](Cfg& c){ c.q_mode = 2; c.alpha = 0.1; c.lr = 18.0; });
    add("q: log(c) lr=90", [](Cfg& c){ c.q_mode = 3; c.lr = 90.0; });
    add("q: c^.1-1 lr=9", [](Cfg& c){ c.q_mode = 4; c.alpha = 0.1; c.lr = 9.0; });

    // 5. Test w3 replacements & w4 additions
    const char* w3n[] = {"A2+o","A3+o","a3+o","D+o","d+(o>7)","d+o","s2","A2"};
    for (int i = 1; i <= 7; i++) add(string("w3:") + w3n[i], [i](Cfg& c){ c.w3_mode = i; });
    const char* w4n[] = {"","D+o","a3+D+o","A3+o","s2","d+(o>7)","d+(o>15)","A2","a3+D","d+o"};
    for (int i = 1; i <= 9; i++) add(string("w4:") + w4n[i], [i](Cfg& c){ c.w4_mode = i; c.init = 0.06; });

    // 6. Test adaptive lr
    add("adapt_lr: 6 + 0.02*cnt", [](Cfg& c){ c.adapt_lr = 1; c.lr = 6.0; c.adapt_c = 0.02; });
    add("adapt_lr: 5 + 0.05*cnt", [](Cfg& c){ c.adapt_lr = 1; c.lr = 5.0; c.adapt_c = 0.05; });
    add("adapt_lr: 5 + 0.1*cnt", [](Cfg& c){ c.adapt_lr = 1; c.lr = 5.0; c.adapt_c = 0.1; });
    add("adapt_lr: 4 * cnt^0.2", [](Cfg& c){ c.adapt_lr = 3; c.lr = 4.0; c.adapt_c = 0.2; });
    add("adapt_lr: 4 * cnt^0.3", [](Cfg& c){ c.adapt_lr = 3; c.lr = 4.0; c.adapt_c = 0.3; });

    // 7. Split case
    add("cls: split upper/lower", [](Cfg& c){ c.cls_mode = 1; });

    // 8. Bit XOR
    for (int x : {1, 2, 4, 8, 16, 32, 48, 64, 96, 127})
        add("xor:" + to_string(x), [x](Cfg& c){ c.bit_xor = x; });

    for (auto& t : tests) {
        double v = eval_cfg(P, t);
        printf("%-32s %.2f  (%+.2f)\n", t.name.c_str(), v, v - b0);
    }
    return 0;
}
