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

const string VOW_ALPHA = "_aioeuylrhtngdskfbmpczwvxq'\xc3\xa9 j-\xe2\x99\x82.2\xe2\x99\x80";

void load_data(const string& alpha) {
    trie.clear(); cp_to_id.clear();
    auto alpha_cps = utf8_decode(alpha);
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
    double x[8];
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

int path_buf[32];

uint64_t make_key_exact(int L, int j_code, int K, int path_len, int u_val) {
    int j_val, suf_len = 0;
    if (j_code == 102) {
        if (L < 0) j_val = 99;
        else j_val = u_val - 20;
        suf_len = 0;
    } else if (L < 0) {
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
}

vector<Row> collect_exact(const vector<int>& ctxs, int v_thresh = 7, int m_shift = 3) {
    cur_gen++;
    if (cur_gen == 0) { memset(ht_gen, 0, sizeof(ht_gen)); cur_gen = 1; }
    vector<Row> rows;
    rows.reserve(36000);
    function<void(int, int, int, int)> dfs = [&](int u_node, int L, int path_len, int u_val) {
        uint64_t mask = trie[u_node].mask;
        int l = 0;
        for (;;) {
            int b = (l == 0) ? ((mask & 1ULL) ? 1 : 0) : ((trie[u_node].child[l] != -1) ? 1 : 0);
            {
                Row r; r.nctx = ctxs.size(); r.b = b; r.K = l; r.L = L; r.l = l;
                int slots[8];
                for (int k = 0; k < r.nctx; k++) {
                    int h = ht_get(make_key_exact(L, ctxs[k], l, path_len, u_val));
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
                    int next_u = (u_val < 0 ? 0 : ((2 * u_val) & 2)) | (l < v_thresh ? 1 : 0);
                    dfs(trie[u_node].child[l], (L < 0) ? 1 : (L + 1), path_len + 1, next_u);
                }
                int more = 0;
                for (int c = l + 1; c <= 34; c++) if (trie[u_node].child[c] != -1) { more = 1; break; }
                int mK = (~l) >> m_shift;
                {
                    Row r; r.nctx = ctxs.size(); r.b = more; r.K = mK; r.L = L; r.l = l;
                    int slots[8];
                    for (int k = 0; k < r.nctx; k++) {
                        int h = ht_get(make_key_exact(L, ctxs[k], mK, path_len, u_val));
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
    dfs(0, -1, 0, -1);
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

double fit_table(const vector<Row>& rows, int D, int T, function<int(const Row&, int)> idx_fn, vector<double>& tbl_out) {
    vector<double> w(T, 0.2);
    for (int iter = 0; iter < 25; iter++) {
        vector<double> g(T, 0.0);
        vector<vector<double>> H(T, vector<double>(T, 0.0));
        for (int i = 0; i < T; i++) H[i][i] = 1e-4;
        int idxs[8];
        for (const Row& r : rows) {
            double z = 0.0;
            for (int k = 0; k < D; k++) { int id = idx_fn(r, k); idxs[k] = id; z += w[id] * r.x[k]; }
            double p1 = 1.0 / (1.0 + exp(z));
            double d1 = (r.b ? 1.0 : 0.0) - p1;
            double d2 = p1 * (1.0 - p1);
            for (int i = 0; i < D; i++) {
                int ii = idxs[i];
                g[ii] += d1 * r.x[i];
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
        for (int i = 0; i < T; i++) {
            step[i] = max(-1.0, min(1.0, step[i]));
            w[i] -= step[i];
            maxs = max(maxs, fabs(step[i]));
        }
        if (maxs < 1e-7) break;
    }
    double loss = 0.0;
    for (const Row& r : rows) {
        double z = 0.0;
        for (int k = 0; k < D; k++) z += w[idx_fn(r, k)] * r.x[k];
        double sz = r.b ? z : -z;
        loss += (sz > 30.0) ? sz : log1p(exp(sz));
    }
    tbl_out = w;
    return loss / log(142.0);
}

double quantize_table(const vector<Row>& rows, int D, int T, function<int(const Row&, int)> idx_fn,
                      const vector<double>& w_cont, int maxQ, double div_v, double off_v, vector<int>& q_out) {
    vector<int> q(T);
    for (int i = 0; i < T; i++) {
        int v = (int)round((w_cont[i] + off_v) * div_v);
        q[i] = max(0, min(maxQ, v));
    }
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
    load_data(VOW_ALPHA);
    vector<int> ctx7 = {-1, 0, 1, -2, 2, 3, 102};

    printf("=== 1. mShift SWEEP ON ctx7 (flipM=0) ===\n");
    for (int msh : {2, 3, 4}) {
        auto rows = collect_exact(ctx7, 7, msh);
        vector<double> w;
        double l14 = fit_table(rows, 7, 14, [](const Row& r, int k){ return k + 7*(r.K<0); }, w);
        double l21 = fit_table(rows, 7, 21, [](const Row& r, int k){ return k + 7*(r.K<0?2:(r.K==0?1:0)); }, w);
        printf("  msh=%d: 14w=%.3f  21w=%.3f\n", msh, l14, l21);
    }

    auto rows = collect_exact(ctx7, 7, 3);
    auto g_EML = [](const Row& r){ return r.K < 0 ? 2 : (r.K == 0 ? 1 : 0); }; // 0:L, 1:E, 2:M
    auto g_KM  = [](const Row& r){ return r.K < 0 ? 1 : 0; };

    printf("\n=== 2. BEST ULTRA-COMPACT 3g & 2g SCHEMES ON ctx7 (flipM=0) ===\n");
    struct Fml { double div, off; int dC; const char* nm; };
    vector<Fml> fmls = {
        {5.0, 1.0, 0, "/5-1"},
        {4.0, 1.0, 0, "/4-1"},
        {5.0, 0.9, 1, "/5-.9"},
        {5.0, 0.8, 1, "/5-.8"},
        {6.0, 0.8, 1, "/6-.8"},
        {6.0, 0.7, 1, "/6-.7"},
        {7.0, 0.6, 1, "/7-.6"},
    };

    // Precompute W and H for 3g
    vector<vector<const Row*>> grps(3);
    for (const auto& r : rows) grps[g_EML(r)].push_back(&r);
    vector<vector<double>> W(3, vector<double>(7)), H(3, vector<double>(7, 0.0));
    for (int g = 0; g < 3; g++) {
        fit_group(grps[g], 7, W[g]);
        for (const Row* r : grps[g]) {
            double z = 0; for (int k = 0; k < 7; k++) z += W[g][k] * r->x[k];
            double p = 1.0 / (1.0 + exp(z));
            double d2 = p * (1.0 - p);
            for (int k = 0; k < 7; k++) H[g][k] += d2 * r->x[k] * r->x[k];
        }
    }

    struct Sch { const char* name; vector<int> shifts; int exprDelta; };
    // shifts = {L_off, E_off, M_off}
    // Baseline expr: k+2*(K<0) = 9 B, 8 digits.
    // Code delta for ctx7 is +17 B + (T - 8) + exprDelta + fml.dC
    vector<Sch> schs = {
        {"k+!K+(K<1) {0,2,1}",     {0,2,1}, 1},  // 10 B (+1)!
        {"k+2*!K+(K<1) {0,3,1}",   {0,3,1}, 3},  // 12 B (+3)!
        {"k+!K+2*(K<1) {0,3,2}",   {0,3,2}, 3},  // 12 B (+3)!
        {"k+3*!K+(K<1) {0,4,1}",   {0,4,1}, 3},  // 12 B (+3)!
        {"k+!K+3*(K<1) {0,4,3}",   {0,4,3}, 3},  // 12 B (+3)!
        {"k+!K+4*(K<1) {0,5,4}",   {0,5,4}, 3},  // 12 B (+3)!
        {"k+4*!K+(K<1) {0,5,1}",   {0,5,1}, 3},  // 12 B (+3)!
        {"k+!K+2*(K<0) {0,1,2}",   {0,1,2}, 3},  // 12 B (+3)!
        {"k+!K+3*(K<0) {0,1,3}",   {0,1,3}, 3},  // 12 B (+3)!
        {"k+3*!K+(K<0) {0,3,1}",   {0,3,1}, 3},  // same as k+2*!K+(K<1)
        {"k+2*!K+2*(K<1) {0,4,2}", {0,4,2}, 5},  // 14 B (+5)
        {"k+3*!K+2*(K<0) {0,3,2}", {0,3,2}, 5},  // same as k+!K+2*(K<1) but +5
        {"k+2*!K+3*(K<0) {0,2,3}", {0,2,3}, 5},  // 14 B (+5)
        {"k+4*!K+2*(K<0) {0,4,2}", {0,4,2}, 5},  // 14 B (+5)
    };
    const char* cn[] = {"-L","0","1","~L","2","3","u"};

    for (auto& sc : schs) {
        int T = 7 + *max_element(sc.shifts.begin(), sc.shifts.end());
        vector<int> perm = {0,1,2,3,4,5,6};
        vector<pair<double, vector<int>>> cands;
        do {
            vector<double> sumH(T,0), sumHW(T,0), sumHW2(T,0);
            for (int g = 0; g < 3; g++) for (int k = 0; k < 7; k++) {
                int idx = k + sc.shifts[g], ck = perm[k];
                double h = H[g][ck], w = W[g][ck];
                sumH[idx] += h; sumHW[idx] += h*w; sumHW2[idx] += h*w*w;
            }
            double pen = 0;
            for (int t = 0; t < T; t++) if (sumH[t] > 0) pen += 0.5*(sumHW2[t] - sumHW[t]*sumHW[t]/sumH[t]);
            cands.push_back({pen / log(142.0), perm});
        } while (next_permutation(perm.begin(), perm.end()));
        sort(cands.begin(), cands.end());

        double best_est = 1e9, best_q = 1e9, best_c = 1e9;
        vector<int> best_perm, best_digs;
        string best_fml;
        int best_dc = 0;
        for (int ci = 0; ci < 8; ci++) {
            auto p = cands[ci].second;
            int inv_p[7]; for (int k = 0; k < 7; k++) inv_p[p[k]] = k;
            auto ifn = [&](const Row& r, int orig_k) { return inv_p[orig_k] + sc.shifts[g_EML(r)]; };
            vector<double> wt;
            double lc = fit_table(rows, 7, T, ifn, wt);
            for (auto& fm : fmls) {
                vector<int> q;
                double lq = quantize_table(rows, 7, T, ifn, wt, 9, fm.div, fm.off, q);
                int dC = 17 + (T - 8) + sc.exprDelta + fm.dC;
                double est = 369 + dC + lq;
                if (est < best_est) {
                    best_est = est; best_q = lq; best_c = lc; best_perm = p; best_digs = q; best_fml = fm.nm; best_dc = dC;
                }
            }
        }
        printf("  %-24s T=%2d dC=%+3d %-5s: cont=%.3f q=%.3f est=%.2f digs=",
               sc.name, T, best_dc, best_fml.c_str(), best_c, best_q, best_est);
        for (int d : best_digs) printf("%d", d);
        printf(" perm=[");
        for (int k = 0; k < 7; k++) printf("%s%s", cn[best_perm[k]], k==6?"]\n":",");
    }

    // Also test k>>(K<0) on ctx7 (flipM=0)!
    {
        vector<vector<const Row*>> g2(2);
        for (const auto& r : rows) g2[g_KM(r)].push_back(&r);
        vector<vector<double>> W2(2, vector<double>(7)), H2(2, vector<double>(7, 0.0));
        for (int g = 0; g < 2; g++) {
            fit_group(g2[g], 7, W2[g]);
            for (const Row* r : g2[g]) {
                double z = 0; for (int k = 0; k < 7; k++) z += W2[g][k] * r->x[k];
                double p = 1.0 / (1.0 + exp(z));
                double d2 = p * (1.0 - p);
                for (int k = 0; k < 7; k++) H2[g][k] += d2 * r->x[k] * r->x[k];
            }
        }
        int T = 7;
        vector<int> perm = {0,1,2,3,4,5,6};
        vector<pair<double, vector<int>>> cands;
        do {
            vector<double> sumH(T,0), sumHW(T,0), sumHW2(T,0);
            for (int g = 0; g < 2; g++) for (int k = 0; k < 7; k++) {
                int idx = g ? (k>>1) : k, ck = perm[k];
                double h = H2[g][ck], w = W2[g][ck];
                sumH[idx] += h; sumHW[idx] += h*w; sumHW2[idx] += h*w*w;
            }
            double pen = 0;
            for (int t = 0; t < T; t++) if (sumH[t] > 0) pen += 0.5*(sumHW2[t] - sumHW[t]*sumHW[t]/sumH[t]);
            cands.push_back({pen / log(142.0), perm});
        } while (next_permutation(perm.begin(), perm.end()));
        sort(cands.begin(), cands.end());
        double best_est = 1e9, best_q = 1e9, best_c = 1e9;
        vector<int> best_perm, best_digs; string best_fml; int best_dc = 0;
        for (int ci = 0; ci < 8; ci++) {
            auto p = cands[ci].second;
            int inv_p[7]; for (int k = 0; k < 7; k++) inv_p[p[k]] = k;
            auto ifn = [&](const Row& r, int orig_k) { int kk = inv_p[orig_k]; return (r.K<0)?(kk>>1):kk; };
            vector<double> wt;
            double lc = fit_table(rows, 7, T, ifn, wt);
            for (auto& fm : fmls) {
                vector<int> q;
                double lq = quantize_table(rows, 7, T, ifn, wt, 9, fm.div, fm.off, q);
                int dC = 17 + (7 - 8) - 1 + fm.dC; // k>>(K<0) is 8 B (-1 vs 9 B)
                double est = 369 + dC + lq;
                if (est < best_est) { best_est = est; best_q = lq; best_c = lc; best_perm = p; best_digs = q; best_fml = fm.nm; best_dc = dC; }
            }
        }
        printf("  %-24s T=%2d dC=%+3d %-5s: cont=%.3f q=%.3f est=%.2f digs=",
               "2g k>>(K<0)", T, best_dc, best_fml.c_str(), best_c, best_q, best_est);
        for (int d : best_digs) printf("%d", d);
        printf(" perm=[");
        for (int k = 0; k < 7; k++) printf("%s%s", cn[best_perm[k]], k==6?"]\n":",");
    }
    return 0;
}
