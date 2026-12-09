// Fast replica of the wordle decoder model (entry.tmpl.js, 2026-12-06 form):
//   r_j = (n0*2**(1-z%8)+a0)/(n1+.9**z*K),  t = 1 + prod r_j**w_j,  P(1) = 1/t
//   w_j -= (b-1/t)*(r_j**eps-1)/(lrc+j),   w0 = j/w0d,  weight sets keyed by (!k, depth)
// The counts of a context column depend only on the column, so ly = ln r per decision is precomputed
// per (code, z, a0) as floats; an evaluation is then a streaming dot product (no hash/count updates).
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <functional>
#include <thread>
#include <atomic>
#include <mutex>
#include <fstream>
#include <sstream>
#include <memory>
#include <list>
#include <algorithm>
using namespace std;

static inline bool bad_char(int c) { return c == 10 || c == 13 || c == 34 || c == 92; }
static inline int utf8_len(int c) { return c < 128 ? 1 : (c < 2048 ? 2 : 3); }
static const int POW3[10] = {1, 3, 9, 27, 81, 243, 729, 2187, 6561, 19683};
static const double INV_LOG2_144 = 1.0 / log2(144.0), INV_LN2 = 1.0 / log(2.0);

struct Dec { uint8_t ex[10], vc[10], depth, k0, ci, b; uint16_t sk, sk2; uint8_t kind = 0, nn = 0; };
static int ESP = getenv("ESP") ? atoi(getenv("ESP")) : 0;
struct NodeI { int start, ncnt, n, depth; };
static vector<NodeI> NODES;

static int MIX2 = getenv("MIX2") ? atoi(getenv("MIX2")) : 0; static double MIX2R = getenv("MIX2R") ? atof(getenv("MIX2R")) : 1.0;
static double MIX2I = getenv("MIX2I") ? atof(getenv("MIX2I")) : 0, MIX1R = getenv("MIX1R") ? atof(getenv("MIX1R")) : 1, MIX1I = getenv("MIX1I") ? atof(getenv("MIX1I")) : 1; static unsigned long long MIX2MASK = getenv("MIX2MASK") ? strtoull(getenv("MIX2MASK"),0,0) : ~0ULL;
static int ESEL = getenv("ESEL") ? atoi(getenv("ESEL")) : 0;  // weight-set key extra: 1 vowel class of c, 2 c, 3 q
static vector<Dec> D;
static int N_DEC = 0;
static unordered_set<string> pre[6];
static int yidx[128];
static string Ycur;
static int NTH = 2;

static void load_words(const char* path = "/Users/senokay/Works/git/golfhorse/wordle/wordle.txt") {
    ifstream f(path); string w;
    while (f >> w) for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l));
}

// element 8 variants (FEAT): 0 = /(.)\1/.test(s+c)
static int LASTB = 2; // previous decision bit; 2 = none yet
static int POSL = getenv("POSL") ? atoi(getenv("POSL")) : 0;
static int FEAT8 = getenv("FEAT8") ? atoi(getenv("FEAT8")) : 0;
// class function of the letter index in Y (-1 for pad/undefined/numbers): 0: ci<P ; 1: ci>>P ; 2: ci/P|0
static int CLSM = getenv("CLSM") ? atoi(getenv("CLSM")) : 0, CLSP = getenv("CLSP") ? atoi(getenv("CLSP")) : 6;
static inline int cls(int ci) { int v = CLSM == 0 ? ci < CLSP : CLSM == 1 ? (ci >> CLSP) : (int)((double)ci / CLSP); return v + 2; }
static void build_decisions(const string& Y) {
    Ycur = Y;
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y[i]] = i;
    D.clear(); D.reserve(310000);
    int P = -1;   // X9=1: global set to k at the end of every F call (stale semantics)
    static int X9 = getenv("X9") ? atoi(getenv("X9")) : 0;
    static unordered_map<string,double> PP; static int PPM = getenv("PPM") ? atoi(getenv("PPM")) : 0;
    if (X9 == 20 && PP.empty()) { ifstream f(getenv("PPF") ? getenv("PPF") : "pp.txt"); string a; double v; while (f >> a >> v) PP[a] = v; }
    function<void(string)> rec = [&](string s) {
        int k = 0, q = -1, d = (int)s.size();
        int ppv = 0; if (X9 == 20) { if (d == 0) ppv = 30; else { double t = 1 / PP.at(s);
            ppv = PPM == 0 ? (int)log2(t) : PPM == 1 ? min((int)t, 30) : PPM == 2 ? (int)to_string((long long)t).size() : PPM == 3 ? min((int)(2 * log2(t)), 30) : PPM == 4 ? min((int)t >> 2, 30) : (int)(log2(t) / 2); } }
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci]; string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            Dec dec; dec.depth = d; dec.k0 = (k == 0); dec.ci = ci; dec.b = b; dec.sk = ESEL == 9 ? d * 3 + min(k, 2) : ESEL == 10 ? d * 4 + min(k, 3) : ESEL == 8 ? (d < 4 ? d * 2 + dec.k0 : 10 + ci * 2 + dec.k0) : ESEL == 7 ? d : ESEL == 4 ? ci : ESEL == 5 ? ci * 2 + dec.k0 : ESEL == 6 ? ci * 5 + d : d * 2 + dec.k0 + 10 * (ESEL == 1 ? (ci < 6) : ESEL == 2 ? ci : ESEL == 3 ? (q < 0 ? 26 : yidx[q]) : 0);
            dec.ex[0] = ci; dec.vc[0] = cls(ci);
            for (int p = 0; p < 4; p++) {
                int sp = POSL ? (p < d ? p : -1) : p - (4 - d);
                if (sp < 0) { dec.ex[1 + p] = 26; dec.vc[1 + p] = cls(-1); }   // padStart: ' ' -> Y.search(' ')=-1 <6
                else { int ch = yidx[(unsigned char)s[sp]]; dec.ex[1 + p] = ch; dec.vc[1 + p] = cls(ch); }
            }
            dec.ex[5] = q < 0 ? 26 : yidx[q]; dec.vc[5] = q < 0 ? cls(-1) : cls(yidx[q]);   // q undefined: search -> -1
            dec.ex[6] = d == 4 ? 4 + ci : d; dec.vc[6] = d == 4 ? cls(ci) : cls(-1);          // d||c
            dec.ex[7] = k; dec.vc[7] = 1;
            int dbl = 0;
            if (FEAT8 == 0) { for (int u = 0; u + 1 < (int)sc.size(); u++) if (sc[u] == sc[u + 1]) dbl = 1; }
            else if (FEAT8 == 1) { dbl = s.find(c) != string::npos; }            // s.includes(c)
            else if (FEAT8 == 2) { auto f = s.find(c); dbl = f == string::npos ? 0 : 1 + (int)f; }   // s.search(c)
            else if (FEAT8 == 3) { dbl = d > 0 && s[d - 1] == c; }               // last letter == c
            else if (FEAT8 == 4) { int n = 0; for (char ch : s) n += ch == c; dbl = n; }  // count of c in s
            else if (FEAT8 == 5) { dbl = 0; }
            else if (FEAT8 == 6) { dbl = LASTB; }                                   // previous decision's bit (global b), 2 = initial
            else if (FEAT8 == 7) { dbl = s < string(1, c); }                       // s<c
            else if (FEAT8 == 8) { dbl = q >= 0 && q < c; }                        // q<c (alphabetical)
            else if (FEAT8 == 9) { dbl = d * 2 + (k == 0); }                       // E = !k+[d,1]
            dec.ex[8] = dbl; dec.vc[8] = 1;
            dec.ex[9] = X9 == 1 ? P + 1 : X9 == 2 ? LASTB : X9 == 3 ? d * 2 + (k == 0) : X9 == 4 ? (q >= 0 && q < c) : X9 == 5 ? (s < string(1, c)) : X9 == 6 ? (d > 0 && s[d - 1] == c) : X9 == 20 ? ppv : 0; dec.vc[9] = 1;
            { int qq = q < 0 ? 26 : yidx[q];
              dec.sk2 = MIX2 == 1 ? ci : MIX2 == 2 ? qq : MIX2 == 3 ? d : MIX2 == 4 ? 0 : MIX2 == 5 ? ci + 26 * d : MIX2 == 6 ? min(k, 9) : MIX2 == 7 ? ci * 2 + (k == 0) : MIX2 == 8 ? qq * 5 + d : MIX2 == 9 ? ci * 3 + min(k, 2) : MIX2 == 10 ? ci * 27 + qq : MIX2 == 11 ? ci * 2 + (d == 4) : MIX2 == 12 ? ci * 4 + (k == 0) * 2 + (d == 4) : 0; }
            D.push_back(dec); LASTB = b;
            if (b) { if (d < 4) rec(sc); k++; q = c; }
        }
        P = k;
    };
    static int BFS = getenv("BFS") ? atoi(getenv("BFS")) : 0;
    if (ESP) {
      static int ESK = getenv("ESK") ? atoi(getenv("ESK")) : 0;
      NODES.clear();
      function<void(string, int)> er = [&](string s, int pn) {
        int d = (int)s.size(); vector<int> ch(26); int n = 0;
        for (int ci = 0; ci < 26; ci++) { ch[ci] = pre[d + 1].count(s + Y[ci]) ? 1 : 0; n += ch[ci]; }
        auto fill = [&](Dec& dec, int ci, const string& sc) {
          dec.depth = d; dec.ci = ci;
          dec.ex[0] = ci; dec.vc[0] = cls(ci < 26 ? ci : -1);
          for (int p = 0; p < 4; p++) { int sp = p - (4 - d);
            if (sp < 0) { dec.ex[1 + p] = 26; dec.vc[1 + p] = cls(-1); } else { int c2 = yidx[(unsigned char)s[sp]]; dec.ex[1 + p] = c2; dec.vc[1 + p] = cls(c2); } }
          dec.ex[5] = pn; dec.vc[5] = 1;
          dec.ex[6] = d == 4 ? 4 + ci : d; dec.vc[6] = d == 4 ? cls(ci < 26 ? ci : -1) : cls(-1);
          int dbl = 0; for (int u = 0; u + 1 < (int)sc.size(); u++) if (sc[u] == sc[u + 1]) dbl = 1;
          dec.ex[8] = dbl; dec.vc[8] = 1; dec.ex[9] = 0; dec.vc[9] = 1; dec.nn = n; };
        NodeI ni{(int)D.size(), 0, n, d};
        for (int m = 1; m <= min(n, 25); m++) { Dec dec{}; fill(dec, 26, s); dec.kind = 1; dec.ex[7] = m; dec.vc[7] = 1; dec.b = n > m; dec.k0 = m == 1;
          dec.sk = 20 + d * 2 + (m == 1); D.push_back(dec); ni.ncnt++; }
        for (int ci = 0; ci < 26; ci++) { Dec dec{}; fill(dec, ci, s + Y[ci]); dec.ex[7] = n; dec.vc[7] = 1; dec.b = ch[ci]; dec.k0 = n == 1;
          dec.sk = ESK == 0 ? d * 2 + (n == 1) : ESK == 1 ? d : ESK == 2 ? d * 3 + min(n - 1, 2) : d * 4 + min(n - 1, 3); D.push_back(dec); }
        NODES.push_back(ni);
        if (d < 4) for (int ci = 0; ci < 26; ci++) if (ch[ci]) er(s + Y[ci], n);
      };
      er("", 27); N_DEC = (int)D.size(); return;
    }
    if (!BFS) { LASTB = 2; rec(""); N_DEC = (int)D.size(); return; }
    // level-order walk; X9 >= 10 are lower-level / neighbour features
    unordered_set<string> seen; vector<string> PL{""};
    for (int d = 0; d < 5; d++) { vector<string> nx;
      for (auto& s : PL) { int k = 0, q = -1;
        for (int ci = 0; ci < 26; ci++) { char c = Y[ci]; string sc = s + c; int b = pre[d + 1].count(sc) ? 1 : 0;
          Dec dec; dec.depth = d; dec.k0 = (k == 0); dec.ci = ci; dec.b = b; dec.sk = d * 2 + dec.k0;
          dec.ex[0] = ci; dec.vc[0] = cls(ci);
          for (int p = 0; p < 4; p++) { int sp = p - (4 - d);
            if (sp < 0) { dec.ex[1 + p] = 26; dec.vc[1 + p] = cls(-1); } else { int ch = yidx[(unsigned char)s[sp]]; dec.ex[1 + p] = ch; dec.vc[1 + p] = cls(ch); } }
          dec.ex[5] = q < 0 ? 26 : yidx[q]; dec.vc[5] = q < 0 ? cls(-1) : cls(yidx[q]);
          dec.ex[6] = d == 4 ? 4 + ci : d; dec.vc[6] = d == 4 ? cls(ci) : cls(-1);
          dec.ex[7] = k; dec.vc[7] = 1;
          int dbl = 0; for (int u = 0; u + 1 < (int)sc.size(); u++) if (sc[u] == sc[u + 1]) dbl = 1;
          dec.ex[8] = dbl; dec.vc[8] = 1;
          int L = d + 1, f = 0;
          if (X9 == 10) f = d >= 1 ? (int)pre[d].count(sc.substr(1)) : 2;
          else if (X9 == 11) { for (int i = 0; i < d; i++) { string t = sc.substr(0, i) + sc.substr(i + 1); f += pre[d].count(t); } f = min(f, 4); }
          else if (X9 == 12) { for (int i = 0; i < d; i++) for (char x = 'a'; x <= 'z'; x++) if (x != sc[i]) { string t = sc; t[i] = x; f += seen.count(t); } f = min(f, 5); }
          else if (X9 == 14) { for (int i = 0; i < d; i++) { int e = 0; for (char x = 'a'; x <= 'z'; x++) if (x != sc[i]) { string t = sc; t[i] = x; e |= (int)seen.count(t); } f += e; } f = min(f, 4); }
          else if (X9 == 15) { for (int m = L - 1; m >= 1; m--) if (pre[m].count(sc.substr(L - m))) { f = m; break; } }
          else if (X9 == 16) { f = d >= 1 ? (int)pre[d].count(sc.substr(1)) : 2; if (f) { int n = 0; for (char x = 'a'; x <= 'z'; x++) n += pre[d].count(sc.substr(1, d - 1) + x); f = 1 + min(n, 6); } }
          else if (X9 == 17) { for (int i = 0; i < d; i++) { string t = sc.substr(0, i) + sc.substr(i + 1); f |= pre[d].count(t) << i; } }
          else if (X9 == 18) { int a = d >= 1 ? (int)pre[d].count(sc.substr(1)) : 2; int e = 0; for (int i = 0; i < d; i++) for (char x = 'a'; x <= 'z'; x++) if (x != sc[i]) { string t = sc; t[i] = x; e += seen.count(t); } f = a * 4 + min(e, 3); }
          dec.ex[9] = f; dec.vc[9] = 1;
          D.push_back(dec); if (b) { nx.push_back(sc); seen.insert(sc); k++; q = c; }
        } }
      PL = nx; }
    N_DEC = (int)D.size();
}

static int realpos[10] = {0,1,2,3,4,5,6,7,8,9};
static void init_posord() {
    if (!POSL) return;
    const char* o = getenv("POSORD"); string so = o ? o : "0,5,6,7,8"; stringstream ss(so); string t; int r = 0;
    while (getline(ss, t, ',')) realpos[atoi(t.c_str())] = r++;
    for (int p = 1; p <= 4; p++) realpos[p] = r++;
}
static inline int realcode(int c) { if (!POSL) return c; int o = 0; for (int e = 0; e < 10; e++) { o += (c / POW3[e]) % 3 * POW3[realpos[e]]; } return o; }
static bool valid_code(int c0) {
    int c = realcode(c0); if (POSL && (c0 / POW3[9]) % 3) return false;
    if (c <= 0 || c >= 19683 * 2 || bad_char(c)) return false;
    if ((c0 / 2187) % 3 == 2) return false;   // k class is constant (redundant)
    { static int nod = getenv("NODIG") ? atoi(getenv("NODIG")) : -1; if (nod >= 0 && (c0 / POW3[nod]) % 3) return false; }
    if (c >= 55296 && c < 57344) return false;
    return true;
}

// Counts (n0, n1) seen before each decision for one context column
struct Cnt { vector<uint32_t> n0, n1; vector<float> f0, f1; };
static double DEC0 = getenv("DEC0") ? atof(getenv("DEC0")) : 1, DEC1 = getenv("DEC1") ? atof(getenv("DEC1")) : 1; static bool DECF = getenv("DEC0") || getenv("DEC1");
static shared_ptr<Cnt> build_cnt(int code) {
    int dig[10], tmp = code;
    for (int i = 0; i < 10; i++) { dig[i] = tmp % 3; tmp /= 3; }
    auto C = make_shared<Cnt>(); C->n0.resize(N_DEC); C->n1.resize(N_DEC);
    uint32_t cap = 1 << 16; vector<uint64_t> keys(cap, UINT64_MAX); vector<uint32_t> c0(cap), c1(cap);
    uint32_t mask = cap - 1; int sz = 0, shift = 64 - 16;
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; uint64_t k = 0;
        for (int j = 0; j < 10; j++) {
            uint64_t v = dig[j] == 1 ? d.ex[j] : (dig[j] == 2 ? d.vc[j] : 0);
            k = (k << 5) | v;
        }
        if (POSL) k |= (uint64_t)d.depth << 52;
        k |= (uint64_t)d.kind << 55;
        if (sz * 2 >= (int)cap) {
            uint32_t nc = cap * 2, nm = nc - 1; int nsh = shift - 1;
            vector<uint64_t> nk(nc, UINT64_MAX); vector<uint32_t> n0(nc), n1(nc);
            for (uint32_t a = 0; a < cap; a++) if (keys[a] != UINT64_MAX) {
                uint32_t p = (uint32_t)((keys[a] * 11400714819323198485ULL) >> nsh);
                while (nk[p] != UINT64_MAX) p = (p + 1) & nm;
                nk[p] = keys[a]; n0[p] = c0[a]; n1[p] = c1[a];
            }
            keys.swap(nk); c0.swap(n0); c1.swap(n1); cap = nc; mask = nm; shift = nsh;
        }
        uint32_t p = (uint32_t)((k * 11400714819323198485ULL) >> shift);
        while (keys[p] != UINT64_MAX && keys[p] != k) p = (p + 1) & mask;
        if (keys[p] == UINT64_MAX) { keys[p] = k; c0[p] = c1[p] = 0; sz++; }
        C->n0[i] = c0[p]; C->n1[i] = c1[p];
        if (ESP && d.kind == 0) {   // letter rows read the counts at node start; updates are deferred to the node's end
            static thread_local vector<pair<uint64_t,int>> pend; pend.push_back({k, d.b});
            if (d.ci == 25) { for (auto& v : pend) { uint32_t q = (uint32_t)((v.first * 11400714819323198485ULL) >> shift);
                    while (keys[q] != v.first) q = (q + 1) & mask; if (v.second) c1[q]++; else c0[q]++; } pend.clear(); }
            continue;
        }
        if (d.b) c1[p]++; else c0[p]++;
    }
    if (DECF) {
        C->f0.resize(N_DEC); C->f1.resize(N_DEC);
        unordered_map<uint64_t, pair<double, double>> mp;
        for (int i = 0; i < N_DEC; i++) {
            const auto& d = D[i]; uint64_t k = 0;
            for (int j = 0; j < 10; j++) { uint64_t v = dig[j] == 1 ? d.ex[j] : (dig[j] == 2 ? d.vc[j] : 0); k = (k << 5) | v; }
            auto& g = mp[k]; C->f0[i] = g.first; C->f1[i] = g.second;
            if (d.b) { g.second++; g.first *= DEC0; } else { g.first++; g.second *= DEC1; }
        }
    }
    return C;
}

// Model parameters
struct MP {
    double eps = 0.02, K = 225, lrc = 3, w0d = 250, a0 = 0.2;
    double a1b = 0.9;
    int imod = 8; double ib = 1;
    // a0 mode: 0 const a0; 1: (j+a0o)/a0d; 2: z/a0d ; 3: a0 * I (prior scaled by I)
    int a0m = 0; double a0o = 0, a0d = 99;
    double lrd = 0;      // lr per weight set depth: /(lrc+j+lrd*d)  (d = depth-4)
    int lrm = 0;         // 0: /(lrc+j); 1: /(lrc) (no j); 2: /(lrc-j) ; 3: /(lrc+z/..)
    int w0m = 0;         // 0: j/w0d ; 1: z/w0d ; 2: (j+1)/w0d
};
static double IBASE = getenv("IBASE") ? atof(getenv("IBASE")) : 2.0;
static inline double I_of(const MP& m, int z) { return pow(IBASE, m.ib - (z % m.imod)); }
static inline double A1_of(const MP& m, int z) { return pow(m.a1b, z) * m.K; }
static inline double A0_of(const MP& m, int j, int z) {
    switch (m.a0m) { case 1: return (j + m.a0o) / m.a0d; case 2: return z / m.a0d; case 3: return m.a0 * I_of(m, z); default: return m.a0; }
}

// ly arrays cache keyed by (code, z, a0, K)
struct LyKey { int code, z; double a0, K, ib, a1b; int imod;
    bool operator==(const LyKey& o) const { return code == o.code && z == o.z && a0 == o.a0 && K == o.K && ib == o.ib && a1b == o.a1b && imod == o.imod; } };
struct LyHash { size_t operator()(const LyKey& k) const { uint64_t a; memcpy(&a, &k.a0, 8); uint64_t b; memcpy(&b, &k.K, 8);
    return (size_t)k.code * 1000003u ^ (size_t)k.z * 7919u ^ a * 31 ^ b * 131 ^ (uint64_t)k.imod * 17; } };

struct Cache {
    mutex mtx;
    unordered_map<int, shared_ptr<Cnt>> cnt; list<int> cnt_lru; size_t cnt_max = 120;
    unordered_map<LyKey, shared_ptr<vector<float>>, LyHash> ly; size_t ly_max = 400; list<LyKey> ly_lru;
    shared_ptr<Cnt> get_cnt(int code) {
        { lock_guard<mutex> g(mtx); auto it = cnt.find(code); if (it != cnt.end()) return it->second; }
        auto c = build_cnt(code);
        lock_guard<mutex> g(mtx);
        auto it = cnt.find(code); if (it != cnt.end()) return it->second;
        cnt[code] = c; cnt_lru.push_back(code);
        while (cnt.size() > cnt_max) { cnt.erase(cnt_lru.front()); cnt_lru.pop_front(); }
        return c;
    }
    shared_ptr<vector<float>> get_ly(int code, int z, double a0, const MP& m, bool store = true) {
        LyKey key{code, z, a0, m.K, m.ib, m.a1b, m.imod};
        { lock_guard<mutex> g(mtx); auto it = ly.find(key); if (it != ly.end()) return it->second; }
        auto C = get_cnt(code);
        auto v = make_shared<vector<float>>(N_DEC);
        double I = I_of(m, z), a1 = A1_of(m, z);
        // small LUTs
        static thread_local vector<double> l0, l1; l0.assign(4096, -1e300); l1.assign(4096, -1e300);
        for (int i = 0; i < N_DEC; i++) {
            if (DECF) { (*v)[i] = (float)(log(C->f0[i] * I + a0) - log(C->f1[i] + a1)); continue; }
            uint32_t a = C->n0[i], b = C->n1[i];
            double x = a < 4096 ? (l0[a] == -1e300 ? (l0[a] = log(a * I + a0)) : l0[a]) : log(a * I + a0);
            double y = b < 4096 ? (l1[b] == -1e300 ? (l1[b] = log(b + a1)) : l1[b]) : log(b + a1);
            static double LYG = getenv("LYG") ? atof(getenv("LYG")) : 1;
            double l = x - y; if (LYG != 1) l = l < 0 ? -pow(-l, LYG) : pow(l, LYG);
            (*v)[i] = (float)l;
        }
        if (!store) return v;
        lock_guard<mutex> g(mtx);
        auto it = ly.find(key); if (it != ly.end()) return it->second;
        ly[key] = v; ly_lru.push_back(key);
        while (ly.size() > ly_max) { ly.erase(ly_lru.front()); ly_lru.pop_front(); }
        return v;
    }
};
static Cache CACHE;

struct State {
    vector<int> codes, Z; MP m;
    int tp() const { int b = (int)Z.size(); for (int c : codes) b += utf8_len(realcode(c)); return b; }
};

static thread_local const vector<int>* ZCUR = nullptr; static double WMUL[64], LMUL[64]; static struct InitMul { InitMul() { for (int j = 0; j < 64; j++) WMUL[j] = LMUL[j] = 1; } } init_mul_; static thread_local const vector<int>* CCUR = nullptr;
// Fast float eval. lys[j] = ly array of context j

// Generalized summed weight sets. SETS env: comma list of key:rate:init (init as multiple of j/w0d).
// keys: E=(!k,d) c d k q g(global) Ec(E,c) n(!k) cn(c,!k) v(vowel class of c) cd(c,d)
struct SetSpec { int key; double rate, init; };
static vector<SetSpec> SETSV; static bool SETS_ON = false;
static void parse_sets() {
    const char* e = getenv("SETS"); if (!e) return; SETS_ON = true;
    string s = e; stringstream ss(s); string tok;
    while (getline(ss, tok, ',')) {
        auto a = tok.find(':'), b = tok.find(':', a + 1);
        string k = tok.substr(0, a); double r = atof(tok.substr(a + 1, b - a - 1).c_str()), in = atof(tok.substr(b + 1).c_str());
        int key = k == "Ee1" ? 11 : k == "e1" ? 12 : k == "E" ? 0 : k == "c" ? 1 : k == "d" ? 2 : k == "k" ? 3 : k == "q" ? 4 : k == "g" ? 5 : k == "Ec" ? 6 : k == "n" ? 7 : k == "cn" ? 8 : k == "v" ? 9 : k == "cd" ? 10 : k == "qc" ? 13 : k == "pc" ? 15 : k == "p" ? 16 : k == "ck" ? 17 : k == "dq" ? 14 : -1;
        if (key < 0) { fprintf(stderr, "bad key %s\n", k.c_str()); exit(1); }
        SETSV.push_back({key, r, in});
    }
}
static inline int set_key(const Dec& d, int key) {
    switch (key) { case 0: return d.depth * 2 + d.k0; case 1: return d.ci; case 2: return d.depth; case 3: return min((int)d.ex[7], 26);
        case 4: return d.ex[5]; case 5: return 0; case 6: return (d.depth * 2 + d.k0) * 26 + d.ci; case 7: return d.k0; case 8: return d.ci * 2 + d.k0; case 9: return d.ci < 6; case 10: return d.ci * 5 + d.depth; case 13: return d.ci * 27 + d.ex[5]; case 15: return d.ci * 27 + d.ex[4]; case 16: return d.ex[4]; case 17: return d.ci * 4 + min((int)d.ex[7], 3); case 14: return d.depth * 27 + d.ex[5]; }
    return 0;
}
static double eval_sets(const vector<const float*>& L, const MP& m) {
    int n = (int)L.size(), ns = (int)SETSV.size();
    vector<vector<double>> W(ns, vector<double>(800 * 64));
    for (int a = 0; a < ns; a++) for (int s = 0; s < 800; s++) for (int j = 0; j < n; j++) W[a][s * 64 + j] = j / m.w0d * SETSV[a].init;
    double il[64]; for (int j = 0; j < n; j++) il[j] = 1.0 / (m.lrc + j);
    const double e = m.eps, e2 = e * e / 2, e3 = e * e * e / 6, e4 = e2 * e2 / 6, e5 = e4 * e / 5;
    double nats = 0, ly[64], *w[8];
    for (int i = 0; i < N_DEC; i++) {
        const Dec& d = D[i];
        double* wp[8][64];
        for (int a = 0; a < ns; a++) { int kk = SETSV[a].key;
            if (kk == 11 || kk == 12) for (int j = 0; j < n; j++) { int dg = (*CCUR)[j] % 3; int v = dg == 1 ? d.ci : dg == 2 ? 26 + (d.ci < 6) : 28; if (kk == 11) v = v * 10 + d.depth * 2 + d.k0; wp[a][j] = &W[a][v * 64 + j]; }
            else for (int j = 0; j < n; j++) wp[a][j] = &W[a][set_key(d, kk) * 64 + j]; }
        double lt = 0;
        for (int j = 0; j < n; j++) { ly[j] = L[j][i]; double ww = 0; for (int a = 0; a < ns; a++) ww += *wp[a][j]; lt += ww * ly[j]; }
        static double TEMP = getenv("TEMP") ? atof(getenv("TEMP")) : 0; static thread_local double ac[32]; if (i == 0) for (int a = 0; a < 32; a++) ac[a] = 1;
        double lt0 = lt; if (TEMP) lt *= ac[d.ci];
        static double CB = getenv("CB") ? atof(getenv("CB")) : 0; static int CBK = getenv("CBK") ? atoi(getenv("CBK")) : 0; static thread_local double cb[1024]; if (i == 0) for (int a = 0; a < 1024; a++) cb[a] = 0;
        int cbk = CBK == 0 ? d.ci : CBK == 1 ? d.ci * 10 + d.depth * 2 + d.k0 : d.ci * 27 + d.ex[5];
        if (CB) lt += cb[cbk];
        double p = 1.0 / (1.0 + exp(lt)), er;
        if (d.b) { nats -= log(p); er = 1 - p; } else { nats -= log1p(-p); er = -p; }
        if (TEMP) ac[d.ci] -= TEMP * er * lt0;
        if (CB) cb[cbk] -= CB * er;
        { static double GP = getenv("GP") ? atof(getenv("GP")) : 1; if (GP != 1) er = er < 0 ? -pow(-er, GP) : pow(er, GP); }
        for (int j = 0; j < n; j++) {
            double x = ly[j]; double g = er * x * (e + x * (e2 + x * (e3 + x * (e4 + x * e5)))) * il[j];
            for (int a = 0; a < ns; a++) *wp[a][j] -= g * SETSV[a].rate;
        }
    }
    return nats * INV_LN2 * INV_LOG2_144;
}
static double ESP_CNT = 0, ESP_LET = 0;
static double eval_esp(const vector<const float*>& L, const MP& m) {
    static int LUP = getenv("LUP") ? atoi(getenv("LUP")) : 2; static double CLR = getenv("CLR") ? atof(getenv("CLR")) : 1, LLR = getenv("LLR") ? atof(getenv("LLR")) : 1;
    int n = (int)L.size();
    vector<double> Wv(64 * 64); double (*W)[64] = (double (*)[64])Wv.data();
    for (int a = 0; a < 64; a++) for (int j = 0; j < n; j++) W[a][j] = (m.w0m == 2 ? j + 1 : j) / m.w0d;
    double il[64]; for (int j = 0; j < n; j++) il[j] = 1.0 / (m.lrc + j);
    const double e = m.eps, e2 = e * e / 2, e3 = e * e * e / 6, e4 = e2 * e2 / 6, e5 = e4 * e / 5;
    auto G = [&](double x) { return x * (e + x * (e2 + x * (e3 + x * (e4 + x * e5)))); };
    double nc = 0, nl = 0; double p[26], Zs[27][28], F[27][28], er[26];
    for (const NodeI& nd : NODES) {
        int i0 = nd.start;
        for (int i = i0; i < i0 + nd.ncnt; i++) {
            const Dec& d = D[i]; double* w = W[d.sk]; double lt = 0;
            for (int j = 0; j < n; j++) lt += w[j] * L[j][i];
            double pp = 1.0 / (1.0 + exp(lt)), ee;
            if (d.b) { nc -= log(pp); ee = 1 - pp; } else { nc -= log1p(-pp); ee = -pp; }
            for (int j = 0; j < n; j++) w[j] -= ee * G(L[j][i]) * il[j] * CLR;
        }
        int b0 = i0 + nd.ncnt, N = nd.n; double* w = W[D[b0].sk];
        for (int c = 0; c < 26; c++) { double lt = 0; for (int j = 0; j < n; j++) lt += w[j] * L[j][b0 + c]; lt = max(-60.0, min(60.0, lt)); p[c] = 1.0 / (1.0 + exp(lt)); }
        for (int r = 0; r <= 27; r++) Zs[26][r] = r == 0;
        for (int c = 25; c >= 0; c--) { Zs[c][0] = (1 - p[c]) * Zs[c + 1][0]; for (int r = 1; r <= 27; r++) Zs[c][r] = (1 - p[c]) * Zs[c + 1][r] + p[c] * Zs[c + 1][r - 1]; }
        int r = N;
        for (int c = 0; c < 26; c++) {
            int b = D[b0 + c].b; double pc = -1;
            if (r > 0 && r < 26 - c) { pc = p[c] * Zs[c + 1][r - 1] / Zs[c][r]; pc = min(1 - 1e-12, max(1e-12, pc)); nl -= b ? log(pc) : log1p(-pc); }
            er[c] = LUP == 0 ? b - p[c] : LUP == 1 ? (pc < 0 ? 0 : b - pc) : 0; r -= b;
        }
        if (LUP == 2) {
            for (int r2 = 0; r2 <= 27; r2++) F[0][r2] = r2 == 0;
            for (int c = 0; c < 26; c++) { F[c + 1][0] = (1 - p[c]) * F[c][0]; for (int r2 = 1; r2 <= 27; r2++) F[c + 1][r2] = (1 - p[c]) * F[c][r2] + p[c] * F[c][r2 - 1]; }
            for (int c = 0; c < 26; c++) { double s2 = 0; for (int a = 0; a < N; a++) s2 += F[c][a] * Zs[c + 1][N - 1 - a]; er[c] = D[b0 + c].b - p[c] * s2 / Zs[0][N]; }
        }
        for (int c = 0; c < 26; c++) if (er[c] != 0) for (int j = 0; j < n; j++) w[j] -= er[c] * G(L[j][b0 + c]) * il[j] * LLR;
    }
    ESP_CNT = nc * INV_LN2 * INV_LOG2_144; ESP_LET = nl * INV_LN2 * INV_LOG2_144;
    return ESP_CNT + ESP_LET;
}
static double eval_ly(const vector<const float*>& L, const MP& m) {
    if (ESP) return eval_esp(L, m);
    if (SETS_ON) return eval_sets(L, m);

    int n = (int)L.size();
    double w0[64], ilr[64];
    for (int j = 0; j < n; j++) {
        w0[j] = WMUL[j] * (m.w0m == 1 ? (*ZCUR)[j] / m.w0d : m.w0m == 3 ? j / (double)(*ZCUR)[j] * m.w0d / 250 : m.w0m == 2 ? (j + 1) / m.w0d : j / m.w0d);
        ilr[j] = LMUL[j] * (m.lrm == 1 ? 1.0 / m.lrc : m.lrm == 2 ? 1.0 / (m.lrc - j) : 1.0 / (m.lrc + j));
    }
    int NS = ESEL == 0 ? 10 : 270; vector<double> Wv(NS * 64); double (*W)[64] = (double (*)[64])Wv.data(); vector<double> W2v(MIX2 ? 720 * 64 : 1, 0.0); double (*W2)[64] = (double (*)[64])W2v.data(); for (int s = 0; s < NS; s++) for (int j = 0; j < n; j++) W[s][j] = w0[j] * MIX1I; if (MIX2) for (int s = 0; s < 720; s++) for (int j = 0; j < n; j++) W2[s][j] = (MIX2MASK >> j & 1) ? w0[j] * MIX2I : 0;
    double ilrd[5][64];
    for (int s = 0; s < 5; s++) for (int j = 0; j < n; j++) {
        int dd = s - 4;
        double den = m.lrm == 1 ? m.lrc : m.lrm == 2 ? m.lrc - j : m.lrc + j;
        ilrd[s][j] = LMUL[j] / (den + m.lrd * dd);
    }
    const double e = m.eps, e2 = e * e / 2, e3 = e * e * e / 6, e4 = e2 * e2 / 6, e5 = e4 * e / 5;
    double nats = 0;
    double ly[64];
    for (int i = 0; i < N_DEC; i++) {
        const Dec& d = D[i]; double* w = W[d.sk];
        double lt = 0;
        double* w2 = MIX2 ? W2[d.sk2] : nullptr;
        if (MIX2) for (int j = 0; j < n; j++) { ly[j] = L[j][i]; lt += (w[j] + w2[j]) * ly[j]; }
        else
        for (int j = 0; j < n; j++) { ly[j] = L[j][i]; lt += w[j] * ly[j]; }
        static double BIAS = getenv("BIAS") ? atof(getenv("BIAS")) : 0;
        static thread_local double wb[300]; if (i == 0) for (int a = 0; a < 300; a++) wb[a] = 0;
        if (BIAS) lt += wb[d.sk];
        double p = 1.0 / (1.0 + exp(lt));
        double er;
        if (d.b) { nats -= log(p); er = 1 - p; } else { nats -= log1p(-p); er = -p; }
        if (BIAS) wb[d.sk] -= er * BIAS;
        const double* il = ilrd[d.depth];
        static double LRN = getenv("LRN") ? atof(getenv("LRN")) : 0, LRP = getenv("LRP") ? atof(getenv("LRP")) : 1;
        double sc = 1; if (LRN) { static thread_local vector<double> cntv; if (i == 0) cntv.assign(300, 0); sc = pow(1 + cntv[d.sk]++ / LRN, -LRP); }
        for (int j = 0; j < n; j++) {
            double x = ly[j];
            double g = x * (e + x * (e2 + x * (e3 + x * (e4 + x * e5))));
            w[j] -= er * g * il[j] * sc * MIX1R;
            if (MIX2 && (MIX2MASK >> j & 1)) w2[j] -= er * g * il[j] * MIX2R;
        }
    }
    return nats * INV_LN2 * INV_LOG2_144;
}

static vector<shared_ptr<vector<float>>> get_lys(const State& s, bool store = true) {
    vector<shared_ptr<vector<float>>> v;
    for (size_t j = 0; j < s.codes.size(); j++) v.push_back(CACHE.get_ly(s.codes[j], s.Z[j], A0_of(s.m, (int)j, s.Z[j]), s.m, store));
    return v;
}
static double eval_state(const State& s, bool store = true) {
    auto v = get_lys(s, store);
    vector<const float*> L; for (auto& p : v) L.push_back(p->data());
    ZCUR = &s.Z; CCUR = &s.codes;
    return eval_ly(L, s.m);
}

// Exact double replica (JS order of operations) for checking
static double eval_exact(const State& s) {
    int n = (int)s.codes.size(); const MP& m = s.m;
    vector<shared_ptr<Cnt>> C; for (int c : s.codes) C.push_back(CACHE.get_cnt(c));
    static thread_local double W[270][64]; bool init[270] = {}; static thread_local double W2[720][64]; for (int a = 0; a < 720; a++) for (int b = 0; b < 64; b++) W2[a][b] = 0;
    double nats = 0, r[64];
    for (int i = 0; i < N_DEC; i++) {
        const Dec& d = D[i]; double* w = W[d.sk];
        if (!init[d.sk]) { init[d.sk] = true; for (int j = 0; j < n; j++) w[j] = (m.w0m == 2 ? j + 1 : j) / m.w0d; }
        double t = 1;
        for (int j = 0; j < n; j++) {
            int z = s.Z[j];
            r[j] = (C[j]->n0[i] * I_of(m, z) + A0_of(m, j, z)) / (C[j]->n1[i] + A1_of(m, z));
            t *= pow(r[j], MIX2 ? w[j] + W2[d.sk2][j] : w[j]);
        }
        t += 1; double p = 1 / t;
        nats -= log(d.b ? p : 1 - p);
        for (int j = 0; j < n; j++) {
            double den = (m.lrm == 1 ? m.lrc : m.lrm == 2 ? m.lrc - j : m.lrc + j) + m.lrd * (d.depth - 4);
            double v = (d.b - 1 / t) * (pow(r[j], m.eps) - 1) / den; w[j] -= v; if (MIX2) W2[d.sk2][j] -= v * MIX2R;
        }
    }
    return nats * INV_LN2 * INV_LOG2_144;
}

static void run_par(int njobs, const function<void(int)>& fn) {
    atomic<int> nxt(0); vector<thread> ts;
    for (int t = 0; t < NTH; t++) ts.emplace_back([&] { for (;;) { int i = nxt.fetch_add(1); if (i >= njobs) break; fn(i); } });
    for (auto& t : ts) t.join();
}

// --- JSON-ish IO ---
static vector<double> parse_arr(const string& s, const string& key) {
    vector<double> out; auto p = s.find("\"" + key + "\""); if (p == string::npos) return out;
    p = s.find('[', p) + 1; auto q = s.find(']', p);
    stringstream ss(s.substr(p, q - p)); string tok;
    while (getline(ss, tok, ',')) if (tok.find_first_of("0123456789") != string::npos) out.push_back(stod(tok));
    return out;
}
static double parse_num(const string& s, const string& key, double def) {
    auto p = s.find("\"" + key + "\""); if (p == string::npos) return def;
    p = s.find(':', p) + 1; while (s[p] == ' ' || s[p] == '"') p++; return stod(s.substr(p));
}
static string parse_str(const string& s, const string& key, const string& def = "") {
    auto p = s.find("\"" + key + "\""); if (p == string::npos) return def;
    p = s.find(':', p) + 1; p = s.find('"', p) + 1; return s.substr(p, s.find('"', p) - p);
}
static string read_file(const string& path) { ifstream f(path); return string((istreambuf_iterator<char>(f)), istreambuf_iterator<char>()); }

static State load_state(const string& path, string& Y) {
    string js = read_file(path);
    // allow a JSON array (wins file): take the first object
    State s;
    for (double c : parse_arr(js, "codes")) s.codes.push_back((int)c);
    for (double z : parse_arr(js, "Z")) s.Z.push_back((int)z);
    Y = parse_str(js, "Y", "uioeaywsfhdrntbclmpgkjzvxq");
    s.m.K = parse_num(js, "a1c", 225); s.m.lrc = parse_num(js, "lr", 3); s.m.w0d = parse_num(js, "w0d", 250);
    s.m.a0 = parse_num(js, "a0", 0.2); s.m.eps = parse_num(js, "eps", 0.02);
    s.m.a0m = (int)parse_num(js, "a0m", 0); s.m.a0o = parse_num(js, "a0o", 0); s.m.a0d = parse_num(js, "a0d", 99);
    s.m.lrd = parse_num(js, "lrd", 0); s.m.lrm = (int)parse_num(js, "lrm", 0); s.m.w0m = (int)parse_num(js, "w0m", 0);
    s.m.imod = (int)parse_num(js, "imod", 8); s.m.ib = parse_num(js, "ib", 1); s.m.a1b = parse_num(js, "a1b", 0.9);
    return s;
}
static void save_state(const string& path, const State& s, double data) {
    string tmp = path + ".tmp";
    FILE* f = fopen(tmp.c_str(), "w");
    fprintf(f, "{\"data\":%.4f,\"tp\":%d,\"obj\":%.4f,\"Y\":\"%s\",\"a1c\":%g,\"lr\":%g,\"w0d\":%g,\"a0\":%g,\"eps\":%g,\"a0m\":%d,\"a0o\":%g,\"a0d\":%g,\"lrd\":%g,\"lrm\":%d,\"w0m\":%d,\"imod\":%d,\"ib\":%g,\"a1b\":%g,\n\"codes\":[",
            data, s.tp(), data + s.tp(), Ycur.c_str(), s.m.K, s.m.lrc, s.m.w0d, s.m.a0, s.m.eps, s.m.a0m, s.m.a0o, s.m.a0d, s.m.lrd, s.m.lrm, s.m.w0m, s.m.imod, s.m.ib, s.m.a1b);
    for (size_t i = 0; i < s.codes.size(); i++) fprintf(f, "%s%d", i ? "," : "", s.codes[i]);
    fprintf(f, "],\n\"Z\":[");
    for (size_t i = 0; i < s.Z.size(); i++) fprintf(f, "%s%d", i ? "," : "", s.Z[i]);
    fprintf(f, "]}\n");
    fclose(f);
    rename(tmp.c_str(), path.c_str());
}
