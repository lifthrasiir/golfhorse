#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <map>
#include <set>
#include <cmath>
#include <cstring>
#include <cassert>
#include <cstdio>
#include <algorithm>
#include <random>
#include <chrono>
#include <cstdint>
using namespace std;

// Ultra-fast exact base-142 searcher for ctx7 + u2 + j>L|| + k+!K+(K<1)
// Supports tl=2..7 with free (s, L, u) parameter renaming!

vector<uint32_t> id_to_cp;
map<uint32_t, int> cp_to_id;
vector<string> id_to_utf8;

vector<uint32_t> utf8_decode(const string& s, vector<string>* chars = nullptr) {
    vector<uint32_t> out;
    for (size_t i = 0; i < s.size(); ) {
        unsigned char c = s[i]; uint32_t cp = 0; int len = 1;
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

struct Node { uint64_t mask = 0; int child[35]; Node() { memset(child, -1, sizeof(child)); } };
vector<Node> trie;

void load_data(const string& alpha) {
    trie.clear(); cp_to_id.clear(); id_to_utf8.clear();
    id_to_cp = utf8_decode(alpha, &id_to_utf8);
    assert(id_to_cp.size() == 35);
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

constexpr int HT_BITS = 17, HT_SIZE = 1 << HT_BITS, HT_MASK = HT_SIZE - 1;
uint64_t ht_key[HT_SIZE];
uint16_t ht_c0[HT_SIZE], ht_c1[HT_SIZE];
uint32_t ht_gen[HT_SIZE], cur_gen = 0;

inline uint64_t hash64(uint64_t x) {
    x ^= x >> 30; x *= 0xbf58476d1ce4e5b9ULL;
    x ^= x >> 27; x *= 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}
inline int ht_get(uint64_t key) {
    int h = hash64(key) & HT_MASK;
    while (ht_gen[h] == cur_gen) { if (ht_key[h] == key) return h; h = (h + 1) & HT_MASK; }
    ht_gen[h] = cur_gen; ht_key[h] = key; ht_c0[h] = 2; ht_c1[h] = 1; return h;
}

int ord_to_base[35];
int path_buf[20];
int perm_g[7];
double wL[7], wE[7], wM[7];

struct Ev {
    double t1;
    uint8_t b;
    uint8_t nRenorm; // number of non-skipped contexts (5 at L=1, 6 at L=2, 7 at L>=3 or root)
};
vector<Ev> evs;
double ideal_bits;

inline uint64_t make_key(int L, int j_code, int K, int path_len, int u_val) {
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
    return (suf << 21) | ((uint64_t)(suf_len & 7) << 18) | ((uint64_t)((K + 40) & 127) << 11) | (uint64_t)((j_val + 40) & 255);
}

inline void dec_step(int L, int path_len, int K, int b, int u_val) {
    int slots[7];
    double t = 1.0;
    uint8_t nR = 0;
    const double* ws = (K < 0) ? wM : (K == 0 ? wE : wL);
    for (int k = 0; k < 7; k++) {
        int jc = perm_g[k];
        if (L > 0 && jc > 0 && jc < 50 && jc > L) { slots[k] = -1; continue; }
        nR++;
        int h = ht_get(make_key(L, jc, K, path_len, u_val));
        slots[k] = h;
        t *= pow((double)ht_c0[h] / (double)ht_c1[h], ws[k]);
    }
    double t1 = t + 1.0;
    evs.push_back({t1, (uint8_t)b, nR});
    double p = 1.0 / t1;
    ideal_bits -= log2(b ? p : 1.0 - p);
    if (b) { for (int k = 0; k < 7; k++) if (slots[k] >= 0) ht_c1[slots[k]] += 2; }
    else   { for (int k = 0; k < 7; k++) if (slots[k] >= 0) ht_c0[slots[k]] += 1; }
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
                int next_u = (u_val < 0 ? 0 : ((2 * u_val) & 2)) | (l < 7 ? 1 : 0);
                dfs(trie[u_node].child[bc], (L < 0) ? 1 : (L + 1), path_len + 1, next_u);
            }
            int more = 0;
            for (int c = l + 1; c <= 34; c++) if (trie[u_node].child[ord_to_base[c]] != -1) { more = 1; break; }
            dec_step(L, path_len, (~l) >> 3, more, u_val);
            if (!more) break;
        }
        l++;
    }
}

static const int B = 142, OFF = 15, DMIN1 = 14;
static const int dStar = '*' + OFF - 1;
static const int dSlash = '/' + OFF - 1;
static const int dComma = ',' + OFF - 1;

bool pack142_ok(const uint8_t* dg, int len, int& out_bytes) {
    int bytes = 0, prev_ch = -1;
    for (int k = len - 1; k >= 0;) {
        int x = dg[k], ch;
        if (x >= DMIN1) { ch = x - DMIN1; k--; bytes += 1; }
        else {
            if (k < 1) return false;
            ch = 1 + dg[k - 1] + B * (1 + x) - OFF;
            if (ch > 2047) return false;
            k -= 2; bytes += 2;
        }
        if (ch == '*' && (prev_ch == '/' || prev_ch == -1)) return false;
        prev_ch = ch;
    }
    out_bytes = bytes;
    return true;
}

// Free single-char identifier candidates (not used in template: R i F s L u l D K t j k c B h X b y)
string FREE_STR;
vector<char> S_CANDS, L_CANDS, U_CANDS;
bool is_free_digit[142];
char digit_to_char[142];

struct Hit {
    int payload = 1e9;
    int th = 0, orBit = 0, tl = 0;
    char sC = 's', lC = 'L', uC = 'u';
};

bool try_encode(int th, int orBit, int best_payload, Hit& hit) {
    uint32_t R = 3;
    static uint8_t dg[2600];
    int Dcnt = 0;
    for (const auto& ev : evs) {
        for (int r = 0; r < ev.nRenorm; r++) {
            if (R < (uint32_t)th) {
                R *= B;
                dg[Dcnt++] = 0;
                if (R >= 2147483648u) return false;
            }
        }
        uint32_t y = ((uint32_t)(R / ev.t1)) | orBit;
        if (y < 1 || y >= R) return false;
        if (ev.b) R = y;
        else {
            uint32_t carry = y;
            int idx = Dcnt - 1;
            while (carry > 0 && idx >= 0) {
                uint32_t s = dg[idx] + carry;
                dg[idx] = s % B;
                carry = s / B;
                idx--;
            }
            if (carry > 0) return false;
            R -= y;
        }
    }
    if (Dcnt - 7 >= best_payload) return false;

    static const __int128 M2 = (__int128)B * B;
    static const __int128 M3 = M2 * B;
    static const __int128 M4 = M3 * B;
    static const __int128 M5 = M4 * B;
    static const __int128 M6 = M5 * B;
    static const __int128 M7 = M6 * B;

    __int128 Llo7 = 0;
    for (int k = Dcnt - 7; k < Dcnt; k++) Llo7 = Llo7 * B + dg[k];
    __int128 Llo6 = Llo7 % M6, Llo5 = Llo7 % M5, Llo4 = Llo7 % M4, Llo3 = Llo7 % M3, Llo2 = Llo7 % M2;

    auto finish = [&](int tl, uint64_t delta, char sC, char lC, char uC) -> bool {
        if (Dcnt - tl >= best_payload) return false;
        static uint8_t dg2[2600];
        memcpy(dg2, dg, Dcnt);
        uint64_t carry = delta;
        int idx = Dcnt - 1;
        while (carry > 0 && idx >= 0) {
            uint64_t s = dg2[idx] + carry;
            dg2[idx] = s % B;
            carry = s / B;
            idx--;
        }
        if (carry > 0) return false;
        int pbytes = 0;
        if (!pack142_ok(dg2, Dcnt - tl, pbytes)) return false;
        if (pbytes < best_payload) {
            hit.payload = pbytes; hit.th = th; hit.orBit = orBit; hit.tl = tl;
            hit.sC = sC; hit.lC = lC; hit.uC = uC;
            return true;
        }
        return false;
    };

    // Quick check for tl=7 (*/s,L,u)
    if (Dcnt - 7 < best_payload) {
        // Compute range of top 2 digits (Dcnt-7, Dcnt-6) in [Llo7, Llo7 + R)
        __int128 base7 = ((__int128)dStar * B + dSlash) * M5;
        for (char sC : S_CANDS) {
            __int128 bS = base7 + (((__int128)(sC + OFF - 1) * B + dComma) * M3);
            for (char lC : L_CANDS) {
                if (lC == sC) continue;
                __int128 bL = bS + ((__int128)(lC + OFF - 1) * B + dComma) * B;
                // Find smallest delta >= 0 such that bL + dU === Llo7 + delta (mod M7)
                // We want (bL + dU - Llo7) mod M7 < R
                __int128 diff = ((Llo7 - bL) % M7 + M7) % M7; // if diff==0, dU=0 works; we need dU in [diff, diff + R - 1] mod M7
                // Wait: delta = (bL + dU - Llo7) mod M7 < R <=> bL + dU in [Llo7, Llo7 + R - 1] mod M7
                // Easier: for each uC? No, fast range check:
                __int128 d0 = ((bL - Llo7) % M7 + M7) % M7; // delta for dU=0
                // We need (d0 + dU) % M7 < R for some dU in 0..141
                if (d0 < R || d0 + 141 >= M7) {
                    for (char uC : U_CANDS) {
                        if (uC == sC || uC == lC) continue;
                        __int128 tv7 = bL + (uC + OFF - 1);
                        __int128 delta = ((tv7 - Llo7) % M7 + M7) % M7;
                        if (delta < R && finish(7, (uint64_t)delta, sC, lC, uC)) return true;
                    }
                }
            }
        }
    }
    // Check tl=6 (*/s,L,)
    if (Dcnt - 6 < best_payload) {
        __int128 base6 = ((__int128)dStar * B + dSlash) * M4;
        for (char sC : S_CANDS) {
            __int128 bS = base6 + (((__int128)(sC + OFF - 1) * B + dComma) * M2);
            for (char lC : L_CANDS) {
                if (lC == sC) continue;
                __int128 tv6 = bS + (__int128)(lC + OFF - 1) * B + dComma;
                __int128 delta = ((tv6 - Llo6) % M6 + M6) % M6;
                if (delta < R && finish(6, (uint64_t)delta, sC, lC, 'u')) return true;
            }
        }
    }
    // Check tl=5 (*/s,L)
    if (Dcnt - 5 < best_payload) {
        __int128 base5 = ((__int128)dStar * B + dSlash) * M3;
        for (char sC : S_CANDS) {
            __int128 bS = base5 + (((__int128)(sC + OFF - 1) * B + dComma) * B);
            for (char lC : L_CANDS) {
                if (lC == sC) continue;
                __int128 tv5 = bS + (lC + OFF - 1);
                __int128 delta = ((tv5 - Llo5) % M5 + M5) % M5;
                if (delta < R && finish(5, (uint64_t)delta, sC, lC, 'u')) return true;
            }
        }
    }
    // Check tl=4 (*/s,)
    if (Dcnt - 4 < best_payload) {
        __int128 base4 = ((__int128)dStar * B + dSlash) * M2;
        for (char sC : S_CANDS) {
            __int128 tv4 = base4 + (__int128)(sC + OFF - 1) * B + dComma;
            __int128 delta = ((tv4 - Llo4) % M4 + M4) % M4;
            if (delta < R && finish(4, (uint64_t)delta, sC, 'L', 'u')) return true;
        }
    }
    // Check tl=3 (*/s)
    if (Dcnt - 3 < best_payload) {
        __int128 base3 = ((__int128)dStar * B + dSlash) * B;
        for (char sC : S_CANDS) {
            __int128 tv3 = base3 + (sC + OFF - 1);
            __int128 delta = ((tv3 - Llo3) % M3 + M3) % M3;
            if (delta < R && finish(3, (uint64_t)delta, sC, 'L', 'u')) return true;
        }
    }
    // Check tl=2 (*/)
    if (Dcnt - 2 < best_payload) {
        __int128 tv2 = (__int128)dStar * B + dSlash;
        __int128 delta = ((tv2 - Llo2) % M2 + M2) % M2;
        if (delta < R && finish(2, (uint64_t)delta, 's', 'L', 'u')) return true;
    }
    return false;
}

int main(int argc, char** argv) {
    if (argc < 13) {
        fprintf(stderr, "Usage: %s <alpha> <digs> <div> <off> <p0..p6> <trials> <seed>\n", argv[0]);
        return 1;
    }
    string alpha = argv[1];
    string digs = argv[2];
    double div_v = atof(argv[3]);
    double off_v = atof(argv[4]);
    for (int k = 0; k < 7; k++) perm_g[k] = atoi(argv[5 + k]);
    int trials = atoi(argv[12]);
    int seed = (argc > 13) ? atoi(argv[13]) : 42;

    load_data(alpha);
    for (int k = 0; k < 7; k++) {
        wL[k] = (digs[k] - '0') / div_v - off_v;
        wM[k] = (digs[k + 1] - '0') / div_v - off_v;
        wE[k] = (digs[k + 2] - '0') / div_v - off_v;
    }

    string used = "RiFsLuDKtjkcBhXbyl";
    string all = "$ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_";
    S_CANDS.push_back('s'); L_CANDS.push_back('L'); U_CANDS.push_back('u');
    for (char ch : all) {
        if (used.find(ch) == string::npos) {
            S_CANDS.push_back(ch); L_CANDS.push_back(ch); U_CANDS.push_back(ch);
        }
    }

    vector<int> THS;
    for (int e : {1000000, 100000, 10000, 1000})
        for (int m = 9; m >= 1; m--) THS.push_back(m * e);
    THS.insert(THS.begin(), 10000000);

    vector<int> base_ord(35, 0);
    for (int i = 1; i <= 34; i++) base_ord[i] = i;

    mt19937 rng(seed);
    int best_payload = 1e9;
    double base_ideal = 1e9;

    for (int trial = 0; trial < trials; trial++) {
        vector<int> ord = base_ord;
        if (trial > 0) {
            int nswaps = 1 + (rng() % 3);
            int lo = (trial % 4 == 0) ? 18 : 24;
            for (int s = 0; s < nswaps; s++) {
                int a = lo + (rng() % (35 - lo));
                int b = lo + (rng() % (35 - lo));
                swap(ord[a], ord[b]);
            }
        }
        cur_gen++;
        for (int i = 1; i <= 34; i++) ord_to_base[i] = ord[i];
        evs.clear(); ideal_bits = 0.0;
        dfs(0, -1, 0, -1);
        double ideal_b = ideal_bits / log2(142.0);
        if (trial == 0) {
            base_ideal = ideal_b;
            fprintf(stderr, "Base ideal142=%.4f evs=%zu\n", ideal_b, evs.size());
        }
        if (ideal_b > base_ideal + 1.5 && best_payload < 1e9) continue;

        for (int orBit : {0, 1}) {
            for (int th : THS) {
                Hit hit;
                if (try_encode(th, orBit, best_payload, hit)) {
                    best_payload = hit.payload;
                    string al = "_";
                    for (int i = 1; i <= 34; i++) al += id_to_utf8[ord[i]];
                    printf("HIT trial=%d payload=%d ideal=%.4f th=%d orBit=%d tl=%d s=%c L=%c u=%c alpha=\"%s\"\n",
                           trial, hit.payload, ideal_b, hit.th, hit.orBit, hit.tl, hit.sC, hit.lC, hit.uC, al.c_str());
                    fflush(stdout);
                }
            }
        }
    }
    return 0;
}
