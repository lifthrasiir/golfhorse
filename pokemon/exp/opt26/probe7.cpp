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

struct Node { uint64_t mask = 0; int child[35]; Node() { memset(child, -1, sizeof(child)); } };
vector<Node> trie;

const string SA_ALPHA = "_oiaeuylrnhtgdskfbpmzcwvxqj\xc3\xa9 .-\xe2\x99\x82'2\xe2\x99\x80";

void load_data(const string& alpha) {
    trie.clear(); cp_to_id.clear();
    id_to_cp = utf8_decode(alpha);
    for (int i = 0; i < 35; i++) cp_to_id[id_to_cp[i]] = i;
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
            if (trie[u].child[id] == -1) { trie[u].child[id] = trie.size(); trie.emplace_back(); }
            trie[u].mask |= (1ULL << id);
            u = trie[u].child[id];
        }
        trie[u].mask |= 1ULL;
    }
}

struct Row { double x[8]; int b, K, L; };

constexpr int HT_BITS = 18, HT_SIZE = 1 << HT_BITS, HT_MASK = HT_SIZE - 1;
uint64_t ht_key[HT_SIZE]; double ht_c0[HT_SIZE], ht_c1[HT_SIZE]; uint32_t ht_gen[HT_SIZE], cur_gen = 0;
inline uint64_t hash64(uint64_t x) { x ^= x >> 30; x *= 0xbf58476d1ce4e5b9ULL; x ^= x >> 27; x *= 0x94d049bb133111ebULL; return x ^ (x >> 31); }
inline int ht_get(uint64_t key) {
    int h = hash64(key) & HT_MASK;
    while (ht_gen[h] == cur_gen) { if (ht_key[h] == key) return h; h = (h + 1) & HT_MASK; }
    ht_gen[h] = cur_gen; ht_key[h] = key; ht_c0[h] = 2.0; ht_c1[h] = 1.0; return h;
}
int path_buf[32];

uint64_t make_key(int L, int j_code, int K, int path_len, int u_val) {
    int j_val, suf_len = 0;
    if (j_code == 102) { j_val = (L < 0) ? 99 : (u_val - 20); suf_len = 0; }
    else if (L < 0) { j_val = (j_code == -1) ? 99 : (j_code == -2 ? -1 : j_code); suf_len = 0; }
    else {
        if (j_code == -1) { j_val = -L; suf_len = 0; }
        else if (j_code == -2) { j_val = -L - 1; suf_len = 0; }
        else if (j_code == 0) { j_val = 0; suf_len = 0; }
        else { j_val = j_code; suf_len = (L >= j_code) ? j_code : min(L, j_code - L); }
    }
    uint64_t suf = 0;
    for (int i = path_len - suf_len; i < path_len; i++) suf = (suf << 6) | (uint64_t)path_buf[i];
    return (suf << 24) | ((uint64_t)(suf_len & 7) << 21) | ((uint64_t)((K + 64) & 127) << 14) | ((uint64_t)((j_val + 64) & 255) << 6) | 1ULL;
}

vector<Row> collect(const vector<int>& ctxs, int msh = 3) {
    cur_gen++;
    if (cur_gen == 0) { memset(ht_gen, 0, sizeof(ht_gen)); cur_gen = 1; }
    vector<Row> rows; rows.reserve(36000);
    function<void(int, int, int, int)> dfs = [&](int u_node, int L, int path_len, int u_val) {
        uint64_t mask = trie[u_node].mask;
        int l = 0;
        for (;;) {
            int b = (l == 0) ? ((mask & 1ULL) ? 1 : 0) : ((trie[u_node].child[l] != -1) ? 1 : 0);
            {
                Row r; r.b = b; r.K = l; r.L = L;
                int slots[8];
                for (int k = 0; k < (int)ctxs.size(); k++) {
                    int jc = ctxs[k];
                    if (L > 0 && jc > 0 && jc < 50 && jc > L) { slots[k] = -1; r.x[k] = 0.0; }
                    else { int h = ht_get(make_key(L, jc, l, path_len, u_val)); slots[k] = h; r.x[k] = log(ht_c0[h] / ht_c1[h]); }
                }
                rows.push_back(r);
                for (int k = 0; k < (int)ctxs.size(); k++) if (slots[k] >= 0) {
                    if (b) ht_c1[slots[k]] += 2.0; else ht_c0[slots[k]] += 1.0;
                }
            }
            if (b) {
                if (l > 0) {
                    path_buf[path_len] = l;
                    int next_u = (u_val < 0 ? 0 : ((2 * u_val) & 2)) | (l < 7 ? 1 : 0);
                    dfs(trie[u_node].child[l], (L < 0) ? 1 : (L + 1), path_len + 1, next_u);
                }
                int more = 0;
                for (int c = l + 1; c <= 34; c++) if (trie[u_node].child[c] != -1) { more = 1; break; }
                int mK = (~l) >> msh;
                {
                    Row r; r.b = more; r.K = mK; r.L = L;
                    int slots[8];
                    for (int k = 0; k < (int)ctxs.size(); k++) {
                        int jc = ctxs[k];
                        if (L > 0 && jc > 0 && jc < 50 && jc > L) { slots[k] = -1; r.x[k] = 0.0; }
                        else { int h = ht_get(make_key(L, jc, mK, path_len, u_val)); slots[k] = h; r.x[k] = log(ht_c0[h] / ht_c1[h]); }
                    }
                    rows.push_back(r);
                    for (int k = 0; k < (int)ctxs.size(); k++) if (slots[k] >= 0) {
                        if (more) ht_c1[slots[k]] += 2.0; else ht_c0[slots[k]] += 1.0;
                    }
                }
                if (!more) break;
            }
            l++;
        }
    };
    dfs(0, -1, 0, -1);
    return rows;
}

double fit_table(const vector<Row>& rows, int D, int T, function<int(const Row&, int)> idx_fn, vector<double>& tbl_out) {
    vector<double> w(T, 0.2);
    for (int iter = 0; iter < 25; iter++) {
        vector<double> g(T, 0.0); vector<vector<double>> H(T, vector<double>(T, 0.0));
        for (int i = 0; i < T; i++) H[i][i] = 1e-4;
        int idxs[8];
        for (const Row& r : rows) {
            double z = 0.0;
            for (int k = 0; k < D; k++) { int id = idx_fn(r, k); idxs[k] = id; z += w[id] * r.x[k]; }
            double p1 = 1.0 / (1.0 + exp(z));
            double d1 = (r.b ? 1.0 : 0.0) - p1, d2 = p1 * (1.0 - p1);
            for (int i = 0; i < D; i++) {
                int ii = idxs[i]; g[ii] += d1 * r.x[i];
                for (int j = 0; j < D; j++) H[ii][idxs[j]] += d2 * r.x[i] * r.x[j];
            }
        }
        vector<vector<double>> A = H; vector<double> rhs = g;
        for (int i = 0; i < T; i++) {
            int piv = i;
            for (int r = i + 1; r < T; r++) if (fabs(A[r][i]) > fabs(A[piv][i])) piv = r;
            swap(A[i], A[piv]); swap(rhs[i], rhs[piv]);
            if (fabs(A[i][i]) < 1e-12) continue;
            for (int r = i + 1; r < T; r++) {
                double mul = A[r][i] / A[i][i];
                for (int c = i; c < T; c++) A[r][c] -= mul * A[i][c];
                rhs[r] -= mul * rhs[i];
            }
        }
        vector<double> step(T, 0.0);
        for (int i = T - 1; i >= 0; i--) {
            if (fabs(A[i][i]) < 1e-12) continue;
            double s = rhs[i];
            for (int c = i + 1; c < T; c++) s -= A[i][c] * step[c];
            step[i] = s / A[i][i];
        }
        double maxs = 0.0;
        for (int i = 0; i < T; i++) { step[i] = max(-1.0, min(1.0, step[i])); w[i] -= step[i]; maxs = max(maxs, fabs(step[i])); }
        if (maxs < 1e-7) break;
    }
    double loss = 0.0;
    for (const Row& r : rows) {
        double z = 0.0; for (int k = 0; k < D; k++) z += w[idx_fn(r, k)] * r.x[k];
        double sz = r.b ? z : -z;
        loss += (sz > 30.0) ? sz : log1p(exp(sz));
    }
    tbl_out = w;
    return loss / log(142.0);
}

double quantize_table(const vector<Row>& rows, int D, int T, function<int(const Row&, int)> idx_fn,
                      const vector<double>& w_cont, int maxQ, double div_v, double off_v, vector<int>& q_out) {
    vector<int> q(T);
    for (int i = 0; i < T; i++) q[i] = max(0, min(maxQ, (int)round((w_cont[i] + off_v) * div_v)));
    auto eval_q = [&](const vector<int>& qq) {
        double loss = 0.0;
        for (const Row& r : rows) {
            double z = 0.0;
            for (int k = 0; k < D; k++) z += (qq[idx_fn(r, k)] / div_v - off_v) * r.x[k];
            double sz = r.b ? z : -z;
            loss += (sz > 30.0) ? sz : log1p(exp(sz));
        }
        return loss / log(142.0);
    };
    double best = eval_q(q);
    bool imp = true;
    while (imp) {
        imp = false;
        for (int i = 0; i < T; i++) {
            int orig = q[i], bestv = orig;
            for (int v = max(0, orig - 2); v <= min(maxQ, orig + 2); v++) {
                if (v == orig) continue;
                q[i] = v;
                double sc = eval_q(q);
                if (sc < best - 1e-6) { best = sc; bestv = v; imp = true; }
            }
            q[i] = bestv;
        }
    }
    q_out = q;
    return best;
}

int main() {
    load_data(SA_ALPHA);
    // perm=[u-20,2,0,1,~L,3,-L]
    vector<int> perm_opt = {102, 2, 0, 1, -2, 3, -1};
    auto rows = collect(perm_opt, 3);
    auto g_EML = [](const Row& r){ return r.K < 0 ? 2 : (r.K == 0 ? 1 : 0); };
    int shifts[3] = {0, 2, 1};
    auto ifn = [&](const Row& r, int k){ return k + shifts[g_EML(r)]; };

    vector<double> wc;
    double lc = fit_table(rows, 7, 9, ifn, wc);
    printf("Continuous k+!K+(K<1) on [u-20,2,0,1,~L,3,-L]: %.4f B\n  w =", lc);
    for (double v : wc) printf(" %+.3f", v);
    printf("\n\n");

    struct Fml { double div, off; int codeLen; const char* nm; };
    vector<Fml> fmls = {
        {5.0, 1.0, 393, "/5-1"},
        {4.0, 1.0, 393, "/4-1"},
        {6.0, 1.0, 393, "/6-1"},
        {5.0, 0.9, 394, "/5-.9"},
        {5.0, 0.8, 394, "/5-.8"},
        {5.0, 0.7, 394, "/5-.7"},
        {6.0, 0.9, 394, "/6-.9"},
        {6.0, 0.8, 394, "/6-.8"},
        {6.0, 0.7, 394, "/6-.7"},
        {6.0, 0.6, 394, "/6-.6"},
        {7.0, 0.8, 394, "/7-.8"},
        {7.0, 0.7, 394, "/7-.7"},
        {7.0, 0.6, 394, "/7-.6"},
        {7.0, 0.5, 394, "/7-.5"},
        {8.0, 0.5, 394, "/8-.5"},
        {8.0, 0.6, 394, "/8-.6"},
        {4.0, 0.9, 394, "/4-.9"},
        {4.0, 0.8, 394, "/4-.8"},
        {4.0, 1.1, 395, "/4-1.1"},
        {4.5, 1.0, 395, "/4.5-1"},
    };
    for (auto& fm : fmls) {
        vector<int> q;
        double lq = quantize_table(rows, 7, 9, ifn, wc, 9, fm.div, fm.off, q);
        printf("  %-7s code=%d: q=%.4f  est=%.2f  digs=", fm.nm, fm.codeLen, lq, fm.codeLen + lq);
        for (int d : q) printf("%d", d);
        printf("\n");
    }
    // Also test charCodeAt (128 levels) on 9 chars (+8 B code -> 401 B) and 21 chars (+20 B code -> 413 B)
    printf("  charCodeAt 9w  (code=401): cont=%.4f  est=%.2f\n", lc, 401 + lc);
    vector<double> w21;
    double l21 = fit_table(rows, 7, 21, [&](const Row& r, int k){ return k + 7*g_EML(r); }, w21);
    printf("  charCodeAt 21w (code=418): cont=%.4f  est=%.2f\n", l21, 418 + l21);

    // Also test non-linear / quadratic formula? E.g. /4-1 vs **...
    // Check mShift=2,3,4 on skip(j>L)
    printf("\n=== mShift on skip(j>L) ===\n");
    for (int msh : {2, 3, 4}) {
        auto rs = collect(perm_opt, msh);
        vector<double> w;
        double l9 = fit_table(rs, 7, 9, ifn, w);
        vector<int> q;
        double lq = quantize_table(rs, 7, 9, ifn, w, 9, 4.0, 1.0, q);
        double lq5 = quantize_table(rs, 7, 9, ifn, w, 9, 5.0, 1.0, q);
        printf("  msh=%d: cont9=%.4f  /5-1=%.4f  /4-1=%.4f\n", msh, l9, lq5, lq);
    }
    return 0;
}
