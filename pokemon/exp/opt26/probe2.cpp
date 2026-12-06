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

const string BASE_ALPHA = "_aioruylehtngdskfbmpczwvxq'\xc3\xa9 j-\xe2\x99\x82.2\xe2\x99\x80";

void load_data() {
    auto alpha_cps = utf8_decode(BASE_ALPHA);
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
    int b, K, L, l;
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

inline int ht_get(uint64_t key) {
    int h = hash64(key) & HT_MASK;
    while (ht_gen[h] == cur_gen) {
        if (ht_key[h] == key) return h;
        h = (h + 1) & HT_MASK;
    }
    ht_gen[h] = cur_gen;
    ht_key[h] = key;
    ht_c0[h] = 2.0;
    ht_c1[h] = 1.0;
    return h;
}

int char_class(int id, int mode) {
    uint32_t cp = id_to_cp[id];
    if (mode == 0) return (cp=='a'||cp=='e'||cp=='i'||cp=='o'||cp=='u') ? 1 : 0;
    if (mode == 1) return (cp=='a'||cp=='e'||cp=='i'||cp=='o'||cp=='u'||cp=='y') ? 1 : 0;
    if (mode == 2) { // 3-class: vowel, liquid/nasal (r,l,n,m,y), other
        if (cp=='a'||cp=='e'||cp=='i'||cp=='o'||cp=='u') return 2;
        if (cp=='r'||cp=='l'||cp=='n'||cp=='m'||cp=='y') return 1;
        return 0;
    }
    if (mode == 3) { // current alpha l<6: a,i,o,r,u
        return (id < 6) ? 1 : 0;
    }
    if (mode == 4) { // current alpha l<7: a,i,o,r,u,y
        return (id < 7) ? 1 : 0;
    }
    if (mode == 5) { // current alpha l<9: a,i,o,r,u,y,l,e
        return (id < 9) ? 1 : 0;
    }
    return 0;
}

int path_buf[32];

uint64_t make_key(int L, int j_code, int K, int path_len, int u_mode) {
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
    } else if (j_code >= 100 && j_code < 110) {
        // u_len = j_code - 100 (1, 2, 3)
        // exact JS u = u<<1&mask | cls | -32 (doesn't distinguish path_len < w except at root)
        int w = j_code - 100;
        uint64_t mask = 0;
        int base = (u_mode == 2) ? 3 : 2;
        if (path_len == 0) mask = 999; // undefined at root
        else {
            for (int i = max(0, path_len - w); i < path_len; i++) {
                mask = mask * base + char_class(path_buf[i], u_mode);
            }
        }
        return (mask << 24) | ((uint64_t)((K + 64) & 127) << 14) | ((uint64_t)j_code << 6) | 2ULL;
    } else if (j_code >= 110 && j_code < 120) {
        // u_len with depth distinction for path_len < w (like string u.slice(L-j))
        int w = j_code - 110;
        uint64_t mask = 1;
        int base = (u_mode == 2) ? 3 : 2;
        for (int i = max(0, path_len - w); i < path_len; i++) {
            mask = mask * base + char_class(path_buf[i], u_mode);
        }
        return (mask << 24) | ((uint64_t)((K + 64) & 127) << 14) | ((uint64_t)j_code << 6) | 3ULL;
    } else if (j_code == 120) {
        // u (1-bit) + L
        uint64_t cls = (path_len == 0) ? 3 : char_class(path_buf[path_len - 1], u_mode);
        uint64_t d = (L < 0) ? 0 : L;
        return (cls << 30) | (d << 24) | ((uint64_t)((K + 64) & 127) << 14) | 4ULL;
    } else if (j_code == 121) {
        // u (2-bit) + L
        uint64_t mask = 0;
        if (path_len == 0) mask = 9;
        else for (int i = max(0, path_len - 2); i < path_len; i++) mask = mask * 2 + char_class(path_buf[i], u_mode);
        uint64_t d = (L < 0) ? 0 : L;
        return (mask << 30) | (d << 24) | ((uint64_t)((K + 64) & 127) << 14) | 5ULL;
    } else if (j_code == 122) {
        // u_2bit (last 2) + s[L-1] (last char + vowel of prev char!)
        uint64_t c1 = (path_len >= 1) ? path_buf[path_len - 1] : 63;
        uint64_t v2 = (path_len >= 2) ? char_class(path_buf[path_len - 2], u_mode) : 2;
        return (c1 << 30) | (v2 << 24) | ((uint64_t)((K + 64) & 127) << 14) | 6ULL;
    }
    return 0;
}

vector<Row> collect(const vector<int>& ctxs, int u_mode = 0) {
    cur_gen++;
    if (cur_gen == 0) { memset(ht_gen, 0, sizeof(ht_gen)); cur_gen = 1; }
    vector<Row> rows;
    rows.reserve(36000);
    function<void(int, int, int)> dfs = [&](int u, int L, int path_len) {
        uint64_t mask = trie[u].mask;
        int l = 0;
        for (;;) {
            int b = (l == 0) ? ((mask & 1ULL) ? 1 : 0) : ((trie[u].child[l] != -1) ? 1 : 0);
            {
                Row r; r.nctx = ctxs.size(); r.b = b; r.K = l; r.L = L; r.l = l;
                int slots[10];
                for (int k = 0; k < r.nctx; k++) {
                    int h = ht_get(make_key(L, ctxs[k], l, path_len, u_mode));
                    slots[k] = h;
                    r.x[k] = log(ht_c0[h] / ht_c1[h]);
                }
                rows.push_back(r);
                for (int k = 0; k < r.nctx; k++) {
                    if (b) ht_c1[slots[k]] += 2.0; else ht_c0[slots[k]] += 1.0;
                }
            }
            if (b) {
                if (l > 0) {
                    path_buf[path_len] = l;
                    dfs(trie[u].child[l], (L < 0) ? 1 : (L + 1), path_len + 1);
                }
                int more = 0;
                for (int c = l + 1; c <= 34; c++) if (trie[u].child[c] != -1) { more = 1; break; }
                int mK = (~l) >> 3;
                {
                    Row r; r.nctx = ctxs.size(); r.b = more; r.K = mK; r.L = L; r.l = l;
                    int slots[10];
                    for (int k = 0; k < r.nctx; k++) {
                        int h = ht_get(make_key(L, ctxs[k], mK, path_len, u_mode));
                        slots[k] = h;
                        r.x[k] = log(ht_c0[h] / ht_c1[h]);
                    }
                    rows.push_back(r);
                    for (int k = 0; k < r.nctx; k++) {
                        if (more) ht_c1[slots[k]] += 2.0; else ht_c0[slots[k]] += 1.0;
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

double fit_group(const vector<const Row*>& grp, int D, vector<double>& w_out) {
    vector<double> w(D, 0.2);
    for (int iter = 0; iter < 25; iter++) {
        vector<double> g(D, 0.0);
        vector<vector<double>> H(D, vector<double>(D, 0.0));
        for (int i = 0; i < D; i++) H[i][i] = 1e-4;
        for (const Row* r : grp) {
            double z = 0.0;
            for (int k = 0; k < D; k++) z += w[k] * r->x[k];
            double p1 = 1.0 / (1.0 + exp(z));
            double d1 = (r->b ? 1.0 : 0.0) - p1;
            double d2 = p1 * (1.0 - p1);
            for (int i = 0; i < D; i++) {
                g[i] += d1 * r->x[i];
                for (int j = i; j < D; j++) H[i][j] += d2 * r->x[i] * r->x[j];
            }
        }
        for (int i = 0; i < D; i++) for (int j = 0; j < i; j++) H[i][j] = H[j][i];
        vector<vector<double>> A = H; vector<double> rhs = g;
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
            step[i] = max(-1.0, min(1.0, step[i]));
            w[i] -= step[i];
            maxs = max(maxs, fabs(step[i]));
        }
        if (maxs < 1e-8) break;
    }
    double loss = 0.0;
    for (const Row* r : grp) {
        double z = 0.0;
        for (int k = 0; k < D; k++) z += w[k] * r->x[k];
        double sz = r->b ? z : -z;
        loss += (sz > 30.0) ? sz : log1p(exp(sz));
    }
    w_out = w;
    return loss / log(142.0);
}

double eval_part(const vector<Row>& rows, int D, function<int(const Row&)> gfn, bool pr = false) {
    map<int, vector<const Row*>> grps;
    for (const auto& r : rows) grps[gfn(r)].push_back(&r);
    double tot = 0;
    for (auto& [gid, vec] : grps) {
        vector<double> w;
        double l = fit_group(vec, D, w);
        tot += l;
        if (pr) {
            printf("  grp %2d (n=%5zu, %7.2f B):", gid, vec.size(), l);
            for (double v : w) printf(" %+.3f", v);
            printf("\n");
        }
    }
    return tot;
}

int main() {
    load_data();
    vector<int> base = {-1, 0, 1, -2, 2, 3};

    printf("=== 1. PER-DEPTH WEIGHTS FOR [K<0, L] (base 6 ctxs: -L, 0, 1, ~L, 2, 3) ===\n");
    {
        auto rows = collect(base);
        double l = eval_part(rows, 6, [](const Row& r){ int d = r.L<0?0:min(r.L,8); return (r.K<0)*10 + d; }, true);
        printf("  TOTAL = %.3f B\n\n", l);
    }

    printf("=== 2. VOWEL CLASS CONTEXTS (added as 7th ctx, or replacing a ctx) ===\n");
    const char* umodes[] = {"aeiou", "aeiouy", "3-cls(V/liq/C)", "l<6(aioru)", "l<7(aioruy)", "l<9(aioruyle)"};
    for (int um = 0; um < 6; um++) {
        printf("--- u_mode = %s ---\n", umodes[um]);
        for (int jc : {101, 102, 103, 111, 112, 113, 120, 121, 122}) {
            auto ctx = base; ctx.push_back(jc);
            auto rows = collect(ctx, um);
            double l14 = eval_part(rows, 7, [](const Row& r){ return r.K<0; });
            double l21 = eval_part(rows, 7, [](const Row& r){ return r.K<0?0:(r.K==0?1:2); });
            double l28 = eval_part(rows, 7, [](const Row& r){ return (r.K<0)+2*(r.L>1); });
            printf("  +code %3d: 2g(14w)=%.3f  3g(21w)=%.3f  4g(28w)=%.3f\n", jc, l14, l21, l28);
        }
    }

    printf("\n=== 3. VOWEL2 (aeiou, code 102) + VOWEL1 (101) COMBINATIONS & REPLACEMENTS ===\n");
    {
        // Replace each of the 6 contexts with vowel2 (102)
        const char* cnames[] = {"-L", "0", "1", "~L", "2", "3"};
        for (int drop = 0; drop < 6; drop++) {
            vector<int> ctx;
            for (int k = 0; k < 6; k++) if (k != drop) ctx.push_back(base[k]);
            ctx.push_back(102);
            auto rows = collect(ctx, 0);
            double l12 = eval_part(rows, 6, [](const Row& r){ return r.K<0; });
            double l24 = eval_part(rows, 6, [](const Row& r){ return (r.K<0)+2*(r.L>1); });
            printf("  drop %-2s + u2(102): 12w=%.3f B  24w=%.3f B\n", cnames[drop], l12, l24);
        }
        // Add BOTH vowel1 (101) and vowel2 (102) and vowel3 (103) (like ten-hundred flatMap!)
        {
            auto ctx = base; ctx.push_back(101); ctx.push_back(102);
            auto rows = collect(ctx, 0);
            printf("  base + u1 + u2 (8 ctx): 2g=%.3f B  4g=%.3f B\n",
                eval_part(rows, 8, [](const Row& r){ return r.K<0; }),
                eval_part(rows, 8, [](const Row& r){ return (r.K<0)+2*(r.L>1); }));
        }
        {
            auto ctx = base; ctx.push_back(111); ctx.push_back(112); ctx.push_back(113);
            auto rows = collect(ctx, 0);
            printf("  base + u1+u2+u3 (9 ctx): 2g=%.3f B  4g=%.3f B\n",
                eval_part(rows, 9, [](const Row& r){ return r.K<0; }),
                eval_part(rows, 9, [](const Row& r){ return (r.K<0)+2*(r.L>1); }));
        }
        // Check: ten-hundred style! flatMap over [s, u] with [0,1,2,3]?!
        // Here let's test: base + u1(111) + u2(112) + u3(113) vs drop 0/3 etc.
        {
            auto ctx = base; ctx.push_back(102); ctx.push_back(122);
            auto rows = collect(ctx, 0);
            printf("  base + u2(102) + s[-1]&v[-2](122): 2g=%.3f B  4g=%.3f B\n",
                eval_part(rows, 8, [](const Row& r){ return r.K<0; }),
                eval_part(rows, 8, [](const Row& r){ return (r.K<0)+2*(r.L>1); }));
        }
        // Print optimal weights for base + u2 (102)
        {
            auto ctx = base; ctx.push_back(102);
            auto rows = collect(ctx, 0);
            printf("  Optimal weights for base + u2(102) [K<0]:\n");
            eval_part(rows, 7, [](const Row& r){ return r.K<0; }, true);
        }
        // Print optimal weights for base + u1 (101)
        {
            auto ctx = base; ctx.push_back(101);
            auto rows = collect(ctx, 0);
            printf("  Optimal weights for base + u1(101) [K<0]:\n");
            eval_part(rows, 7, [](const Row& r){ return r.K<0; }, true);
        }
    }
    return 0;
}
