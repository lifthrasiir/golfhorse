// Reads prog paths from stdin (one per line) and prints "score path" for each using exact w3 + /0*.?.?0*$/ model!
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

double eval_w3(const string& P, double init = 0.08, double alpha = 0.15, double lr = 16.5) {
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

// Recompute A+=d / A-=d block from (count, rest) pairs
string build_delta_block(const vector<pair<int, string>>& items) {
    string out;
    int cur = 0;
    for (auto& [cnt, rest] : items) {
        int d = cnt - cur;
        cur = cnt;
        // rest starts with e.g. "S(A", has "A+=X," or "A-=X,"
        // Actually store prefix (e.g. "S(") and suffix (e.g. ",n=>...)")
        out += rest.substr(0, 2); // "S(" or "F(" or "T(" or "L("
        if (d >= 0) out += "A+=" + to_string(d);
        else out += "A-=" + to_string(-d);
        out += rest.substr(2) + "\n";
    }
    return out;
}

int main(int argc, char** argv) {
    if (argc >= 3 && string(argv[1]) == "eval") {
        ifstream ifs(argv[2]); stringstream ss; ss << ifs.rdbuf();
        printf("%.4f\n", eval_w3(ss.str()));
        return 0;
    }
    if (argc >= 4 && string(argv[1]) == "osd") {
        // Optimize line order of:
        // 1) delta block (lines after "A=0" matching /^[SFTL]\(A[+-]=\d+,/)
        // 2) g3 block (first 7 lines of s=`...`)
        // 3) console.log 3 lines
        ifstream ifs(argv[2]); stringstream ss; ss << ifs.rdbuf();
        string P = ss.str();
        vector<string> lines;
        {
            string line;
            istringstream ls(P);
            while (getline(ls, line)) lines.push_back(line);
        }
        // Find delta block
        int d_start = -1, d_end = -1;
        for (int i = 0; i < (int)lines.size(); i++) {
            if (lines[i] == "A=0") { d_start = i + 1; break; }
        }
        vector<pair<int, string>> delta_items;
        int cur_A = 0;
        for (int i = d_start; i < (int)lines.size(); i++) {
            const string& l = lines[i];
            if (l.size() > 6 && (l[0]=='S'||l[0]=='F'||l[0]=='T'||l[0]=='L') && l[1]=='(' && l[2]=='A' && (l[3]=='+'||l[3]=='-') && l[4]=='=') {
                size_t comma = l.find(',');
                int d = stoi(l.substr(5, comma - 5));
                if (l[3] == '-') d = -d;
                cur_A += d;
                delta_items.push_back({cur_A, l.substr(0, 2) + l.substr(comma)});
                d_end = i + 1;
            } else break;
        }
        string pre_delta, post_delta;
        for (int i = 0; i < d_start; i++) pre_delta += lines[i] + "\n";
        for (int i = d_end; i < (int)lines.size(); i++) {
            post_delta += lines[i];
            if (i + 1 < (int)lines.size()) post_delta += "\n";
        }
        auto make_prog = [&](const vector<pair<int, string>>& items) {
            return pre_delta + build_delta_block(items) + post_delta;
        };
        double best = eval_w3(make_prog(delta_items));
        fprintf(stderr, "OSD start: %.3f (%zu items)\n", best, delta_items.size());

        // Fast greedy move search (sampled + full passes)
        uint64_t rng = 123456789ULL;
        auto rnd = [&](int m) { rng = rng * 6364136223846793005ULL + 1; return (int)((rng >> 33) % m); };
        int n = (int)delta_items.size();
        // Try moves to nearby or same-count or random positions
        for (int iter = 0; iter < 1200; iter++) {
            int i = rnd(n);
            int j = (iter % 3 == 0) ? max(0, min(n - 1, i + rnd(15) - 7)) : rnd(n);
            if (i == j) continue;
            auto cand = delta_items;
            auto item = cand[i];
            cand.erase(cand.begin() + i);
            cand.insert(cand.begin() + j, item);
            double v = eval_w3(make_prog(cand));
            if (v < best - 1e-4) {
                best = v;
                delta_items = move(cand);
                fprintf(stderr, "  iter %d: move %d->%d => %.3f\n", iter, i, j, best);
            }
        }
        ofstream ofs(argv[3]);
        ofs << make_prog(delta_items);
        printf("OSD BEST: %.3f\n", best);
        return 0;
    }
    return 0;
}
