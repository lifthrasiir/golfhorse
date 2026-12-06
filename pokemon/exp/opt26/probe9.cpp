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

struct Row { double x[7]; int b, K, L; };
constexpr int HT_BITS = 18, HT_SIZE = 1 << HT_BITS, HT_MASK = HT_SIZE - 1;
uint64_t ht_key[HT_SIZE]; double ht_c0[HT_SIZE], ht_c1[HT_SIZE]; uint32_t ht_gen[HT_SIZE], cur_gen = 0;
inline uint64_t hash64(uint64_t x) { x ^= x >> 30; x *= 0xbf58476d1ce4e5b9ULL; x ^= x >> 27; x *= 0x94d049bb133111ebULL; return x ^ (x >> 31); }
inline int ht_get(uint64_t key) {
    int h = hash64(key) & HT_MASK;
    while (ht_gen[h] == cur_gen) { if (ht_key[h] == key) return h; h = (h + 1) & HT_MASK; }
    ht_gen[h] = cur_gen; ht_key[h] = key; ht_c0[h] = 2.0; ht_c1[h] = 1.0; return h;
}
int path_buf[32];

uint64_t make_key(int L, int jc, int K, int path_len, int u_val) {
    int j_val, suf_len = 0;
    if (jc == 102) { j_val = (L < 0) ? 99 : (u_val - 20); suf_len = 0; }
    else if (L < 0) { j_val = (jc == -1) ? 99 : (jc == -2 ? -1 : jc); suf_len = 0; }
    else {
        if (jc == -1) { j_val = -L; suf_len = 0; }
        else if (jc == -2) { j_val = -L - 1; suf_len = 0; }
        else if (jc == 0) { j_val = 0; suf_len = 0; }
        else { j_val = jc; suf_len = (L >= jc) ? jc : min(L, jc - L); }
    }
    uint64_t suf = 0;
    for (int i = path_len - suf_len; i < path_len; i++) suf = (suf << 6) | (uint64_t)path_buf[i];
    return (suf << 24) | ((uint64_t)(suf_len & 7) << 21) | ((uint64_t)((K + 64) & 127) << 14) | ((uint64_t)((j_val + 64) & 255) << 6) | 1ULL;
}

vector<Row> collect(const vector<int>& ctxs) {
    cur_gen++;
    if (cur_gen == 0) { memset(ht_gen, 0, sizeof(ht_gen)); cur_gen = 1; }
    vector<Row> rows; rows.reserve(36000);
    function<void(int, int, int, int)> dfs = [&](int u_node, int L, int path_len, int u_val) {
        uint64_t mask = trie[u_node].mask;
        int l = 0;
        for (;;) {
            int b = (l == 0) ? ((mask & 1ULL) ? 1 : 0) : ((trie[u_node].child[l] != -1) ? 1 : 0);
            auto do_dec = [&](int K, int bit) {
                Row r; r.b = bit; r.K = K; r.L = L;
                int slots[7];
                for (int k = 0; k < 7; k++) {
                    int jc = ctxs[k];
                    if (L > 0 && jc > 0 && jc <= 4 && jc > L) { slots[k] = -1; r.x[k] = 0.0; }
                    else { int h = ht_get(make_key(L, jc, K, path_len, u_val)); slots[k] = h; r.x[k] = log(ht_c0[h] / ht_c1[h]); }
                }
                rows.push_back(r);
                for (int k = 0; k < 7; k++) if (slots[k] >= 0) {
                    if (bit) ht_c1[slots[k]] += 2.0; else ht_c0[slots[k]] += 1.0;
                }
            };
            do_dec(l, b);
            if (b) {
                if (l > 0) {
                    path_buf[path_len] = l;
                    int next_u = (u_val < 0 ? 0 : ((2 * u_val) & 2)) | (l < 7 ? 1 : 0);
                    dfs(trie[u_node].child[l], (L < 0) ? 1 : (L + 1), path_len + 1, next_u);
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

double fit_table(const vector<Row>& rows, int T, function<int(const Row&, int)> idx_fn, vector<double>& tbl_out) {
    vector<double> w(T, 0.2);
    for (int iter = 0; iter < 25; iter++) {
        vector<double> g(T, 0.0); vector<vector<double>> H(T, vector<double>(T, 0.0));
        for (int i = 0; i < T; i++) H[i][i] = 1e-4;
        int idxs[7];
        for (const Row& r : rows) {
            double z = 0.0;
            for (int k = 0; k < 7; k++) { int id = idx_fn(r, k); idxs[k] = id; z += w[id] * r.x[k]; }
            double p1 = 1.0 / (1.0 + exp(z));
            double d1 = (r.b ? 1.0 : 0.0) - p1, d2 = p1 * (1.0 - p1);
            for (int i = 0; i < 7; i++) {
                int ii = idxs[i]; g[ii] += d1 * r.x[i];
                for (int j = 0; j < 7; j++) H[ii][idxs[j]] += d2 * r.x[i] * r.x[j];
            }
        }
        vector<vector<double>> A = H; vector<double> rhs = g;
        for (int i = 0; i < T; i++) {
            int piv = i; for (int r = i + 1; r < T; r++) if (fabs(A[r][i]) > fabs(A[piv][i])) piv = r;
            swap(A[i], A[piv]); swap(rhs[i], rhs[piv]);
            if (fabs(A[i][i]) < 1e-12) continue;
            for (int r = i + 1; r < T; r++) { double m = A[r][i]/A[i][i]; for (int c = i; c < T; c++) A[r][c] -= m*A[i][c]; rhs[r] -= m*rhs[i]; }
        }
        vector<double> st(T, 0.0); double maxs = 0;
        for (int i = T - 1; i >= 0; i--) {
            if (fabs(A[i][i]) < 1e-12) continue;
            double s = rhs[i]; for (int c = i + 1; c < T; c++) s -= A[i][c] * st[c];
            st[i] = max(-1.0, min(1.0, s / A[i][i])); w[i] -= st[i]; maxs = max(maxs, fabs(st[i]));
        }
        if (maxs < 1e-7) break;
    }
    double loss = 0.0;
    for (const Row& r : rows) {
        double z = 0; for (int k = 0; k < 7; k++) z += w[idx_fn(r, k)] * r.x[k];
        double sz = r.b ? z : -z; loss += (sz > 30.0) ? sz : log1p(exp(sz));
    }
    tbl_out = w;
    return loss / log(142.0);
}

double quantize(const vector<Row>& rows, int T, function<int(const Row&, int)> idx_fn, const vector<double>& wc, double div_v, double off_v, vector<int>& q_out) {
    vector<int> q(T);
    for (int i = 0; i < T; i++) q[i] = max(0, min(9, (int)round((wc[i] + off_v) * div_v)));
    auto ev = [&](const vector<int>& qq) {
        double loss = 0;
        for (const Row& r : rows) {
            double z = 0; for (int k = 0; k < 7; k++) z += (qq[idx_fn(r, k)] / div_v - off_v) * r.x[k];
            double sz = r.b ? z : -z; loss += (sz > 30.0) ? sz : log1p(exp(sz));
        }
        return loss / log(142.0);
    };
    double best = ev(q); bool imp = true;
    while (imp) {
        imp = false;
        for (int i = 0; i < T; i++) {
            int o = q[i], bv = o;
            for (int v = max(0, o-2); v <= min(9, o+2); v++) {
                if (v == o) continue;
                q[i] = v; double sc = ev(q);
                if (sc < best - 1e-6) { best = sc; bv = v; imp = true; }
            }
            q[i] = bv;
        }
    }
    q_out = q; return best;
}

int main() {
    load_data();
    vector<int> ctx7 = {-1, 0, 1, -2, 2, 3, 102};
    auto rows = collect(ctx7);
    auto g_EML = [](const Row& r){ return r.K < 0 ? 2 : (r.K == 0 ? 1 : 0); }; // 0:L, 1:E, 2:M

    vector<vector<double>> W(3, vector<double>(7)), H(3, vector<double>(7, 0.0));
    {
        vector<double> w21;
        fit_table(rows, 21, [&](const Row& r, int k){ return k + 7*g_EML(r); }, w21);
        for (int g = 0; g < 3; g++) for (int k = 0; k < 7; k++) W[g][k] = w21[g*7+k];
        for (const auto& r : rows) {
            int g = g_EML(r); double z = 0; for (int k = 0; k < 7; k++) z += W[g][k] * r.x[k];
            double p = 1.0 / (1.0 + exp(z)), d2 = p * (1.0 - p);
            for (int k = 0; k < 7; k++) H[g][k] += d2 * r.x[k] * r.x[k];
        }
    }

    struct Sch { const char* nm; vector<int> sh; int code51; };
    // sh = {L, E, M}; code51 = total code bytes with /5-1 (393 for k+!K+(K<1), 10B expr, T=9)
    // Formula: 393 + (exprLen - 10) + (T - 9)
    vector<Sch> schs = {
        {"k+!K+(K<1)   {0,2,1}", {0,2,1}, 393}, // 10B, T=9
        {"k+!K+(K>=0)  {1,2,0}", {1,2,0}, 394}, // 11B, T=9
        {"k+2*!K+(K>=0){1,3,0}", {1,3,0}, 397}, // 13B, T=10
        {"k+!K+2*(K>=0){2,3,0}", {2,3,0}, 397}, // 13B, T=10
        {"k+3*!K+(K>=0){1,4,0}", {1,4,0}, 398}, // 13B, T=11
        {"k+2*!K+(K<1) {0,3,1}", {0,3,1}, 396}, // 12B, T=10
        {"k+!K+2*(K<0) {0,1,2}", {0,1,2}, 395}, // 12B, T=9
        {"k+!K+3*(K<0) {0,1,3}", {0,1,3}, 396}, // 12B, T=10
        {"k+(K>0)+2*(K<0){1,0,2}",{1,0,2},397}, // 14B, T=9
        {"k+2*(K>0)+(K<0){2,0,1}",{2,0,1},397}, // 14B, T=9
        {"k+2*(K>=0)+(K>0){3,2,0}",{3,2,0},399},// 15B, T=10
        {"k+(K>=0)+2*(K>0){3,1,0}",{3,1,0},399},// 15B, T=10
        {"k+(K>=0)+(K>0)  {2,1,0}",{2,1,0},396},// 13B, T=9
    };
    struct Fml { double div, off; int dC; const char* nm; };
    vector<Fml> fmls = {
        {5.0, 1.0, 0, "/5-1"},
        {7.0, 0.7, 1, "/7-.7"},
        {6.0, 0.8, 1, "/6-.8"},
        {9.0, 0.4, 1, "/9-.4"},
        {8.0, 0.5, 1, "/8-.5"},
        {7.0, 0.6, 1, "/7-.6"},
    };
    const char* cn[] = {"-L","0","1","~L","2","3","u-20"};

    for (auto& sc : schs) {
        int T = 7 + *max_element(sc.sh.begin(), sc.sh.end());
        vector<int> perm = {0,1,2,3,4,5,6};
        vector<pair<double, vector<int>>> cands;
        do {
            vector<double> sH(T,0), sHW(T,0), sHW2(T,0);
            for (int g = 0; g < 3; g++) for (int k = 0; k < 7; k++) {
                int idx = k + sc.sh[g], ck = perm[k];
                double h = H[g][ck], w = W[g][ck];
                sH[idx] += h; sHW[idx] += h*w; sHW2[idx] += h*w*w;
            }
            double pen = 0;
            for (int t = 0; t < T; t++) if (sH[t] > 0) pen += 0.5*(sHW2[t] - sHW[t]*sHW[t]/sH[t]);
            cands.push_back({pen / log(142.0), perm});
        } while (next_permutation(perm.begin(), perm.end()));
        sort(cands.begin(), cands.end());

        double best_est = 1e9, best_q = 1e9, best_c = 1e9;
        vector<int> bp, bq; string bf; int bc = 0;
        for (int ci = 0; ci < 8; ci++) {
            auto p = cands[ci].second;
            int inv[7]; for (int k = 0; k < 7; k++) inv[p[k]] = k;
            auto ifn = [&](const Row& r, int orig_k){ return inv[orig_k] + sc.sh[g_EML(r)]; };
            vector<double> wt;
            double lc = fit_table(rows, T, ifn, wt);
            for (auto& fm : fmls) {
                vector<int> q;
                double lq = quantize(rows, T, ifn, wt, fm.div, fm.off, q);
                int cLen = sc.code51 + fm.dC;
                if (cLen + lq < best_est) { best_est = cLen + lq; best_q = lq; best_c = lc; bp = p; bq = q; bf = fm.nm; bc = cLen; }
            }
        }
        printf("  %-24s code=%d %-5s: cont=%.3f q=%.3f est=%.2f digs=",
               sc.nm, bc, bf.c_str(), best_c, best_q, best_est);
        for (int d : bq) printf("%d", d);
        printf(" perm=[");
        for (int k = 0; k < 7; k++) printf("%s%s", cn[bp[k]], k==6?"]\n":",");
    }
    return 0;
}
