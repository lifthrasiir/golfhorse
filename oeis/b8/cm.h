// Faithful C++ replica of the `w=[...x,...z]` decoder model in entry.tmpl.js.
// Keys are hashed from the exact JS key strings (so collisions/aliasing match JS),
// counts follow `6-~(n*.8)` / `*=.92` with NaN semantics, weights init `ini`, lr `/lr`.
// fast=true uses exp(sum log) instead of the sequential pow chain (ulp-level differences only).
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <memory>
using namespace std;

static inline bool is_word(char c) {
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}
static inline bool is_dig(char c) { return c >= '0' && c <= '9'; }
static inline char cls_char(char c) { return is_dig(c) ? '0' : is_word(c) ? '1' : c; }
static inline uint64_t fnv(const char* s, size_t n, uint64_t h = 14695981039346656037ULL) {
    for (size_t i = 0; i < n; i++) { h ^= (uint8_t)s[i]; h *= 1099511628211ULL; }
    return h;
}
static inline uint64_t fnvs(const string& s, uint64_t h = 14695981039346656037ULL) { return fnv(s.data(), s.size(), h); }
static inline uint64_t mix(uint64_t h) { h ^= h >> 33; h *= 0xff51afd7ed558ccdULL; h ^= h >> 33; h *= 0xc4ceb9fe1a85ec53ULL; h ^= h >> 33; return h; }
static inline int bnot(double x) { // JS ~x for finite/NaN doubles in our range
    if (std::isnan(x)) return -1;
    return ~(int32_t)(int64_t)x;
}

struct Cfg {
    vector<string> ctx = {"e","s1","s2","s3","s5","num","A4","A8","A1","A1D","D","word","Aline"};
    double alpha = 0.1, lr = 65, ini = 0.01, wa = 6, wm = 0.8, lm = 0.92, dec = 1;   // dec: R*=dec per weight set in the update
    bool fast = true;
    bool zw = true;   // include z (context-only) weight sets
    bool xw = true;   // include x (context x node) weight sets
    vector<string> wx;  // extra weight-set-only keys (context names; suffix '+o' => keyed with node o)
    int amode = 0;    // 0: A=class(\d->0,\w->1)  1: A=s.replace(/\d/g,0)
};

static void setkv(Cfg& c, const string& kv) {
    auto e = kv.find('='); string k = kv.substr(0, e), v = kv.substr(e + 1);
    auto lst = [&](vector<string>& L) { L.clear(); size_t s = 0; while (s <= v.size()) { size_t q = v.find(',', s); if (q == string::npos) q = v.size(); if (q > s) L.push_back(v.substr(s, q - s)); s = q + 1; } };
    if (k == "ctx") lst(c.ctx); else if (k == "wx") lst(c.wx);
    else if (k == "lr") c.lr = stod(v); else if (k == "alpha") c.alpha = stod(v); else if (k == "ini") c.ini = stod(v);
    else if (k == "wa") c.wa = stod(v); else if (k == "dec") c.dec = stod(v); else if (k == "wm") c.wm = stod(v); else if (k == "lm") c.lm = stod(v);
    else if (k == "amode") c.amode = stoi(v); else if (k == "exact") c.fast = v != "1";
    else if (k == "zw") c.zw = v == "1"; else if (k == "xw") c.xw = v == "1";
    else { fprintf(stderr, "bad key %s\n", k.c_str()); exit(1); }
}

struct Tab { // open addressing: key -> slot index
    vector<uint64_t> keys; vector<uint32_t> val; uint64_t mask; uint32_t n = 0;
    explicit Tab(int lg = 20) { keys.assign(1ull << lg, 0); val.assign(1ull << lg, 0); mask = (1ull << lg) - 1; }
    void clear() { std::fill(keys.begin(), keys.end(), 0); n = 0; }
    // returns slot id and whether new
    inline uint32_t get(uint64_t k, bool& isnew) {
        if (!k) k = 1;
        uint64_t i = mix(k) & mask;
        while (keys[i] && keys[i] != k) i = (i + 1) & mask;
        if (!keys[i]) { keys[i] = k; val[i] = n++; isnew = true; } else isnew = false;
        return val[i];
    }
};

static int g_aline = 0; // 1: A is the class string of the current line only
struct Model {
    Cfg cfg;
    unique_ptr<Tab> ct, wt;
    vector<double> c0, c1, W;
    Model() : ct(new Tab(20)), wt(new Tab(20)) {}
    int D = 0; bool De = true; size_t ls = 0; double tot = 0;
    struct Snap { Tab ct, wt; vector<double> c0, c1, W; int D; bool De; size_t ls; double tot; size_t pos; };
    Snap snap(size_t pos) const { return Snap{*ct, *wt, c0, c1, W, D, De, ls, tot, pos}; }
    void load(const Snap& s) { *ct = s.ct; *wt = s.wt; c0 = s.c0; c1 = s.c1; W = s.W; D = s.D; De = s.De; ls = s.ls; tot = s.tot; }

    // context string for context name `c` at position pos
    static string ctxstr(const string& name, const string& s, const string& A, const string& B0, size_t pos, int D, bool De, size_t ls) {
        auto tail = [&](const string& S, size_t k) { size_t l = min(k, pos); if (g_aline && &S == &A) l = min(l, pos - ls); return S.substr(pos - l, l); };
        auto Ds = [&]() { return De ? string() : to_string(D); };
        if (name == "e") return "";
        if (name == "lsb") return pos ? string(1, (char)(48 + (s[pos - 1] & 1))) : string("u");
        if (name[0] == 's' && name.size() == 2 && isdigit(name[1])) return tail(s, name[1] - '0');
        if (name[0] == 'A' && name.size() == 2 && isdigit(name[1])) return tail(A, name[1] - '0');
        if (name[0] == 'B' && name.size() == 2 && isdigit(name[1])) return tail(B0, name[1] - '0');
        if (name.size() == 3 && name[2] == 'D' && isdigit(name[1])) { // A1D, A4D, s1D, s2D
            const string& S = name[0] == 'A' ? A : s; return tail(S, name[1] - '0') + Ds();
        }
        if (name == "D") return Ds();
        if (name == "num") { // A.match(/0*.?.?0*$/)
            int i = (int)pos;
            while (i > 0 && A[i - 1] == '0') i--;
            if (i > 0 && A[i - 1] != '\n') i--;
            if (i > 0 && A[i - 1] != '\n') i--;   // .?.? : any non-newline chars
            while (i > 0 && A[i - 1] == '0') i--;
            return A.substr(i, pos - i);
        }
        if (name == "word") { int i = (int)pos; while (i > 0 && is_word(s[i - 1])) i--; return s.substr(i, pos - i); }
        if (name == "Aline") return A.substr(ls, pos - ls);
        if (name == "sline") return s.substr(ls, pos - ls);
        if (name == "A1run") { int i = (int)pos; while (i > 0 && A[i - 1] == '1') i--; return A.substr(i, pos - i); }
        if (name == "Bline") return B0.substr(ls, pos - ls);
        if (name == "wordD") { int i = (int)pos; while (i > 0 && is_word(s[i - 1])) i--; return s.substr(i, pos - i) + Ds(); }
        fprintf(stderr, "unknown ctx %s\n", name.c_str()); exit(1);
    }

    // Returns ideal size in bits. If bits/Q non-null, records the trace.
    // from>0: continue from a loaded Snap at position `from`. snaps: record a Snap every `step` chars.
    double run(const string& P, vector<uint8_t>* bits = nullptr, vector<double>* Q = nullptr, vector<double>* perchar = nullptr,
               size_t from = 0, vector<Snap>* snaps = nullptr, size_t step = 0) {
        if (!from) { ct->clear(); wt->clear(); c0.clear(); c1.clear(); W.clear(); D = 0; De = true; ls = 0; tot = 0; }
        const int nc = cfg.ctx.size();
        const size_t N = P.size();
        string A(N, 0), B0(N, 0);
        for (size_t i = 0; i < N; i++) { A[i] = cls_char(P[i]); B0[i] = is_dig(P[i]) ? '0' : P[i]; }
        if (cfg.amode == 1) A = B0;
        g_aline = cfg.amode == 2;
        double LG[256], PA[256];
        for (int i = 1; i < 256; i++) { LG[i] = log((double)i); PA[i] = pow((double)i, cfg.alpha); }
        // weight sets: x[0..nc) then z[0..nc)
        vector<int> wsets;
        if (cfg.xw) for (int j = 0; j < nc; j++) wsets.push_back(j);
        if (cfg.zw) for (int j = 0; j < nc; j++) wsets.push_back(nc + j);
        for (size_t k = 0; k < cfg.wx.size(); k++) wsets.push_back(2 * nc + k);
        const int nw = wsets.size();
        vector<uint64_t> wxh(cfg.wx.size()); vector<bool> wxo(cfg.wx.size());
        for (size_t k = 0; k < cfg.wx.size(); k++) wxo[k] = cfg.wx[k].size() > 2 && cfg.wx[k].substr(cfg.wx[k].size() - 2) == "+o";
        if (bits) { bits->clear(); Q->clear(); }
        if (perchar) perchar->assign(N, 0);
        vector<uint64_t> zh(nc), zwk(nc);
        vector<string> zs(nc);
        vector<double*> wp(nw);
        vector<uint32_t> wi(nw);
        vector<uint32_t> ci(nc);
        vector<double> q(nc), lc(nc);
        for (size_t pos = from; pos < N; pos++) {
            if (snaps && pos % step == 0) snaps->push_back(snap(pos));
            for (int j = 0; j < nc; j++) {
                zs[j] = ctxstr(cfg.ctx[j], P, A, B0, pos, D, De, ls);
                string pre = to_string(j) + "," + zs[j] + ",";
                zh[j] = fnvs(pre);                                   // "j,c,"  (+o)
                zwk[j] = fnvs(to_string(nc + j) + "," + zs[j], 77);  // z weight key "nc+j,c"
            }
            for (size_t k = 0; k < cfg.wx.size(); k++) {
                string nm = wxo[k] ? cfg.wx[k].substr(0, cfg.wx[k].size() - 2) : cfg.wx[k];
                wxh[k] = fnvs(to_string(2 * nc + k) + "," + ctxstr(nm, P, A, B0, pos, D, De, ls) + ",", 99);
            }
            int ch = (uint8_t)P[pos], o = 1;
            // z (and plain extra) weight sets are per char
            for (int k = 0; k < nw; k++) {
                int ws = wsets[k]; bool nw_;
                if (ws < nc) continue;
                if (ws >= 2 * nc && wxo[ws - 2 * nc]) continue;
                uint32_t id = wt->get(ws < 2 * nc ? zwk[ws - nc] : wxh[ws - 2 * nc], nw_);
                if (nw_) W.resize((size_t)(id + 1) * nc, cfg.ini);
                wi[k] = id;
            }
            for (int bit = 6; bit >= 0; bit--) {
                int b = (ch >> bit) & 1;
                char ob[4]; int ol = o >= 100 ? 3 : o >= 10 ? 2 : 1;
                { int v = o; for (int z = ol - 1; z >= 0; z--) { ob[z] = '0' + v % 10; v /= 10; } }
                uint64_t ch_[64];
                for (int j = 0; j < nc; j++) ch_[j] = fnv(ob, ol, zh[j]);
                for (int k = 0; k < nw; k++) {
                    int ws = wsets[k]; bool nw_; uint64_t key;
                    if (ws < nc) key = mix(ch_[ws]) ^ 0x5555;
                    else if (ws >= 2 * nc && wxo[ws - 2 * nc]) key = fnv(ob, ol, wxh[ws - 2 * nc]);
                    else continue;
                    uint32_t id = wt->get(key, nw_);
                    if (nw_) W.resize((size_t)(id + 1) * nc, cfg.ini);
                    wi[k] = id;
                }
                double t = 1, lsum = 0, wsum[64];
                if (cfg.fast) {
                    for (int j = 0; j < nc; j++) wsum[j] = 0;
                    for (int k = 0; k < nw; k++) { const double* w = &W[(size_t)wi[k] * nc]; for (int j = 0; j < nc; j++) wsum[j] += w[j]; }
                }
                for (int j = 0; j < nc; j++) {
                    bool isn;
                    uint32_t id = ct->get(ch_[j], isn);
                    if (isn) { c0.push_back(NAN); c1.push_back(NAN); }
                    ci[j] = id;
                    int na = -bnot(c0[id]), nb = -bnot(c1[id]);
                    if (cfg.fast) {
                        lsum += (LG[na] - LG[nb]) * wsum[j];
                        q[j] = 1 - PA[nb] / PA[na];
                    } else {
                        double c = (double)na / (double)nb;
                        for (int k = 0; k < nw; k++) t *= pow(c, W[(size_t)wi[k] * nc + j]);
                        q[j] = 1 - pow(c, -cfg.alpha);
                    }
                }
                if (cfg.fast) t = exp(lsum);
                t += 1;
                double p = 1 / t;
                double cost = -log2(b ? p : 1 - p);
                tot += cost;
                if (perchar) (*perchar)[pos] += cost;
                if (bits) { bits->push_back(b); Q->push_back(p); }
                double Rj[64];
                for (int j = 0; j < nc; j++) Rj[j] = (b - 1 / t) * q[j] / cfg.lr;
                for (int k = 0; k < nw; k++) { double* w = &W[(size_t)wi[k] * nc]; for (int j = 0; j < nc; j++) w[j] -= Rj[j] *= cfg.dec; }
                for (int j = 0; j < nc; j++) {
                    uint32_t id = ci[j];
                    double& win = b ? c1[id] : c0[id];
                    double& los = b ? c0[id] : c1[id];
                    win = cfg.wa - bnot(win * cfg.wm);
                    los *= cfg.lm;
                }
                o += o + b;
            }
            D -= (o == 169) - (o == 168); De = false;
            if (P[pos] == '\n') ls = pos + 1;
        }
        return tot;
    }
};

// Range-coder lottery: can (bits,Q) be encoded with threshold TH in base B as valid 1/2-byte UTF-8?
// Returns payload bytes or -1.  Mirrors b8/build.js (R0=5, tail "*/00", y=R*Q|1).
static int try_encode(const vector<uint8_t>& bits, const vector<double>& Q, double TH, int B, int R0 = 5, int rx = 0) {
    const int off = B - 127, dmin1 = B - 128;
    vector<int> tail;
    for (char c : string("*/00")) { vector<int> o; for (int h = c + off; h; h = h / B) o.push_back(--h % B); for (int d : o) tail.push_back(d); }
    static thread_local vector<uint8_t> L, V; L.assign(8000, 0); V.assign(8000, 0);
    int D = 0; uint64_t R = R0;
    for (size_t j = 0; j < bits.size(); j++) {
        while ((double)R < TH) { R *= B; L[D++] = 0; }
        uint64_t y = rx ? ((uint64_t)(R * Q[j])) ^ 1ULL : ((uint64_t)(R * Q[j])) | 1ULL;
        if (!y) return -1;
        if (y >= R) return -1;
        if (bits[j]) R = y;
        else {
            uint64_t c = y;
            for (int i = D - 1; c > 0 && i >= 0; i--) { uint64_t s = L[i] + c; L[i] = s % B; c = s / B; }
            if (c > 0) return -1;
            R -= y;
        }
    }
    int TL = min<int>(tail.size(), D);
    for (int tl = TL; tl >= 0; tl--) {
        // V = L + ((tv - L) mod M); need V < L + R and V < B^D
        uint64_t M = 1, tv = 0, lo = 0;
        for (int i = 0; i < tl; i++) { M *= B; tv = tv * B + tail[i]; lo = lo * B + L[D - tl + i]; }
        uint64_t add = tv >= lo ? tv - lo : M - (lo - tv);
        if (add >= R) continue;
        memcpy(V.data(), L.data(), D);
        uint64_t c = add;
        for (int i = D - 1; c > 0 && i >= 0; i--) { uint64_t s = V[i] + c; V[i] = s % B; c = s / B; }
        if (c > 0) continue;
        bool ok = true; int prev = -1, nb = 0;
        for (int k = D - tl - 1; k >= 0;) {
            int x = V[k--], cp;
            if (x >= dmin1) { cp = x - dmin1; nb++; }
            else { if (k < 0) { ok = false; break; } cp = 1 + V[k--] + B * (1 + x) - off; if (cp > 2047) { ok = false; break; } nb += 2; }
            if (prev == -1 && cp == '*') { ok = false; break; }
            if (cp == '*' && prev == '/') { ok = false; break; }
            prev = cp;
        }
        if (ok) return nb;
    }
    return -1;
}
