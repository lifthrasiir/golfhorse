#include <bits/stdc++.h>
using namespace std;

// Fast C++17 (-O3) replica of the fixed-weight trie-DFS model for
// simulated annealing + all-pairs swap alphabet & weight-digit optimization.
// Compile: g++ -O3 -std=c++17 exp/fw/opt_ord2.cpp -o opt_ord2

struct Node {
    uint64_t mask = 0;
    int child[35];
    Node() { memset(child, -1, sizeof(child)); }
};

vector<Node> trie;

constexpr int HT_BITS = 17;
constexpr int HT_SIZE = 1 << HT_BITS;
constexpr int HT_MASK = HT_SIZE - 1;

uint64_t ht_key[HT_SIZE];
uint16_t ht_c0[HT_SIZE], ht_c1[HT_SIZE];
uint32_t ht_gen[HT_SIZE];
uint32_t cur_gen = 0;

inline uint64_t hash64(uint64_t x) {
    x ^= x >> 30;
    x *= 0xbf58476d1ce4e5b9ULL;
    x ^= x >> 27;
    x *= 0x94d049bb133111ebULL;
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
    ht_c0[h] = 2;
    ht_c1[h] = 1;
    return h;
}

double log_tbl[8192];

struct Cfg {
    int perm[6];
    int mode;   // 0: k+2*m, 1: k+m, 2: k>>m, 3: k^m
    int mShift; // 0 (~l), 1 (~l>>1), 2 (~l>>2), 3 (~l>>3), 4 (~l>>4)
    double wEL[6], wM[6];
};

int ord_to_base[35];
int path_buf[20];
double eval_ideal;
Cfg cur_cfg;

inline uint64_t make_key(int L, int j_code, int K, int path_len) {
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
    return (suf << 21) | ((uint64_t)(suf_len & 7) << 18) | ((uint64_t)((K + 40) & 127) << 11) | (uint64_t)((j_val + 32) & 255);
}

inline void dec_step(int L, int path_len, int K, int b) {
    int slots[6];
    double z = 0.0;
    const double* ws = (K < 0) ? cur_cfg.wM : cur_cfg.wEL;
    for (int k = 0; k < 6; k++) {
        uint64_t key = make_key(L, cur_cfg.perm[k], K, path_len);
        int h = ht_get(key);
        slots[k] = h;
        z += ws[k] * (log_tbl[ht_c0[h]] - log_tbl[ht_c1[h]]);
    }
    double sz = b ? z : -z;
    eval_ideal += (sz > 30.0) ? sz : log1p(exp(sz));
    if (b) { for (int k = 0; k < 6; k++) ht_c1[slots[k]] += 2; }
    else   { for (int k = 0; k < 6; k++) ht_c0[slots[k]] += 1; }
}

void dfs(int u, int L, int path_len) {
    uint64_t mask = trie[u].mask;
    int l = 0;
    for (;;) {
        int b = (l == 0) ? ((mask & 1ULL) ? 1 : 0) : ((trie[u].child[ord_to_base[l]] != -1) ? 1 : 0);
        dec_step(L, path_len, l, b);
        if (b) {
            if (l > 0) {
                int bc = ord_to_base[l];
                path_buf[path_len] = bc;
                dfs(trie[u].child[bc], (L < 0) ? 1 : (L + 1), path_len + 1);
            }
            int more = 0;
            for (int c = l + 1; c <= 34; c++) if (trie[u].child[ord_to_base[c]] != -1) { more = 1; break; }
            dec_step(L, path_len, (~l) >> cur_cfg.mShift, more);
            if (!more) break;
        }
        l++;
    }
}

double evaluate(const vector<int>& ord, const Cfg& cfg) {
    cur_gen++;
    if (cur_gen == 0) { memset(ht_gen, 0, sizeof(ht_gen)); cur_gen = 1; }
    for (int i = 1; i <= 34; i++) ord_to_base[i] = ord[i];
    cur_cfg = cfg;
    eval_ideal = 0.0;
    dfs(0, -1, 0);
    return eval_ideal / log(141.56);
}

int main() {
    for (int i = 1; i < 8192; i++) log_tbl[i] = log((double)i);
    int nw; cin >> nw;
    trie.emplace_back();
    for (int i = 0; i < nw; i++) {
        int len; cin >> len;
        int u = 0;
        for (int j = 0; j < len; j++) {
            int c; cin >> c;
            if (trie[u].child[c] == -1) { trie[u].child[c] = trie.size(); trie.emplace_back(); }
            trie[u].mask |= (1ULL << c);
            u = trie[u].child[c];
        }
        trie[u].mask |= 1ULL;
    }

    int mode, mShift, nDigs, secs, fixFirst;
    double div_v, off_v;
    string digs;
    cin >> mode >> mShift >> div_v >> off_v >> nDigs >> digs;
    Cfg cfg; cfg.mode = mode; cfg.mShift = mShift;
    for (int k = 0; k < 6; k++) cin >> cfg.perm[k];
    vector<int> ord(35, 0);
    for (int i = 1; i <= 34; i++) cin >> ord[i];
    cin >> secs >> fixFirst;

    auto set_digs = [&](const string& d) {
        for (int k = 0; k < 6; k++) {
            cfg.wEL[k] = (d[k] - '0') / div_v - off_v;
            int idxM = (mode == 0) ? (k + 2) : (mode == 1 ? (k + 1) : (mode == 2 ? (k >> 1) : (k ^ 1)));
            cfg.wM[k] = (d[idxM] - '0') / div_v - off_v;
        }
    };
    set_digs(digs);

    double best = evaluate(ord, cfg);
    vector<int> best_ord = ord;
    string best_digs = digs;

    int loIdx = fixFirst ? 2 : 1;
    mt19937 rng(1337 + mode * 100 + mShift * 17);
    auto t0 = chrono::steady_clock::now();
    int tries = 0;
    double cur = best;
    vector<int> cur_ord = best_ord;

    while (true) {
        double el = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
        if (el >= secs) break;
        double temp = 0.25 * pow(0.005, el / secs);
        vector<int> cand = cur_ord;
        int i = loIdx + rng() % (35 - loIdx);
        int j = loIdx + rng() % (35 - loIdx);
        if (i == j) continue;
        if (rng() % 2) swap(cand[i], cand[j]);
        else { int v = cand[i]; cand.erase(cand.begin() + i); cand.insert(cand.begin() + j, v); }
        double sc = evaluate(cand, cfg);
        tries++;
        if (sc < cur || uniform_real_distribution<double>(0, 1)(rng) < exp((cur - sc) / temp)) {
            cur = sc; cur_ord = cand;
            if (sc < best - 1e-6) { best = sc; best_ord = cand; }
        }
        if (tries % 800 == 0) {
            string d = best_digs; double bd = best;
            for (int k = 0; k < nDigs; k++) {
                char bc = d[k];
                for (char ch = '0'; ch <= '9'; ch++) {
                    if (ch == d[k]) continue;
                    d[k] = ch; set_digs(d);
                    double sc2 = evaluate(best_ord, cfg);
                    if (sc2 < bd - 1e-6) { bd = sc2; bc = ch; }
                }
                d[k] = bc;
            }
            if (bd < best - 1e-6) { best = bd; best_digs = d; cur = best; cur_ord = best_ord; }
            set_digs(best_digs);
        }
    }
    set_digs(best_digs);
    bool imp = true;
    while (imp) {
        imp = false;
        for (int i = loIdx; i <= 34; i++) {
            for (int j = i + 1; j <= 34; j++) {
                swap(best_ord[i], best_ord[j]);
                double sc = evaluate(best_ord, cfg);
                if (sc < best - 1e-5) { best = sc; imp = true; }
                else swap(best_ord[i], best_ord[j]);
            }
        }
    }
    cout << fixed << setprecision(4) << best << " " << best_digs;
    for (int i = 1; i <= 34; i++) cout << " " << best_ord[i];
    cout << "\n";
    return 0;
}
