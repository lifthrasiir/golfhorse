#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <map>
#include <cmath>
#include <cstring>
#include <cassert>
#include <cstdio>
#include <algorithm>
#include <random>
#include <chrono>
#include <cstdint>
using namespace std;

vector<uint32_t> id_to_cp;
map<uint32_t, int> cp_to_id;
vector<string> id_to_utf8;

vector<uint32_t> utf8_decode(const string& s, vector<string>* chars = nullptr) {
    vector<uint32_t> out;
    for (size_t i = 0; i < s.size(); ) {
        unsigned char c = s[i];
        uint32_t cp = 0; int len = 1;
        if (c < 0x80) { cp = c; len = 1; }
        else if ((c & 0xE0) == 0xC0) { cp = ((c & 0x1F) << 6) | (s[i+1] & 0x3F); len = 2; }
        else if ((c & 0xF0) == 0xE0) { cp = ((c & 0x0F) << 12) | ((s[i+1] & 0x3F) << 6) | (s[i+2] & 0x3F); len = 3; }
        else { cp = ((c & 0x07) << 18) | ((s[i+1] & 0x3F) << 12) | ((s[i+2] & 0x3F) << 6) | (s[i+3] & 0x3F); len = 4; }
        out.push_back(cp);
        if (chars) chars->push_back(s.substr(i, len));
        i += len;
    }
    return out;
}

struct Node {
    uint64_t mask = 0;
    int child[35];
    Node() { memset(child, -1, sizeof(child)); }
};
vector<Node> trie;

const string INIT_ALPHA = "_aioeuylrhtngdskfbmpczwvxq'\xc3\xa9 j-\xe2\x99\x82.2\xe2\x99\x80";

void load_data() {
    id_to_cp = utf8_decode(INIT_ALPHA, &id_to_utf8);
    assert(id_to_cp.size() == 35);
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

constexpr int HT_BITS = 17;
constexpr int HT_SIZE = 1 << HT_BITS;
constexpr int HT_MASK = HT_SIZE - 1;
uint64_t ht_key[HT_SIZE];
uint16_t ht_c0[HT_SIZE], ht_c1[HT_SIZE];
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
    ht_c0[h] = 2;
    ht_c1[h] = 1;
    return h;
}

double log_tbl[8192];

struct Cfg {
    int perm[7];     // -1: -L, -2: ~L, 0..3: order, 102: u-20
    int shL, shE, shM;
    int T;
    int vThresh;     // l < vThresh
    int uMask;       // 2 (2-bit) or 6 (3-bit)
    int mShift;      // 3 (~l>>3)
    double div_v, off_v;
    double wL[7], wE[7], wM[7];
};

int ord_to_base[35];
int path_buf[20];
double eval_ideal;
Cfg cur_cfg;

inline uint64_t make_key(int L, int j_code, int K, int path_len, int u_val) {
    int j_val, suf_len = 0;
    if (j_code == 102) {
        j_val = (L < 0) ? 99 : (u_val - 20);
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
    return (suf << 21) | ((uint64_t)(suf_len & 7) << 18) | ((uint64_t)((K + 40) & 127) << 11) | (uint64_t)((j_val + 40) & 255);
}

inline void dec_step(int L, int path_len, int K, int b, int u_val) {
    int slots[7];
    double z = 0.0;
    const double* ws = (K < 0) ? cur_cfg.wM : (K == 0 ? cur_cfg.wE : cur_cfg.wL);
    for (int k = 0; k < 7; k++) {
        uint64_t key = make_key(L, cur_cfg.perm[k], K, path_len, u_val);
        int h = ht_get(key);
        slots[k] = h;
        z += ws[k] * (log_tbl[ht_c0[h]] - log_tbl[ht_c1[h]]);
    }
    double sz = b ? z : -z;
    eval_ideal += (sz > 30.0) ? sz : log1p(exp(sz));
    if (b) { for (int k = 0; k < 7; k++) ht_c1[slots[k]] += 2; }
    else   { for (int k = 0; k < 7; k++) ht_c0[slots[k]] += 1; }
}

void dfs(int u_node, int L, int path_len, int u_val) {
    uint64_t mask = trie[u_node].mask;
    int l = 0;
    for (;;) {
        int b = (l == 0) ? ((mask & 1ULL) ? 1 : 0) : ((trie[u_node].child[ord_to_base[l]] != -1) ? 1 : 0);
        dec_step(L, path_len, l, b, u_val);
        if (b) {
            if (l > 0) {
                int bc = ord_to_base[l];
                path_buf[path_len] = bc;
                int next_u = (u_val < 0 ? 0 : ((2 * u_val) & cur_cfg.uMask)) | (l < cur_cfg.vThresh ? 1 : 0);
                dfs(trie[u_node].child[bc], (L < 0) ? 1 : (L + 1), path_len + 1, next_u);
            }
            int more = 0;
            for (int c = l + 1; c <= 34; c++) if (trie[u_node].child[ord_to_base[c]] != -1) { more = 1; break; }
            dec_step(L, path_len, (~l) >> cur_cfg.mShift, more, u_val);
            if (!more) break;
        }
        l++;
    }
}

double evaluate(const vector<int>& ord, const Cfg& cfg) {
    // Check R=i=3 root constraint: first symbol ord[1] must exist at root AND sum(wE) > 1.05
    if (trie[0].child[ord[1]] == -1) return 1e9;
    double sumE = 0;
    for (int k = 0; k < 7; k++) sumE += cfg.wE[k];
    if (sumE < 1.05) return 1e9;

    cur_gen++;
    if (cur_gen == 0) { memset(ht_gen, 0, sizeof(ht_gen)); cur_gen = 1; }
    for (int i = 1; i <= 34; i++) ord_to_base[i] = ord[i];
    cur_cfg = cfg;
    eval_ideal = 0.0;
    dfs(0, -1, 0, -1);
    return eval_ideal / log(142.0);
}

void set_digs(Cfg& cfg, const string& d) {
    for (int k = 0; k < 7; k++) {
        cfg.wL[k] = (d[k + cfg.shL] - '0') / cfg.div_v - cfg.off_v;
        cfg.wE[k] = (d[k + cfg.shE] - '0') / cfg.div_v - cfg.off_v;
        cfg.wM[k] = (d[k + cfg.shM] - '0') / cfg.div_v - cfg.off_v;
    }
}

int main(int argc, char** argv) {
    for (int i = 1; i < 8192; i++) log_tbl[i] = log((double)i);
    load_data();

    int scheme = (argc > 1) ? atoi(argv[1]) : 0;
    int vThresh = (argc > 2) ? atoi(argv[2]) : 7;
    int secs = (argc > 3) ? atoi(argv[3]) : 30;
    int seed = (argc > 4) ? atoi(argv[4]) : 42;

    Cfg cfg;
    cfg.vThresh = vThresh;
    cfg.uMask = 2;
    cfg.mShift = 3;
    int codeLen = 388;
    string digs;

    // Default perms from probe5:
    // -1:-L, -2:~L, 0, 1, 2, 3, 102:u
    if (scheme == 0) {
        // k+!K+(K<1) {0,2,1} T=9 /5-1 (code 388)
        int p[7] = {102, 2, 0, 1, -2, 3, -1};
        memcpy(cfg.perm, p, sizeof(p));
        cfg.shL = 0; cfg.shE = 2; cfg.shM = 1; cfg.T = 9;
        cfg.div_v = 5.0; cfg.off_v = 1.0;
        digs = "773757888"; codeLen = 388;
    } else if (scheme == 1) {
        // k+2*!K+(K<1) {0,3,1} T=10 /5-1 (code 391)
        int p[7] = {2, 0, 3, 1, -2, -1, 102};
        memcpy(cfg.perm, p, sizeof(p));
        cfg.shL = 0; cfg.shE = 3; cfg.shM = 1; cfg.T = 10;
        cfg.div_v = 5.0; cfg.off_v = 1.0;
        digs = "7377587792"; codeLen = 391;
    } else if (scheme == 2) {
        // k+2*(K<0) {0,0,2} T=9 /5-1 (code 387)
        int p[7] = {0, -1, 102, 3, -2, 2, 1};
        memcpy(cfg.perm, p, sizeof(p));
        cfg.shL = 0; cfg.shE = 0; cfg.shM = 2; cfg.T = 9;
        cfg.div_v = 5.0; cfg.off_v = 1.0;
        digs = "197767755"; codeLen = 387;
    } else if (scheme == 3) {
        // k+4*(K<0) {0,0,4} T=11 /5-1 (code 389)
        int p[7] = {-1, 1, 102, 0, 3, -2, 2};
        memcpy(cfg.perm, p, sizeof(p));
        cfg.shL = 0; cfg.shE = 0; cfg.shM = 4; cfg.T = 11;
        cfg.div_v = 5.0; cfg.off_v = 1.0;
        digs = "97717675684"; codeLen = 389;
    } else if (scheme == 4) {
        // k+!K+(K<1) {0,2,1} T=9 /5-.9 (code 389)
        int p[7] = {102, 2, 0, 1, -2, 3, -1};
        memcpy(cfg.perm, p, sizeof(p));
        cfg.shL = 0; cfg.shE = 2; cfg.shM = 1; cfg.T = 9;
        cfg.div_v = 5.0; cfg.off_v = 0.9;
        digs = "762757888"; codeLen = 389;
    } else if (scheme == 5) {
        // k+!K+(K<1) {0,2,1} T=9 /6-.8 (code 389)
        int p[7] = {102, 2, 0, 1, -2, 3, -1};
        memcpy(cfg.perm, p, sizeof(p));
        cfg.shL = 0; cfg.shE = 2; cfg.shM = 1; cfg.T = 9;
        cfg.div_v = 6.0; cfg.off_v = 0.8;
        digs = "772758899"; codeLen = 389;
    } else if (scheme == 6) {
        // k+!K+(K<1) {0,2,1} T=9 /4-1 (code 388)
        int p[7] = {102, 2, 0, 1, -2, 3, -1};
        memcpy(cfg.perm, p, sizeof(p));
        cfg.shL = 0; cfg.shE = 2; cfg.shM = 1; cfg.T = 9;
        cfg.div_v = 4.0; cfg.off_v = 1.0;
        digs = "662646777"; codeLen = 388;
    } else if (scheme == 7) {
        // k+!K+(K<1) {0,2,1} T=9 /5-1 uMask=6 (3-bit u, code 388)
        int p[7] = {102, 2, 0, 1, -2, 3, -1};
        memcpy(cfg.perm, p, sizeof(p));
        cfg.shL = 0; cfg.shE = 2; cfg.shM = 1; cfg.T = 9;
        cfg.div_v = 5.0; cfg.off_v = 1.0; cfg.uMask = 6;
        digs = "773757888"; codeLen = 388;
    }

    vector<int> ord(35, 0);
    for (int i = 1; i <= 34; i++) ord[i] = i;
    set_digs(cfg, digs);

    double best = evaluate(ord, cfg);
    vector<int> best_ord = ord;
    string best_digs = digs;
    Cfg best_cfg = cfg;

    auto opt_digs = [&](const vector<int>& o, Cfg& c, string& d, double& cur_best) {
        bool imp = true;
        while (imp) {
            imp = false;
            for (int k = 0; k < c.T; k++) {
                char orig = d[k], bc = orig;
                for (char ch = '0'; ch <= '9'; ch++) {
                    if (ch == orig) continue;
                    d[k] = ch; set_digs(c, d);
                    double sc = evaluate(o, c);
                    if (sc < cur_best - 1e-6) { cur_best = sc; bc = ch; imp = true; }
                }
                d[k] = bc;
            }
        }
        set_digs(c, d);
    };
    opt_digs(best_ord, best_cfg, best_digs, best);
    cfg = best_cfg;

    fprintf(stderr, "[sch=%d vT=%d seed=%d] start ideal=%.3f est=%.2f digs=%s\n",
            scheme, vThresh, seed, best, codeLen + best, best_digs.c_str());

    mt19937 rng(seed);
    auto t0 = chrono::steady_clock::now();
    int tries = 0;
    double cur = best;
    vector<int> cur_ord = best_ord;

    while (true) {
        double el = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
        if (el >= secs) break;
        double frac = el / secs;
        double temp = 0.30 * pow(0.003, frac);
        vector<int> cand = cur_ord;
        int mv = rng() % 10;
        if (mv < 5) {
            int i = 1 + rng() % 34, j = 1 + rng() % 34;
            if (i == j) continue;
            swap(cand[i], cand[j]);
        } else if (mv < 9) {
            int i = 1 + rng() % 34, j = 1 + rng() % 34;
            if (i == j) continue;
            int v = cand[i]; cand.erase(cand.begin() + i); cand.insert(cand.begin() + j, v);
        } else {
            // swap two adjacent
            int i = 1 + rng() % 33;
            swap(cand[i], cand[i+1]);
        }
        double sc = evaluate(cand, cfg);
        tries++;
        if (sc < cur || uniform_real_distribution<double>(0, 1)(rng) < exp((cur - sc) / temp)) {
            cur = sc; cur_ord = cand;
            if (sc < best - 1e-6) {
                best = sc; best_ord = cand;
            }
        }
        if (tries % 600 == 0) {
            string d = best_digs; Cfg c2 = cfg; double bd = best;
            opt_digs(best_ord, c2, d, bd);
            if (bd < best - 1e-6) {
                best = bd; best_digs = d; best_cfg = c2; cfg = c2;
                cur = best; cur_ord = best_ord;
            }
            // Also try swapping two context positions in perm!
            for (int a = 0; a < 7; a++) {
                for (int b = a + 1; b < 7; b++) {
                    Cfg c3 = cfg;
                    swap(c3.perm[a], c3.perm[b]);
                    string d3 = best_digs;
                    set_digs(c3, d3);
                    double sc3 = evaluate(best_ord, c3);
                    if (sc3 < best + 0.5) {
                        opt_digs(best_ord, c3, d3, sc3);
                        if (sc3 < best - 1e-5) {
                            best = sc3; best_digs = d3; best_cfg = c3; cfg = c3;
                            cur = best; cur_ord = best_ord;
                        }
                    }
                }
            }
        }
    }

    // Final all-pairs polish + digit polish
    cfg = best_cfg;
    set_digs(cfg, best_digs);
    bool imp = true;
    while (imp) {
        imp = false;
        for (int i = 1; i <= 34; i++) {
            for (int j = i + 1; j <= 34; j++) {
                swap(best_ord[i], best_ord[j]);
                double sc = evaluate(best_ord, cfg);
                if (sc < best - 1e-5) { best = sc; imp = true; }
                else swap(best_ord[i], best_ord[j]);
            }
        }
        double before = best;
        opt_digs(best_ord, cfg, best_digs, best);
        if (best < before - 1e-5) imp = true;
    }

    string alpha = "_";
    for (int i = 1; i <= 34; i++) alpha += id_to_utf8[best_ord[i]];

    printf("RESULT sch=%d vT=%d seed=%d tries=%d code=%d ideal=%.4f est=%.2f digs=%s perm=[",
           scheme, vThresh, seed, tries, codeLen, best, codeLen + best, best_digs.c_str());
    for (int k = 0; k < 7; k++) {
        int j = cfg.perm[k];
        if (j == -1) printf("-L");
        else if (j == -2) printf("~L");
        else if (j == 102) printf("u-20");
        else if (j == 1) printf("t=1");
        else printf("%d", j);
        printf("%s", k == 6 ? "]" : ",");
    }
    printf(" alpha=\"%s\"\n", alpha.c_str());
    return 0;
}
