#include <bits/stdc++.h>
using namespace std;

// Fast exact pokemon fixed-weight base-142 searcher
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

int ord_to_base[35];
int path_buf[20];
int perm_g[6];
double wEL[6], wM[6];
int mShift_g = 3;

struct Ev {
    double t1; // 1 + t
    uint8_t b;
};
vector<Ev> evs;
double ideal_bits;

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
    double t = 1.0;
    const double* ws = (K < 0) ? wM : wEL;
    for (int k = 0; k < 6; k++) {
        uint64_t key = make_key(L, perm_g[k], K, path_len);
        int h = ht_get(key);
        slots[k] = h;
        t *= pow((double)ht_c0[h] / (double)ht_c1[h], ws[k]);
    }
    double t1 = t + 1.0;
    evs.push_back({t1, (uint8_t)b});
    double p = 1.0 / t1;
    ideal_bits -= log2(b ? p : 1.0 - p);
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
            dec_step(L, path_len, (~l) >> mShift_g, more);
            if (!more) break;
        }
        l++;
    }
}

// Fast base-142 range encode & hole check
static const int B = 142;
static const int OFF = 15;
static const int DMIN1 = 14;

// Check if dg[0..len-1] packs cleanly in base-142 without holes or '*/' or trailing '*'
bool pack142_ok(const vector<uint8_t>& dg, int len, int& out_bytes) {
    int bytes = 0;
    int prev_ch = -1; // next char in forward order (since we scan backward)
    for (int k = len - 1; k >= 0;) {
        int x = dg[k];
        int ch;
        if (x >= DMIN1) {
            ch = x - DMIN1;
            k--;
            bytes += 1;
        } else {
            if (k < 1) return false;
            ch = 1 + dg[k - 1] + B * (1 + x) - OFF;
            if (ch > 2047) return false; // hole!
            k -= 2;
            bytes += 2;
        }
        if (ch == '*' && (prev_ch == '/' || prev_ch == -1)) return false;
        prev_ch = ch;
    }
    out_bytes = bytes;
    return true;
}

int try_encode(int th, int R0, int orBit, const vector<int>& tail_dg, int& best_tl) {
    uint32_t R = R0;
    static vector<uint8_t> dg;
    dg.clear();
    dg.reserve(2400);
    for (const auto& ev : evs) {
        // 6 renorm checks per decision
        for (int r = 0; r < 6; r++) {
            if (R < (uint32_t)th) {
                R *= B;
                dg.push_back(0);
                if (R >= 2147483648u) return -1;
            }
        }
        uint32_t y = ((uint32_t)(R / ev.t1)) | orBit;
        if (y < 1 || y >= R) return -1;
        if (ev.b) R = y;
        else {
            uint32_t carry = y;
            int idx = (int)dg.size() - 1;
            while (carry > 0 && idx >= 0) {
                uint32_t s = dg[idx] + carry;
                dg[idx] = s % B;
                carry = s / B;
                idx--;
            }
            if (carry > 0) return -1;
            R -= y;
        }
    }
    int Dcnt = (int)dg.size();
    int tailW = min(8, Dcnt);
    __int128 Llo = 0;
    for (int k = Dcnt - tailW; k < Dcnt; k++) Llo = Llo * B + dg[k];

    for (int tl = min((int)tail_dg.size(), 6); tl >= 0; tl--) {
        __int128 tv = 0, M = 1;
        for (int k = 0; k < tl; k++) { tv = tv * B + tail_dg[k]; M *= B; }
        __int128 delta = ((tv - Llo) % M + M) % M;
        if (delta >= R) continue;
        vector<uint8_t> dg2 = dg;
        uint64_t carry = (uint64_t)delta;
        int idx = Dcnt - 1;
        while (carry > 0 && idx >= 0) {
            uint64_t s = dg2[idx] + carry;
            dg2[idx] = s % B;
            carry = s / B;
            idx--;
        }
        if (carry > 0) continue;
        int pbytes = 0;
        if (pack142_ok(dg2, Dcnt - tl, pbytes)) {
            best_tl = tl;
            return pbytes;
        }
    }
    return -1;
}

int main() {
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
    int mode; double div_v, off_v; string digs;
    cin >> mode >> mShift_g >> div_v >> off_v >> digs;
    for (int k = 0; k < 6; k++) cin >> perm_g[k];
    vector<int> base_ord(35, 0);
    for (int i = 1; i <= 34; i++) cin >> base_ord[i];
    string tail_str;
    cin >> tail_str;

    for (int k = 0; k < 6; k++) {
        wEL[k] = (digs[k] - '0') / div_v - off_v;
        int idxM = (mode == 0) ? (k + 2) : (k >> 1);
        wM[k] = (digs[idxM] - '0') / div_v - off_v;
    }

    vector<int> tail_dg;
    for (unsigned char ch : tail_str) tail_dg.push_back((int)ch + OFF - 1);

    vector<int> THS;
    for (int e : {1000, 10000, 100000, 1000000})
        for (int m = 1; m <= 9; m++) THS.push_back(m * e);
    THS.push_back(10000000);

    mt19937 rng(42);
    int best_payload = 1e9;
    vector<int> best_ord = base_ord;
    int best_th = 0, best_or = 0, best_tl = 0;
    double best_ideal = 1e9;

    // Try base_ord first, then small perturbations of rare letters (pos 15..34)
    for (int trial = 0; trial < 400; trial++) {
        vector<int> ord = base_ord;
        if (trial > 0) {
            int nswaps = 1 + (rng() % 3);
            for (int s = 0; s < nswaps; s++) {
                int a = 18 + (rng() % 17);
                int b = 18 + (rng() % 17);
                swap(ord[a], ord[b]);
            }
        }
        cur_gen++;
        for (int i = 1; i <= 34; i++) ord_to_base[i] = ord[i];
        evs.clear();
        ideal_bits = 0.0;
        dfs(0, -1, 0);
        double ideal_b = ideal_bits / log2(142.0);
        if (trial == 0) cerr << "Base ideal142=" << fixed << setprecision(3) << ideal_b << " evs=" << evs.size() << "\n";
        if (ideal_b > best_ideal + 2.0 && best_payload < 1e9) continue;

        for (int orBit : {0, 1}) {
            for (int th : THS) {
                int tl = 0;
                int pb = try_encode(th, 3, orBit, tail_dg, tl);
                if (pb > 0 && pb < best_payload) {
                    best_payload = pb;
                    best_ord = ord;
                    best_th = th;
                    best_or = orBit;
                    best_tl = tl;
                    best_ideal = ideal_b;
                    cout << "HIT trial=" << trial << " payload=" << pb << " th=" << th << " orBit=" << orBit << " tl=" << tl << " ideal=" << fixed << setprecision(3) << ideal_b << " ord=";
                    for (int i = 1; i <= 34; i++) cout << ord[i] << (i==34?'\n':',');
                    cout.flush();
                }
            }
        }
    }
    return 0;
}
