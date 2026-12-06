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

// Fast UTF-8 decoder for pokemon.txt
vector<vector<int>> words;
vector<uint32_t> id_to_cp;
map<uint32_t, int> cp_to_id;

vector<uint32_t> utf8_decode(const string& s) {
    vector<uint32_t> out;
    for (size_t i = 0; i < s.size(); ) {
        unsigned char c = s[i];
        uint32_t cp = 0;
        if (c < 0x80) { cp = c; i += 1; }
        else if ((c & 0xE0) == 0xC0) { cp = ((c & 0x1F) << 6) | (s[i+1] & 0x3F); i += 2; }
        else if ((c & 0xF0) == 0xE0) { cp = ((c & 0x0F) << 12) | ((s[i+1] & 0x3F) << 6) | (s[i+2] & 0x3F); i += 3; }
        else { cp = ((c & 0x07) << 18) | ((s[i+1] & 0x3F) << 12) | ((s[i+2] & 0x3F) << 6) | (s[i+3] & 0x3F); i += 4; }
        out.push_back(cp);
    }
    return out;
}

struct Node {
    uint64_t mask = 0;
    int child[35];
    Node() { memset(child, -1, sizeof(child)); }
};
vector<Node> trie;

// Current baseline alphabet: "_aioruylehtngdskfbmpczwvxq'é j-♂.2♀"
const string BASE_ALPHA = "_aioruylehtngdskfbmpczwvxq'\xc3\xa9 j-\xe2\x99\x82.2\xe2\x99\x80";

void load_data() {
    auto alpha_cps = utf8_decode(BASE_ALPHA);
    assert(alpha_cps.size() == 35);
    id_to_cp = alpha_cps;
    for (int i = 0; i < 35; i++) cp_to_id[alpha_cps[i]] = i;

    ifstream fin("/Users/senokay/Works/git/golfhorse/pokemon/pokemon.txt");
    string line;
    trie.emplace_back();
    while (getline(fin, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        auto cps = utf8_decode(line);
        int u = 0;
        for (uint32_t cp : cps) {
            int id = cp_to_id.at(cp);
            if (trie[u].child[id] == -1) {
                trie[u].child[id] = trie.size();
                trie.emplace_back();
            }
            trie[u].mask |= (1ULL << id);
            u = trie[u].child[id];
        }
        trie[u].mask |= 1ULL;
    }
}

struct Row {
    int nctx;
    double x[10];
    double tot[10]; // c0 + c1
    int b;
    int K; // l for E/L (0..34), negative for M
    int L; // -1 at root, 1..max at depth >= 1
    int l; // current l (0..34)
    int prev_l; // previous child l (-1 if none)
    int is_word; // whether current node was a word (E=1)
};

constexpr int HT_BITS = 18;
constexpr int HT_SIZE = 1 << HT_BITS;
constexpr int HT_MASK = HT_SIZE - 1;
uint64_t ht_key[HT_SIZE];
double ht_c0[HT_SIZE], ht_c1[HT_SIZE];
uint32_t ht_gen[HT_SIZE];
uint32_t cur_gen = 0;

inline uint64_t hash64(uint64_t x) {
    x ^= x >> 30; x *= 0xbf58476d1ce4e5b9ULL;
    x ^= x >> 27; x *= 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

double prior0 = 2.0, prior1 = 1.0, inc0 = 1.0, inc1 = 2.0;
double cap_val = 1e9; // optional halving cap

inline int ht_get(uint64_t key) {
    int h = hash64(key) & HT_MASK;
    while (ht_gen[h] == cur_gen) {
        if (ht_key[h] == key) return h;
        h = (h + 1) & HT_MASK;
    }
    ht_gen[h] = cur_gen;
    ht_key[h] = key;
    ht_c0[h] = prior0;
    ht_c1[h] = prior1;
    return h;
}

// Vowel check: a,e,i,o,u,y? Let's define vowel set (a,e,i,o,u)
bool is_vowel(int id) {
    uint32_t cp = id_to_cp[id];
    return cp=='a'||cp=='e'||cp=='i'||cp=='o'||cp=='u';
}

struct ModelCfg {
    vector<int> ctxs; // -1: -L, -2: ~L, 0..4: order 0..4, 10: 1-L, 11: -2-L, 20: vowel3, 21: vowel4, 22: first_char, 23: last_char+L, 24: prev_l_grp, 25: vowel2, 26: skip_ctx(s[-2])
    int mMode = 0; // 0: ~l>>3, 1: ~l>>4, 2: ~l>>2, 3: ~l>>1, 4: ~l, 5: -(l/6+1), 6: -(l/5+1), 7: -(l/10+1), 8: -(l/7+1), 9: -(l>0?1:2)
    double p0 = 2.0, p1 = 1.0, d0 = 1.0, d1 = 2.0;
    double cap = 1e9;
};

int path_buf[32];
int ord_to_base[35];

int get_mkey(int l, int mMode) {
    switch (mMode) {
        case 0: return (~l) >> 3;
        case 1: return (~l) >> 4;
        case 2: return (~l) >> 2;
        case 3: return (~l) >> 1;
        case 4: return ~l;
        case 5: return -(l / 6 + 1);
        case 6: return -(l / 5 + 1);
        case 7: return -(l / 10 + 1);
        case 8: return -(l / 7 + 1);
        case 9: return -(l > 0 ? 1 : 2);
        case 10: return -(l / 9 + 1);
        case 11: return -(l / 12 + 1);
    }
    return (~l) >> 3;
}

uint64_t make_ctx_key(int L, int j_code, int K, int path_len, int prev_l, int is_word) {
    int tag = 0;
    uint64_t val = 0;
    if (j_code >= -2 && j_code <= 4) {
        int j_val, suf_len = 0;
        if (L < 0) {
            j_val = (j_code == -1) ? 99 : (j_code == -2 ? -1 : j_code);
            suf_len = 0;
        } else {
            if (j_code == -1) { j_val = -L; suf_len = 0; }
            else if (j_code == -2) { j_val = -L - 1; suf_len = 0; }
            else if (j_code == 0) { j_val = 0; suf_len = 0; }
            else {
                j_val = j_code;
                suf_len = (L >= j_code) ? j_code : min(L, j_code - L);
            }
        }
        uint64_t suf = 0;
        for (int i = path_len - suf_len; i < path_len; i++) suf = (suf << 6) | (uint64_t)path_buf[i];
        return (suf << 24) | ((uint64_t)(suf_len & 7) << 21) | ((uint64_t)((K + 64) & 127) << 14) | ((uint64_t)((j_val + 64) & 255) << 6) | 1ULL;
    } else if (j_code == 10) { // 1-L
        int j_val = (L < 0) ? 98 : (1 - L);
        return ((uint64_t)((K + 64) & 127) << 14) | ((uint64_t)((j_val + 64) & 255) << 6) | 2ULL;
    } else if (j_code == 11) { // -2-L
        int j_val = (L < 0) ? 97 : (-2 - L);
        return ((uint64_t)((K + 64) & 127) << 14) | ((uint64_t)((j_val + 64) & 255) << 6) | 3ULL;
    } else if (j_code == 20 || j_code == 21 || j_code == 25) { // vowel class last 3 / 4 / 2
        int w = (j_code == 25) ? 2 : (j_code == 20 ? 3 : 4);
        uint64_t mask = 1;
        for (int i = max(0, path_len - w); i < path_len; i++) {
            mask = (mask << 1) | (is_vowel(path_buf[i]) ? 1 : 0);
        }
        return (mask << 24) | ((uint64_t)((K + 64) & 127) << 14) | ((uint64_t)j_code << 6) | 4ULL;
    } else if (j_code == 22) { // first char
        uint64_t fc = (path_len > 0) ? path_buf[0] : 63;
        return (fc << 24) | ((uint64_t)((K + 64) & 127) << 14) | 5ULL;
    } else if (j_code == 23) { // last char + L
        uint64_t lc = (path_len > 0) ? path_buf[path_len - 1] : 63;
        uint64_t d = (L < 0) ? 0 : L;
        return (lc << 30) | (d << 24) | ((uint64_t)((K + 64) & 127) << 14) | 6ULL;
    } else if (j_code == 24) { // prev_l >> 2
        uint64_t pl = (prev_l < 0) ? 63 : (prev_l >> 2);
        return (pl << 24) | ((uint64_t)((K + 64) & 127) << 14) | 7ULL;
    } else if (j_code == 26) { // skip bigram: s[L-2]
        uint64_t sc = (path_len >= 2) ? path_buf[path_len - 2] : 63;
        return (sc << 24) | ((uint64_t)((K + 64) & 127) << 14) | 8ULL;
    } else if (j_code == 27) { // is_word + L
        uint64_t d = (L < 0) ? 0 : L;
        return ((uint64_t)is_word << 30) | (d << 24) | ((uint64_t)((K + 64) & 127) << 14) | 9ULL;
    }
    return 0;
}

vector<Row> collect_rows(const ModelCfg& cfg) {
    cur_gen++;
    if (cur_gen == 0) { memset(ht_gen, 0, sizeof(ht_gen)); cur_gen = 1; }
    prior0 = cfg.p0; prior1 = cfg.p1; inc0 = cfg.d0; inc1 = cfg.d1; cap_val = cfg.cap;
    for (int i = 1; i <= 34; i++) ord_to_base[i] = i;

    vector<Row> rows;
    rows.reserve(12000);

    function<void(int, int, int)> dfs = [&](int u, int L, int path_len) {
        uint64_t mask = trie[u].mask;
        int l = 0;
        int prev_l = -1;
        int is_word = (mask & 1ULL) ? 1 : 0;
        for (;;) {
            int b = (l == 0) ? is_word : ((trie[u].child[ord_to_base[l]] != -1) ? 1 : 0);
            // Record E/L decision
            {
                Row r;
                r.nctx = cfg.ctxs.size();
                r.b = b; r.K = l; r.L = L; r.l = l; r.prev_l = prev_l; r.is_word = is_word;
                int slots[10];
                for (int k = 0; k < r.nctx; k++) {
                    int h = ht_get(make_ctx_key(L, cfg.ctxs[k], l, path_len, prev_l, is_word));
                    slots[k] = h;
                    r.x[k] = log(ht_c0[h] / ht_c1[h]);
                    r.tot[k] = ht_c0[h] + ht_c1[h];
                }
                rows.push_back(r);
                for (int k = 0; k < r.nctx; k++) {
                    if (b) ht_c1[slots[k]] += inc1;
                    else   ht_c0[slots[k]] += inc0;
                    if (ht_c0[slots[k]] + ht_c1[slots[k]] > cap_val) {
                        ht_c0[slots[k]] = ht_c0[slots[k]] * 0.5 + 0.5;
                        ht_c1[slots[k]] = ht_c1[slots[k]] * 0.5 + 0.5;
                    }
                }
            }
            if (b) {
                if (l > 0) {
                    int bc = ord_to_base[l];
                    path_buf[path_len] = bc;
                    dfs(trie[u].child[bc], (L < 0) ? 1 : (L + 1), path_len + 1);
                    prev_l = l;
                }
                int more = 0;
                for (int c = l + 1; c <= 34; c++) if (trie[u].child[ord_to_base[c]] != -1) { more = 1; break; }
                int mK = get_mkey(l, cfg.mMode);
                {
                    Row r;
                    r.nctx = cfg.ctxs.size();
                    r.b = more; r.K = mK; r.L = L; r.l = l; r.prev_l = prev_l; r.is_word = is_word;
                    int slots[10];
                    for (int k = 0; k < r.nctx; k++) {
                        int h = ht_get(make_ctx_key(L, cfg.ctxs[k], mK, path_len, prev_l, is_word));
                        slots[k] = h;
                        r.x[k] = log(ht_c0[h] / ht_c1[h]);
                        r.tot[k] = ht_c0[h] + ht_c1[h];
                    }
                    rows.push_back(r);
                    for (int k = 0; k < r.nctx; k++) {
                        if (more) ht_c1[slots[k]] += inc1;
                        else      ht_c0[slots[k]] += inc0;
                        if (ht_c0[slots[k]] + ht_c1[slots[k]] > cap_val) {
                            ht_c0[slots[k]] = ht_c0[slots[k]] * 0.5 + 0.5;
                            ht_c1[slots[k]] = ht_c1[slots[k]] * 0.5 + 0.5;
                        }
                    }
                }
                if (!more) break;
            }
            l++;
        }
    };
    dfs(0, -1, 0);
    return rows;
}

// Exact Newton-Raphson solver for logistic regression on a subset of rows
// Returns minimum loss in base-142 bytes and optimal weights w (size d)
double fit_group(const vector<const Row*>& grp, int d, bool use_bias, vector<double>& w_out, double conf_alpha = 0.0, double conf_beta = 0.0) {
    int D = d + (use_bias ? 1 : 0);
    vector<double> w(D, 0.2);
    if (use_bias) w[d] = 0.0;

    auto get_feat = [&](const Row* r, int k) -> double {
        if (k == d) return 1.0;
        double v = r->x[k];
        if (conf_alpha != 0.0) {
            v *= (1.0 - conf_alpha / (r->tot[k] + conf_beta));
        }
        return v;
    };

    double f[12];
    for (int iter = 0; iter < 25; iter++) {
        vector<double> g(D, 0.0);
        vector<vector<double>> H(D, vector<double>(D, 0.0));
        for (int i = 0; i < D; i++) H[i][i] = 1e-4;
        for (const Row* r : grp) {
            double z = 0.0;
            for (int k = 0; k < D; k++) { f[k] = get_feat(r, k); z += w[k] * f[k]; }
            double p1 = 1.0 / (1.0 + exp(z)); // P(b=1)
            double err = (r->b ? 1.0 : 0.0) - p1; // d(loss)/dz = (b=1 ? 1-p1 : -p1) -> wait:
            // loss = b ? log(1+exp(z)) : log(1+exp(-z))
            // d(loss)/dz = b ? exp(z)/(1+exp(z)) = 1-p1 : -1/(1+exp(z)) = -p1
            // Notice: (b ? 1-p1 : -p1) = b - p1!
            double d1 = (r->b ? 1.0 : 0.0) - p1;
            double d2 = p1 * (1.0 - p1);
            for (int i = 0; i < D; i++) {
                g[i] += d1 * f[i];
                for (int j = i; j < D; j++) H[i][j] += d2 * f[i] * f[j];
            }
        }
        for (int i = 0; i < D; i++) for (int j = 0; j < i; j++) H[i][j] = H[j][i];
        // Solve H * step = g via Gaussian elimination
        vector<vector<double>> A = H;
        vector<double> rhs = g;
        for (int i = 0; i < D; i++) {
            int piv = i;
            for (int r = i + 1; r < D; r++) if (fabs(A[r][i]) > fabs(A[piv][i])) piv = r;
            swap(A[i], A[piv]); swap(rhs[i], rhs[piv]);
            if (fabs(A[i][i]) < 1e-12) continue;
            for (int r = i + 1; r < D; r++) {
                double mul = A[r][i] / A[i][i];
                for (int c = i; c < D; c++) A[r][c] -= mul * A[i][c];
                rhs[r] -= mul * rhs[i];
            }
        }
        vector<double> step(D, 0.0);
        for (int i = D - 1; i >= 0; i--) {
            if (fabs(A[i][i]) < 1e-12) continue;
            double s = rhs[i];
            for (int c = i + 1; c < D; c++) s -= A[i][c] * step[c];
            step[i] = s / A[i][i];
        }
        double maxs = 0.0;
        for (int i = 0; i < D; i++) {
            // clamp step
            if (step[i] > 1.0) step[i] = 1.0;
            if (step[i] < -1.0) step[i] = -1.0;
            w[i] -= step[i];
            maxs = max(maxs, fabs(step[i]));
        }
        if (maxs < 1e-8) break;
    }
    double loss = 0.0;
    for (const Row* r : grp) {
        double z = 0.0;
        for (int k = 0; k < D; k++) z += w[k] * get_feat(r, k);
        double sz = r->b ? z : -z;
        loss += (sz > 30.0) ? sz : log1p(exp(sz));
    }
    w_out = w;
    return loss / log(142.0);
}

double eval_partition(const vector<Row>& rows, int d, function<int(const Row&)> gfn, bool use_bias = false, bool print_w = false, double ca = 0, double cb = 0) {
    map<int, vector<const Row*>> grps;
    for (const auto& r : rows) grps[gfn(r)].push_back(&r);
    double total = 0.0;
    for (auto& [gid, vec] : grps) {
        vector<double> w;
        double l = fit_group(vec, d, use_bias, w, ca, cb);
        total += l;
        if (print_w) {
            printf("  grp %2d (n=%5zu, %7.2f B):", gid, vec.size(), l);
            for (double v : w) printf(" %+.3f", v);
            printf("\n");
        }
    }
    return total;
}

int main() {
    load_data();
    ModelCfg base;
    base.ctxs = {-1, 0, 1, -2, 2, 3}; // [-L, 0, 1, ~L, 2, 3]
    auto rows = collect_rows(base);

    // Check exact baseline with "92867756"/5-1
    {
        string digs = "92867756";
        double loss = 0;
        for (const auto& r : rows) {
            double z = 0;
            int off = (r.K < 0) ? 2 : 0;
            for (int k = 0; k < 6; k++) z += ((digs[k + off] - '0') / 5.0 - 1.0) * r.x[k];
            double sz = r.b ? z : -z;
            loss += (sz > 30.0) ? sz : log1p(exp(sz));
        }
        printf("BASELINE (8-dig 92867756 /5-1): %.3f B (rows=%zu)\n\n", loss / log(142.0), rows.size());
    }

    printf("=== SECTION A: WEIGHT PARTITIONING (exact continuous, base-142 B) ===\n");
    printf("  1 grp (6w, all same):            %.3f B\n", eval_partition(rows, 6, [](const Row& r){ return 0; }));
    printf("  2 grps [K<0] (12w):              %.3f B\n", eval_partition(rows, 6, [](const Row& r){ return r.K<0; }, false, true));
    printf("  2 grps [K<0] + bias (14w):       %.3f B\n", eval_partition(rows, 6, [](const Row& r){ return r.K<0; }, true));
    printf("  3 grps [E/M/L] (18w):            %.3f B\n", eval_partition(rows, 6, [](const Row& r){ return r.K<0?0:(r.K==0?1:2); }, false, true));
    printf("  4 grps [K<0, L>1] (24w):         %.3f B\n", eval_partition(rows, 6, [](const Row& r){ return (r.K<0) + 2*(r.L>1); }, false, true));
    printf("  4 grps [K<0, L>2] (24w):         %.3f B\n", eval_partition(rows, 6, [](const Row& r){ return (r.K<0) + 2*(r.L>2); }));
    printf("  4 grps [K<0, L>3] (24w):         %.3f B\n", eval_partition(rows, 6, [](const Row& r){ return (r.K<0) + 2*(r.L>3); }));
    printf("  4 grps [K<0, L>0] (24w):         %.3f B\n", eval_partition(rows, 6, [](const Row& r){ return (r.K<0) + 2*(r.L>0); }));
    printf("  4 grps [K<0, K>4] (24w):         %.3f B\n", eval_partition(rows, 6, [](const Row& r){ return (r.K<0) + 2*(r.K>4); }));
    printf("  4 grps [K<0, K>8] (24w):         %.3f B\n", eval_partition(rows, 6, [](const Row& r){ return (r.K<0) + 2*(r.K>8); }));
    printf("  4 grps [K<0, l>4] (24w):         %.3f B\n", eval_partition(rows, 6, [](const Row& r){ return (r.K<0) + 2*(r.l>4); }));
    printf("  4 grps [K<0, l>8] (24w):         %.3f B\n", eval_partition(rows, 6, [](const Row& r){ return (r.K<0) + 2*(r.l>8); }));
    printf("  4 grps [K<0, L>1] + bias (28w):  %.3f B\n", eval_partition(rows, 6, [](const Row& r){ return (r.K<0) + 2*(r.L>1); }, true));
    printf("  6 grps [E/M/L, L>1] (36w):       %.3f B\n", eval_partition(rows, 6, [](const Row& r){ return (r.K<0?0:(r.K==0?1:2)) + 3*(r.L>1); }));
    printf("  6 grps [K<0, L=01/2/3+] (36w):   %.3f B\n", eval_partition(rows, 6, [](const Row& r){ int d = r.L<=1?0:(r.L==2?1:2); return (r.K<0) + 2*d; }));
    printf("  6 grps [K<0, L=01/23/4+] (36w):  %.3f B\n", eval_partition(rows, 6, [](const Row& r){ int d = r.L<=1?0:(r.L<=3?1:2); return (r.K<0) + 2*d; }));
    printf("  8 grps [K<0, L>1, l>4] (48w):    %.3f B\n", eval_partition(rows, 6, [](const Row& r){ return (r.K<0) + 2*(r.L>1) + 4*(r.l>4); }));
    printf("  8 grps [K<0, L>1, L>3] (48w):    %.3f B\n", eval_partition(rows, 6, [](const Row& r){ return (r.K<0) + 2*(r.L>1) + 4*(r.L>3); }));
    printf("  Per-depth [K<0, min(L,8)]:       %.3f B\n", eval_partition(rows, 6, [](const Row& r){ int d = r.L<0?0:min(r.L,8); return (r.K<0) + 2*d; }));
    printf("  Per-depth [E/M/L, min(L,8)]:     %.3f B\n", eval_partition(rows, 6, [](const Row& r){ int d = r.L<0?0:min(r.L,8); return (r.K<0?0:(r.K==0?1:2)) + 3*d; }));
    printf("  Per-depth [K<0, min(L,8)]+bias:  %.3f B\n", eval_partition(rows, 6, [](const Row& r){ int d = r.L<0?0:min(r.L,8); return (r.K<0) + 2*d; }, true));

    // Also test per-input confidence split (same group [K<0] but each x[k] gets 2 weights based on tot[k]>T)
    printf("\n=== SECTION A2: CONFIDENCE SCALING (on 12w [K<0] and 24w [K<0, L>1]) ===\n");
    for (double a : {0.5, 1.0, 1.5, 2.0, 2.5, 3.0}) {
        for (double b : {0.0, 1.0, 2.0}) {
            double l12 = eval_partition(rows, 6, [](const Row& r){ return r.K<0; }, false, false, a, b);
            double l24 = eval_partition(rows, 6, [](const Row& r){ return (r.K<0)+2*(r.L>1); }, false, false, a, b);
            printf("  conf 1 - %.1f/(tot+%.1f): 12w=%.3f B  24w=%.3f B\n", a, b, l12, l24);
        }
    }

    printf("\n=== SECTION B: PRIORS [p0,p1] & UPDATES [d0,d1] (on 12w and 24w) ===\n");
    struct PU { double p0, p1, d0, d1, cap; const char* name; };
    vector<PU> pus = {
        {2,1,1,2,1e9, "[2,1] +1/+2 (base)"},
        {1,1,1,2,1e9, "[1,1] +1/+2"},
        {3,1,1,2,1e9, "[3,1] +1/+2"},
        {3,2,1,2,1e9, "[3,2] +1/+2"},
        {4,2,1,2,1e9, "[4,2] +1/+2"},
        {5,2,1,2,1e9, "[5,2] +1/+2"},
        {6,3,1,2,1e9, "[6,3] +1/+2"},
        {4,1,1,2,1e9, "[4,1] +1/+2"},
        {2,1,1,3,1e9, "[2,1] +1/+3"},
        {2,1,2,3,1e9, "[2,1] +2/+3"},
        {2,1,2,4,1e9, "[2,1] +2/+4"},
        {2,1,2,5,1e9, "[2,1] +2/+5"},
        {3,1,2,3,1e9, "[3,1] +2/+3"},
        {3,1,2,4,1e9, "[3,1] +2/+4"},
        {3,2,2,3,1e9, "[3,2] +2/+3"},
        {4,2,2,3,1e9, "[4,2] +2/+3"},
        {5,2,2,3,1e9, "[5,2] +2/+3"},
        {2,1,1,1,1e9, "[2,1] +1/+1"},
        {2,1,1,2,64,  "[2,1] +1/+2 cap64"},
        {2,1,1,2,128, "[2,1] +1/+2 cap128"},
        {2,1,1,2,256, "[2,1] +1/+2 cap256"},
        {1.5,1,1,2,1e9, "[1.5,1] +1/+2"},
        {2.5,1,1,2,1e9, "[2.5,1] +1/+2"},
        {2,0.5,1,2,1e9, "[2,0.5] +1/+2"},
        {3,1.5,1,2,1e9, "[3,1.5] +1/+2"},
        {4,1.5,1,2,1e9, "[4,1.5] +1/+2"},
        {2,1,1,2.5,1e9, "[2,1] +1/+2.5"},
        {3,1,1,2.5,1e9, "[3,1] +1/+2.5"},
    };
    for (auto& pu : pus) {
        ModelCfg c = base;
        c.p0 = pu.p0; c.p1 = pu.p1; c.d0 = pu.d0; c.d1 = pu.d1; c.cap = pu.cap;
        auto rs = collect_rows(c);
        double l12 = eval_partition(rs, 6, [](const Row& r){ return r.K<0; });
        double l24 = eval_partition(rs, 6, [](const Row& r){ return (r.K<0)+2*(r.L>1); });
        printf("  %-22s: 12w=%.3f B  24w=%.3f B\n", pu.name, l12, l24);
    }

    printf("\n=== SECTION C: M-KEY VARIANTS (on 12w and 24w) ===\n");
    const char* mnames[] = {"~l>>3 (base)", "~l>>4", "~l>>2", "~l>>1", "~l", "l/6", "l/5", "l/10", "l/7", "l>0", "l/9", "l/12"};
    for (int m = 0; m < 12; m++) {
        ModelCfg c = base; c.mMode = m;
        auto rs = collect_rows(c);
        double l12 = eval_partition(rs, 6, [](const Row& r){ return r.K<0; });
        double l24 = eval_partition(rs, 6, [](const Row& r){ return (r.K<0)+2*(r.L>1); });
        printf("  %-14s: 12w=%.3f B  24w=%.3f B\n", mnames[m], l12, l24);
    }

    printf("\n=== SECTION D: EXTRA CONTEXTS (7th ctx added to [-L,0,1,~L,2,3]) ===\n");
    struct EC { int code; const char* name; };
    vector<EC> ecs = {
        {4,  "order 4"},
        {10, "1-L"},
        {11, "-2-L"},
        {25, "vowel2"},
        {20, "vowel3"},
        {21, "vowel4"},
        {22, "first_char"},
        {23, "last_char+L"},
        {24, "prev_l>>2"},
        {26, "skip s[L-2]"},
        {27, "is_word+L"},
    };
    for (auto& ec : ecs) {
        ModelCfg c = base;
        c.ctxs.push_back(ec.code);
        auto rs = collect_rows(c);
        double l14 = eval_partition(rs, 7, [](const Row& r){ return r.K<0; });
        double l28 = eval_partition(rs, 7, [](const Row& r){ return (r.K<0)+2*(r.L>1); });
        printf("  + %-14s: 14w=%.3f B  28w=%.3f B\n", ec.name, l14, l28);
    }

    return 0;
}
