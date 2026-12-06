#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <map>
#include <cmath>
#include <cstring>
#include <cassert>
#include <cstdio>
#include <functional>
#include <algorithm>
#include <cstdint>
using namespace std;

vector<uint32_t> id_to_cp;
map<uint32_t, int> cp_to_id;

vector<uint32_t> utf8_decode(const string& s) {
    vector<uint32_t> out;
    for (size_t i = 0; i < s.size(); ) {
        unsigned char c = s[i]; uint32_t cp = 0;
        if (c < 0x80) { cp = c; i += 1; }
        else if ((c & 0xE0) == 0xC0) { cp = ((c & 0x1F) << 6) | (s[i+1] & 0x3F); i += 2; }
        else if ((c & 0xF0) == 0xE0) { cp = ((c & 0x0F) << 12) | ((s[i+1] & 0x3F) << 6) | (s[i+2] & 0x3F); i += 3; }
        else { cp = ((c & 0x07) << 18) | ((s[i+1] & 0x3F) << 12) | ((s[i+2] & 0x3F) << 6) | (s[i+3] & 0x3F); i += 4; }
        out.push_back(cp);
    }
    return out;
}

struct Node { uint64_t mask = 0; int child[35]; Node() { memset(child, -1, sizeof(child)); } };
vector<Node> trie;

const string ALPHA = "_aioeuylrnhtgdskfbpmzcwvxqj\xc3\xa9 .-\xe2\x99\x82'2\xe2\x99\x80";

void load_data() {
    id_to_cp = utf8_decode(ALPHA);
    for (int i = 0; i < 35; i++) cp_to_id[id_to_cp[i]] = i;
    ifstream fin("/Users/senokay/Works/git/golfhorse/pokemon/pokemon.txt");
    string line; trie.emplace_back();
    while (getline(fin, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        auto cps = utf8_decode(line);
        int u = 0;
        for (uint32_t cp : cps) {
            int id = cp_to_id.at(cp);
            if (trie[u].child[id] == -1) { trie[u].child[id] = trie.size(); trie.emplace_back(); }
            trie[u].mask |= (1ULL << id);
            u = trie[u].child[id];
        }
        trie[u].mask |= 1ULL;
    }
}

struct Row { int D; double x[10]; int b, K, L; };
constexpr int HT_BITS = 18, HT_SIZE = 1 << HT_BITS, HT_MASK = HT_SIZE - 1;
uint64_t ht_key[HT_SIZE]; double ht_c0[HT_SIZE], ht_c1[HT_SIZE]; uint32_t ht_gen[HT_SIZE], cur_gen = 0;
inline uint64_t hash64(uint64_t x) { x ^= x >> 30; x *= 0xbf58476d1ce4e5b9ULL; x ^= x >> 27; x *= 0x94d049bb133111ebULL; return x ^ (x >> 31); }
inline int ht_get(uint64_t key) {
    int h = hash64(key) & HT_MASK;
    while (ht_gen[h] == cur_gen) { if (ht_key[h] == key) return h; h = (h + 1) & HT_MASK; }
    ht_gen[h] = cur_gen; ht_key[h] = key; ht_c0[h] = 2.0; ht_c1[h] = 1.0; return h;
}
int path_buf[32];

// j_code:
// -1: -L, -2: ~L, 0..4: order 0..4
// 100: u (exact mode)
// 101: 1-L, 102: -2-L, 103: u&1 (vowel1), 104: skip s[L-2], 105: first_char, 106: prev_l>>2, 107: l<7?s[-1]:...
uint64_t make_key(int L, int jc, int K, int path_len, int u_val, int prev_l) {
    if (jc >= -2 && jc <= 4) {
        int j_val, suf_len = 0;
        if (L < 0) { j_val = (jc == -1) ? 99 : (jc == -2 ? -1 : jc); suf_len = 0; }
        else {
            if (jc == -1) { j_val = -L; suf_len = 0; }
            else if (jc == -2) { j_val = -L - 1; suf_len = 0; }
            else if (jc == 0) { j_val = 0; suf_len = 0; }
            else { j_val = jc; suf_len = (L >= jc) ? jc : min(L, jc - L); }
        }
        uint64_t suf = 0;
        for (int i = path_len - suf_len; i < path_len; i++) suf = (suf << 6) | (uint64_t)path_buf[i];
        return (suf << 24) | ((uint64_t)(suf_len & 7) << 21) | ((uint64_t)((K + 64) & 127) << 14) | ((uint64_t)((j_val + 64) & 255) << 6) | 1ULL;
    } else if (jc == 100) {
        int j_val = (L < 0) ? 99 : (u_val - 40);
        return ((uint64_t)((K + 64) & 127) << 14) | ((uint64_t)((j_val + 64) & 255) << 6) | 2ULL;
    } else if (jc == 101) {
        int j_val = (L < 0) ? 98 : (1 - L);
        return ((uint64_t)((K + 64) & 127) << 14) | ((uint64_t)((j_val + 64) & 255) << 6) | 3ULL;
    } else if (jc == 102) {
        int j_val = (L < 0) ? 97 : (-2 - L);
        return ((uint64_t)((K + 64) & 127) << 14) | ((uint64_t)((j_val + 64) & 255) << 6) | 4ULL;
    } else if (jc == 103) {
        int v1 = (path_len == 0) ? 2 : (path_buf[path_len-1] < 7 ? 1 : 0);
        return ((uint64_t)v1 << 24) | ((uint64_t)((K + 64) & 127) << 14) | 5ULL;
    } else if (jc == 104) {
        uint64_t sc = (path_len >= 2) ? path_buf[path_len-2] : 63;
        return (sc << 24) | ((uint64_t)((K + 64) & 127) << 14) | 6ULL;
    } else if (jc == 105) {
        uint64_t fc = (path_len >= 1) ? path_buf[0] : 63;
        return (fc << 24) | ((uint64_t)((K + 64) & 127) << 14) | 7ULL;
    } else if (jc == 106) {
        uint64_t pl = (prev_l < 0) ? 63 : (prev_l >> 2);
        return (pl << 24) | ((uint64_t)((K + 64) & 127) << 14) | 8ULL;
    } else if (jc == 107) { // last char + vowel of prev char (s[-1], u>>1)
        uint64_t c1 = (path_len >= 1) ? path_buf[path_len-1] : 63;
        uint64_t v2 = (path_len >= 2) ? (path_buf[path_len-2] < 7 ? 1 : 0) : 2;
        return (c1 << 30) | (v2 << 24) | ((uint64_t)((K + 64) & 127) << 14) | 9ULL;
    }
    return 0;
}

// uMode:
// 0: 2*u&2|l<7 (init 0)
// 1: 2*u&2|l<7 (init 1)
// 2: 2*u&2|l<7 + distinct L=1 (code 112)
// 3: 2*u&6|l<7 (3-bit)
// 4: 2*u&14|l<7 (4-bit)
// 5: 3-class 2-char: 3*(u%3)+(l<7)+(l<14)
// 6: (2*u&2|l<7) + 4*(L>2)
// 7: (u&1)*4 + (l<7)*2 + (l<14) (prev V/C + cur 3-class, 6 states)
// 8: l>>3 (last letter's ~l>>3 quarter, 5 states)
// 9: (u&3)*2 + (l<7) -> same as 3-bit
// 10: (2*u&2|l<7) + 4*(L>1)
vector<Row> collect(const vector<int>& ctxs, int uMode = 0, int skipMode = 1) {
    // skipMode: 0=none, 1=j>L, 2=j>L+1, 3=j>L and also skip j>0 at root!
    cur_gen++;
    if (cur_gen == 0) { memset(ht_gen, 0, sizeof(ht_gen)); cur_gen = 1; }
    vector<Row> rows; rows.reserve(36000);
    function<void(int, int, int, int)> dfs = [&](int u_node, int L, int path_len, int u_val) {
        uint64_t mask = trie[u_node].mask;
        int l = 0, prev_l = -1;
        for (;;) {
            int b = (l == 0) ? ((mask & 1ULL) ? 1 : 0) : ((trie[u_node].child[l] != -1) ? 1 : 0);
            auto do_dec = [&](int K, int bit) {
                Row r; r.D = ctxs.size(); r.b = bit; r.K = K; r.L = L;
                int slots[10];
                for (int k = 0; k < r.D; k++) {
                    int jc = ctxs[k];
                    bool sk = false;
                    if (jc > 0 && jc <= 4) {
                        if (skipMode == 1 && L > 0 && jc > L) sk = true;
                        if (skipMode == 2 && L > 0 && jc > L + 1) sk = true;
                        if (skipMode == 3 && ((L < 0) || jc > L)) sk = true;
                    }
                    if (sk) { slots[k] = -1; r.x[k] = 0.0; }
                    else { int h = ht_get(make_key(L, jc, K, path_len, u_val, prev_l)); slots[k] = h; r.x[k] = log(ht_c0[h] / ht_c1[h]); }
                }
                rows.push_back(r);
                for (int k = 0; k < r.D; k++) if (slots[k] >= 0) {
                    if (bit) ht_c1[slots[k]] += 2.0; else ht_c0[slots[k]] += 1.0;
                }
            };
            do_dec(l, b);
            if (b) {
                if (l > 0) {
                    path_buf[path_len] = l;
                    int v = (l < 7) ? 1 : 0;
                    int next_u = 0;
                    if (uMode == 0) next_u = (u_val < 0 ? 0 : ((2 * u_val) & 2)) | v;
                    else if (uMode == 1) next_u = (u_val < 0 ? 2 : ((2 * u_val) & 2)) | v;
                    else if (uMode == 2) next_u = (u_val < 0 ? (4 + v) : (((2 * (u_val & 1)) & 2) | v));
                    else if (uMode == 3) next_u = (u_val < 0 ? 0 : ((2 * u_val) & 6)) | v;
                    else if (uMode == 4) next_u = (u_val < 0 ? 0 : ((2 * u_val) & 14)) | v;
                    else if (uMode == 5) { int c = (l < 7) + (l < 14); next_u = (u_val < 0 ? 0 : 3*(u_val%3)) + c; }
                    else if (uMode == 6) { int base = (u_val < 0 ? 0 : ((2 * (u_val&3)) & 2)) | v; next_u = base + 4*(path_len >= 2); }
                    else if (uMode == 7) { int c = (l < 7) + (l < 14); int pv = (u_val < 0 ? 0 : (u_val%3 == 2)); next_u = pv*3 + c; }
                    else if (uMode == 8) next_u = l >> 3;
                    else if (uMode == 10) { int base = (u_val < 0 ? 0 : ((2 * (u_val&3)) & 2)) | v; next_u = base + 4*(path_len >= 1); }
                    dfs(trie[u_node].child[l], (L < 0) ? 1 : (L + 1), path_len + 1, next_u);
                    prev_l = l;
                }
                int more = 0;
                for (int c = l + 1; c <= 34; c++) if (trie[u_node].child[c] != -1) { more = 1; break; }
                do_dec((~l) >> 3, more);
                if (!more) break;
            }
            l++;
        }
    };
    dfs(0, -1, 0, -1);
    return rows;
}

double fit3g(const vector<Row>& rows, int D) {
    auto gfn = [](const Row& r){ return r.K < 0 ? 2 : (r.K == 0 ? 1 : 0); };
    double total = 0;
    for (int g = 0; g < 3; g++) {
        vector<const Row*> grp;
        for (const auto& r : rows) if (gfn(r) == g) grp.push_back(&r);
        vector<double> w(D, 0.2);
        for (int iter = 0; iter < 25; iter++) {
            vector<double> grad(D, 0.0); vector<vector<double>> H(D, vector<double>(D, 0.0));
            for (int i = 0; i < D; i++) H[i][i] = 1e-4;
            for (const Row* r : grp) {
                double z = 0; for (int k = 0; k < D; k++) z += w[k] * r->x[k];
                double p1 = 1.0 / (1.0 + exp(z)), d1 = (r->b ? 1.0 : 0.0) - p1, d2 = p1 * (1.0 - p1);
                for (int i = 0; i < D; i++) { grad[i] += d1 * r->x[i]; for (int j = i; j < D; j++) H[i][j] += d2 * r->x[i] * r->x[j]; }
            }
            for (int i = 0; i < D; i++) for (int j = 0; j < i; j++) H[i][j] = H[j][i];
            vector<vector<double>> A = H; vector<double> rhs = grad;
            for (int i = 0; i < D; i++) {
                int piv = i; for (int r = i + 1; r < D; r++) if (fabs(A[r][i]) > fabs(A[piv][i])) piv = r;
                swap(A[i], A[piv]); swap(rhs[i], rhs[piv]);
                if (fabs(A[i][i]) < 1e-12) continue;
                for (int r = i + 1; r < D; r++) { double m = A[r][i]/A[i][i]; for (int c = i; c < D; c++) A[r][c] -= m*A[i][c]; rhs[r] -= m*rhs[i]; }
            }
            vector<double> st(D, 0.0);
            for (int i = D - 1; i >= 0; i--) {
                if (fabs(A[i][i]) < 1e-12) continue;
                double s = rhs[i]; for (int c = i + 1; c < D; c++) s -= A[i][c] * st[c];
                st[i] = max(-1.0, min(1.0, s / A[i][i]));
                w[i] -= st[i];
            }
        }
        double loss = 0;
        for (const Row* r : grp) {
            double z = 0; for (int k = 0; k < D; k++) z += w[k] * r->x[k];
            double sz = r->b ? z : -z; loss += (sz > 30.0) ? sz : log1p(exp(sz));
        }
        total += loss / log(142.0);
    }
    return total;
}

int main() {
    load_data();
    vector<int> ctx7 = {-1, 0, 1, -2, 2, 3, 100};

    printf("=== 1. uMode COMPARISON ON ctx7 + j>L|| (3g continuous) ===\n");
    const char* unames[] = {"0: 2*u&2|l<7 (base)", "1: init u=1", "2: distinct L=1 (112)", "3: 3-bit 2*u&6|l<7",
                            "4: 4-bit 2*u&14|l<7", "5: 3-cls 2-char", "6: u2 + 4*(L>2)", "7: prevV+cur3cls",
                            "8: l>>3", "", "10: u2 + 4*(L>1)"};
    for (int um : {0, 1, 2, 3, 4, 5, 6, 7, 8, 10}) {
        auto rs = collect(ctx7, um, 1);
        printf("  %-24s: 3g=%.3f B\n", unames[um], fit3g(rs, 7));
    }

    printf("\n=== 2. skipMode COMPARISON ===\n");
    for (int sm : {0, 1, 2, 3}) {
        auto rs = collect(ctx7, 0, sm);
        printf("  skipMode=%d: 3g=%.3f B\n", sm, fit3g(rs, 7));
    }

    printf("\n=== 3. DROP ~L OR REPLACE ~L OR ADD 8th CTX (on ctx7 + j>L||) ===\n");
    {
        vector<int> noTilde = {-1, 0, 1, 2, 3, 100};
        printf("  drop ~L (6 ctx, -4 B code):        3g=%.3f B\n", fit3g(collect(noTilde, 0, 1), 6));
    }
    struct C8 { int code; const char* nm; };
    vector<C8> c8s = {
        {4,   "order 4"},
        {101, "1-L"},
        {102, "-2-L"},
        {103, "u1 (v[-1])"},
        {104, "skip s[L-2]"},
        {105, "first_char"},
        {106, "prev_l>>2"},
        {107, "s[-1]+v[-2]"},
    };
    for (auto& c : c8s) {
        auto ctx8 = ctx7; ctx8.push_back(c.code);
        printf("  + %-14s (8 ctx):           3g=%.3f B\n", c.nm, fit3g(collect(ctx8, 0, 1), 8));
    }
    return 0;
}
