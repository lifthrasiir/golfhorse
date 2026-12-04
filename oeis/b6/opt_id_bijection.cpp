#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <set>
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

double eval_w3(const string& P, double init = 0.08, double alpha = 0.15, double lr = 16.0) {
    G_TBL.clear();
    const size_t N = P.size();
    string A(N, 0);
    for (size_t i = 0; i < N; i++) A[i] = cls_char(P[i]);

    unordered_map<uint64_t, array<double, 10>> wm_w, wm_v, wm_u;
    auto get_w = [&](unordered_map<uint64_t, array<double, 10>>& m, uint64_t k) -> double* {
        auto it = m.find(k);
        if (it == m.end()) { array<double, 10> a; a.fill(init); it = m.emplace(k, a).first; }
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
        double* v = get_w(wm_v, d_key);

        int ch = (uint8_t)P[pos];
        int o = 1;
        for (int bit = 6; bit >= 0; bit--) {
            int b = (ch >> bit) & 1;
            double* w = get_w(wm_w, o);
            double* u = get_w(wm_u, a2_key * 131 + o);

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
                q[j] = 1.0 - pow(c, -alpha);
            }
            double p = 1.0 / (1.0 + t);
            total_bits -= log2(b ? p : (1.0 - p));
            double err = b - p;
            for (int j = 0; j < 10; j++) {
                double e = err * q[j] / lr;
                w[j] -= e; v[j] -= e; u[j] -= e;
                uint32_t idx = idxs[j];
                if (b) { G_TBL.g1[idx] = 6.0 - bit_not_js(G_TBL.g1[idx] * 0.8); G_TBL.g0[idx] *= 0.92; }
                else   { G_TBL.g0[idx] = 6.0 - bit_not_js(G_TBL.g0[idx] * 0.8); G_TBL.g1[idx] *= 0.92; }
            }
            o += o + b;
        }
        if (o == 169) { D -= 1; D_empty = false; }
        else if (o == 168) { D += 1; D_empty = false; }
    }
    return total_bits / log2(141.0);
}

int main(int argc, char** argv) {
    if (argc < 3) return 1;
    ifstream ifs(argv[1]); stringstream ss; ss << ifs.rdbuf();
    string P = ss.str();

    // Find all standalone 1-letter identifier positions (outside template literals / strings!)
    vector<int> id_pos;
    vector<char> orig_id;
    bool in_bt = false, in_sq = false;
    for (int i = 0; i < (int)P.size(); i++) {
        char c = P[i];
        if (!in_sq && c == '`') { in_bt = !in_bt; continue; }
        if (!in_bt && c == '\'') { in_sq = !in_sq; continue; }
        if (in_bt || in_sq) continue;
        if (isalpha(c)) {
            bool prev_ok = (i == 0) || (!is_word(P[i - 1]) && (P[i - 1] != '.' || (i >= 2 && P[i - 2] == '.')));
            bool next_ok = (i + 1 == (int)P.size()) || !is_word(P[i + 1]);
            if (prev_ok && next_ok) {
                id_pos.push_back(i);
                orig_id.push_back(c);
            }
        }
    }

    // Collect distinct active identifiers
    set<char> active_set(orig_id.begin(), orig_id.end());
    vector<char> all_letters;
    for (char c = 'a'; c <= 'z'; c++) all_letters.push_back(c);
    for (char c = 'A'; c <= 'Z'; c++) all_letters.push_back(c);

    // Bijection map: cur_map[orig_c] = current char
    char cur_map[128];
    for (int i = 0; i < 128; i++) cur_map[i] = (char)i;
    auto build_P = [&]() {
        string Q = P;
        for (size_t k = 0; k < id_pos.size(); k++) Q[id_pos[k]] = cur_map[(int)orig_id[k]];
        return Q;
    };

    double best = eval_w3(build_P());
    fprintf(stderr, "ID bijection start: %.3f (%zu distinct ids, %zu occurrences)\n", best, active_set.size(), id_pos.size());

    // Note: first char of P cannot start with 'z' or >= 0x70? Wait: 'z' is 122, first char of work_prog2 is 'z' (122) — check!
    // Actually R=i=5 in build_new.js worked with 'z' (122)! Let's keep track of all swaps/renames.
    vector<char> orig_list(active_set.begin(), active_set.end());

    // Greedy steepest-descent / hill-climbing over:
    // 1) All swaps of 2 active ids
    // 2) All renames of 1 active id to an unused letter
    for (int round = 0; round < 6; round++) {
        bool improved = false;
        // Try all renames to unused letters first
        for (char orig_c : orig_list) {
            char c_now = cur_map[(int)orig_c];
            bool used[128] = {false};
            for (char oc : orig_list) used[(int)cur_map[(int)oc]] = true;
            char best_t = c_now;
            for (char t : all_letters) {
                if (used[(int)t]) continue;
                cur_map[(int)orig_c] = t;
                double v = eval_w3(build_P());
                if (v < best - 1e-4) {
                    best = v; best_t = t; improved = true;
                    fprintf(stderr, "  r%d rename %c->%c => %.3f\n", round, c_now, t, best);
                }
            }
            cur_map[(int)orig_c] = best_t;
        }
        // Try all pairwise swaps of active ids
        for (size_t i = 0; i < orig_list.size(); i++) {
            for (size_t j = i + 1; j < orig_list.size(); j++) {
                char a = orig_list[i], b = orig_list[j];
                swap(cur_map[(int)a], cur_map[(int)b]);
                double v = eval_w3(build_P());
                if (v < best - 1e-4) {
                    best = v; improved = true;
                    fprintf(stderr, "  r%d swap %c<->%c => %.3f\n", round, cur_map[(int)b], cur_map[(int)a], best);
                } else {
                    swap(cur_map[(int)a], cur_map[(int)b]);
                }
            }
        }
        if (!improved) break;
    }

    ofstream ofs(argv[2]);
    ofs << build_P();
    printf("BIJECTION BEST: %.3f\n", best);
    return 0;
}
