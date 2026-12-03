#include <iostream>
#include <fstream>
#include <iomanip>
#include <vector>
#include <string>
#include <array>
#include <unordered_map>
#include <unordered_set>
#include <functional>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <algorithm>
#include <thread>
#include <atomic>
using namespace std;

static const string Y_STR = "uioeaywsfhdrntbclmpgkjzvxq";
static const vector<int> BASE_CODES = {
    235, 892, 108, 101, 628, 36, 1348, 1594, 352, 1837,
    2779, 1540, 889, 2581, 109, 568, 1341, 859, 943, 946,
    961, 1864, 2377, 118, 122, 124, 1213, 929, 22, 877
};
static const vector<int> BASE_Z = {
    29, 21, 3, 11, 43, 2, 67, 84, 40, 48,
    48, 98, 66, 67, 86, 101, 68, 69, 75, 124,
    66, 75, 41, 71, 49, 51, 59, 75, 76, 63
};
static const double INV_LOG2_144 = 1.0 / log2(144.0);
static const double INV_LN2 = 1.0 / log(2.0);

struct Dec {
    uint8_t el_ex[8], el_vc[8];
    uint8_t depth, k0, k, ci, b;
    // Candidate 9th-element values
    uint8_t last_idx_c;   // S.lastIndexOf(c) + 1  (0..4)
    uint8_t first_idx_c;  // S.search(c) + 1       (0..4)
    uint8_t s_search_c;   // s.search(c) + 1       (0..4) (left-aligned, no S needed!)
    uint8_t dbl_sc_pos;   // (s+c).search(/(.)\1/) + 1 (0..4)
    uint8_t dbl_Sc_pos;   // right-aligned double pos in S+c (0=none, 1=p0==p1, 2=p1==p2, 3=p2==p3, 4=p3==c)
    uint8_t uniq_sc;      // new Set(s+c).size (1..5)
    uint8_t rep_pair;     // (c==p3)*2 + (p2==p3) (0..3)
    uint8_t rep_combo;    // (last_idx_c)*2 + has_dbl_s (0..9)
    uint8_t sib_or_bit;   // h1_drop3 (n1 > 0)
    uint8_t h1_drop0;     // (*,p1,p2,p3,c) n1 > 0
    uint8_t h1_drop1;     // (p0,*,p2,p3,c) n1 > 0
    uint8_t h1_drop2;     // (p0,p1,*,p3,c) n1 > 0
    uint8_t h1_cnt;       // count of h1_drop0..3 (0..4)
    uint8_t h1_mask;      // 4-bit mask of h1_drop0..3 (0..15)
    uint8_t h1_32;        // 2-bit mask of h1_drop3 & h1_drop2
    uint8_t sib_c_cnt;    // clamped 0..3
};

static vector<string> words;
static unordered_set<string> pre[6];
static int yidx[128];
static vector<Dec> D;
static int N_DEC = 0;

void build_decisions() {
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y_STR[i]] = i;
    D.clear(); D.reserve(310000);

    unordered_set<string> seen_h0, seen_h1, seen_h2, seen_h3;
    unordered_map<string, int> seen_h3_cnt;

    function<void(string)> rec = [&](string s) {
        int k = 0, q = -1, d = (int)s.size();
        string S = string(4 - d, ' ') + s;
        int has_dbl_s = 0;
        for (int i = 1; i < d; i++) if (s[i] == s[i-1]) has_dbl_s = 1;
        int end_dbl_s = (d >= 2 && s[d-1] == s[d-2]);

        for (int ci = 0; ci < 26; ci++) {
            char c = Y_STR[ci];
            string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;

            Dec dec{};
            dec.depth = d; dec.k0 = (k == 0); dec.k = k; dec.ci = ci; dec.b = b;
            dec.el_ex[0] = ci; dec.el_vc[0] = (ci < 6);
            for (int p = 0; p < 4; p++) {
                int sp_idx = p - (4 - d);
                if (sp_idx < 0) { dec.el_ex[1+p] = 26; dec.el_vc[1+p] = 1; }
                else { int ch = (unsigned char)s[sp_idx]; dec.el_ex[1+p] = yidx[ch]; dec.el_vc[1+p] = (yidx[ch] < 6); }
            }
            dec.el_ex[5] = (q < 0 ? 26 : yidx[q]);
            dec.el_vc[5] = (q < 0 ? 1 : (yidx[q] < 6));
            dec.el_ex[6] = d; dec.el_vc[6] = (d < 4);
            dec.el_ex[7] = k; dec.el_vc[7] = 1;

            auto rp = S.rfind(c); dec.last_idx_c = (rp == string::npos) ? 0 : (int)rp + 1;
            auto fp = S.find(c);  dec.first_idx_c = (fp == string::npos) ? 0 : (int)fp + 1;
            auto sp = s.find(c);  dec.s_search_c = (sp == string::npos) ? 0 : (int)sp + 1;

            int dpos = 0;
            for (int i = 0; i < d; i++) if (sc[i] == sc[i+1]) { dpos = i + 1; break; }
            dec.dbl_sc_pos = dpos;

            int rpos = 0;
            string Sc = S + c;
            for (int i = 3; i >= 0; i--) if (Sc[i] != ' ' && Sc[i] == Sc[i+1]) { rpos = i + 1; break; }
            dec.dbl_Sc_pos = rpos;

            uint32_t um = 0; for (char ch : sc) um |= (1u << (ch - 'a'));
            dec.uniq_sc = __builtin_popcount(um);
            dec.rep_pair = ((d > 0 && s.back() == c) ? 2 : 0) + end_dbl_s;
            dec.rep_combo = dec.last_idx_c * 2 + has_dbl_s;

            // Hamming-1 wildcards at same depth (exact right-aligned)
            string k0 = to_string(d) + "_" + S.substr(1) + c;
            string k1 = to_string(d) + S[0] + "_" + S.substr(2) + c;
            string k2 = to_string(d) + S.substr(0,2) + "_" + S[3] + c;
            string k3 = to_string(d) + S.substr(0,3) + "_" + c;
            dec.h1_drop0 = seen_h0.count(k0) > 0;
            dec.h1_drop1 = seen_h1.count(k1) > 0;
            dec.h1_drop2 = seen_h2.count(k2) > 0;
            dec.sib_or_bit = seen_h3.count(k3) > 0;
            dec.sib_c_cnt = seen_h3_cnt.count(k3) ? min(seen_h3_cnt[k3], 3) : 0;
            dec.h1_cnt = dec.h1_drop0 + dec.h1_drop1 + dec.h1_drop2 + dec.sib_or_bit;
            dec.h1_mask = dec.h1_drop0 | (dec.h1_drop1 << 1) | (dec.h1_drop2 << 2) | (dec.sib_or_bit << 3);
            dec.h1_32 = dec.sib_or_bit | (dec.h1_drop2 << 1);

            D.push_back(dec);

            if (b) {
                seen_h0.insert(k0); seen_h1.insert(k1); seen_h2.insert(k2); seen_h3.insert(k3);
                seen_h3_cnt[k3]++;
                if (d < 4) rec(sc);
                k++; q = c;
            }
        }
    };
    rec("");
    N_DEC = (int)D.size();
}

struct Col { vector<int> id; int n = 0; };

Col build_col(int code, const vector<uint8_t>* xvals = nullptr, const vector<uint8_t>* x2vals = nullptr) {
    int dig[8], tmp = code;
    for (int i = 0; i < 8; i++) { dig[i] = tmp % 3; tmp /= 3; }
    Col col; col.id.resize(N_DEC);
    unordered_map<uint64_t, int> mp; mp.reserve(16384);
    for (int i = 0; i < N_DEC; i++) {
        uint64_t h = xvals ? ((*xvals)[i] + 1) : 0;
        if (x2vals) h = h * 17 + ((*x2vals)[i] + 1);
        for (int e = 0; e < 8; e++) {
            uint64_t v = (dig[e] == 0) ? 0 : (dig[e] == 1 ? (D[i].el_ex[e] + 1) : (D[i].el_vc[e] + 1));
            h = h * 37 + v;
        }
        auto it = mp.find(h);
        int id = (it == mp.end()) ? (mp[h] = (int)mp.size()) : it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size();
    return col;
}

static const int MC = 2048;
static double LN0[128][MC], PN0[128][MC], LN1[128][MC], PN1[128][MC], IV[128], A1V[128];

void init_tbl() {
    for (int z = 0; z < 128; z++) {
        IV[z] = pow(2.0, 1.0 - (z % 8));
        A1V[z] = pow(0.9, z) * 225.0;
        for (int c = 0; c < MC; c++) {
            double v0 = c * IV[z] + 0.2; LN0[z][c] = log(v0); PN0[z][c] = pow(v0, -0.1);
            double v1 = c + A1V[z]; LN1[z][c] = log(v1); PN1[z][c] = pow(v1, 0.1);
        }
    }
}

double eval_fast(const vector<const Col*>& cols, const vector<int>& Z, const vector<double>& W0, const vector<double>& LRS) {
    int n = (int)cols.size();
    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j]->n, 0);
    double wts[10][64]; bool init[10] = {};
    double lg[64]; int ix[64];
    double nats = 0.0;
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i];
        int sk = d.depth * 2 + d.k0;
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
        double* w = wts[sk]; double logt = 0.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j]->id[i]; ix[j] = k;
            int n0 = cnt[j][k], n1 = cnt[j][k + 1], zj = Z[j];
            double ly, p0, p1;
            if (n0 < MC) { ly = LN0[zj][n0]; p0 = PN0[zj][n0]; }
            else { double v = n0 * IV[zj] + 0.2; ly = log(v); p0 = pow(v, -0.1); }
            if (n1 < MC) { ly -= LN1[zj][n1]; p1 = PN1[zj][n1]; }
            else { double v = n1 + A1V[zj]; ly -= log(v); p1 = pow(v, 0.1); }
            lg[j] = 1.0 - p0 * p1;
            logt += w[j] * ly;
        }
        double p = 1.0 / (1.0 + exp(logt));
        int b = d.b;
        nats -= log(b ? p : 1.0 - p);
        double er = b - p;
        for (int j = 0; j < n; j++) {
            w[j] -= er * lg[j] * LRS[j];
            cnt[j][ix[j] + b]++;
        }
    }
    return nats * INV_LN2 * INV_LOG2_144;
}

int main() {
    ifstream f("/Users/senokay/Works/git/golfhorse/wordle/wordle.txt");
    string w;
    while (f >> w) { words.push_back(w); for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l)); }
    build_decisions();
    init_tbl();

    vector<Col> base_cols;
    vector<const Col*> cptr;
    vector<double> base_w0, base_lrs;
    for (int j = 0; j < (int)BASE_CODES.size(); j++) {
        base_cols.push_back(build_col(BASE_CODES[j]));
        base_w0.push_back(j / 252.0);
        base_lrs.push_back(1.0 / 62.0);
    }
    for (auto& c : base_cols) cptr.push_back(&c);
    double base = eval_fast(cptr, BASE_Z, base_w0, base_lrs);
    cout << "Baseline: " << fixed << setprecision(3) << base << " B\n\n";

    // Greedy multi-mutation test for a 9th element X!
    // Allows mutating up to 6 existing contexts to include X (each costs +1 B in T, or 0 B if already 3-byte!),
    // AND adding up to 2 new contexts with X (each costs +4 B in T+P), checking Z on mutated/added slots!
    auto eval_9th = [&](const string& name, function<uint8_t(const Dec&)> fn, int code_bytes) {
        vector<uint8_t> xv(N_DEC);
        for (int i = 0; i < N_DEC; i++) xv[i] = fn(D[i]);
        // Prebuild all 30 mutated columns
        vector<Col> mut_cols(30);
        {
            atomic<int> nxt(0); vector<thread> ts;
            for (int t = 0; t < 8; t++) ts.emplace_back([&]{
                while (true) { int j = nxt.fetch_add(1); if (j >= 30) break; mut_cols[j] = build_col(BASE_CODES[j], &xv); }
            });
            for (auto& t : ts) t.join();
        }
        vector<const Col*> cp = cptr;
        vector<int> Z = BASE_Z;
        vector<bool> used(30, false);
        double cur = base;
        int n_mut = 0, t_extra = 0;
        string mut_list;

        for (int step = 0; step < 8; step++) {
            vector<double> sc(30, 1e9);
            vector<int> bz(30, 0);
            atomic<int> nxt(0); vector<thread> ts;
            for (int t = 0; t < 8; t++) ts.emplace_back([&]{
                while (true) {
                    int j = nxt.fetch_add(1); if (j >= 30) break;
                    if (used[j]) continue;
                    auto cp2 = cp; cp2[j] = &mut_cols[j];
                    auto Z2 = Z;
                    // Check current Z and ±8, ±16
                    double bv = eval_fast(cp2, Z2, base_w0, base_lrs); int bestz = Z[j];
                    for (int dz : {-16, -8, 8, 16}) {
                        int nz = Z[j] + dz;
                        if (nz < 1 || nz > 125 || nz == 10 || nz == 13 || nz == 34 || nz == 92) continue;
                        Z2[j] = nz;
                        double v = eval_fast(cp2, Z2, base_w0, base_lrs);
                        if (v < bv) { bv = v; bestz = nz; }
                    }
                    sc[j] = bv; bz[j] = bestz;
                }
            });
            for (auto& t : ts) t.join();
            int best_j = -1; double best_v = cur - 1.2; // must beat ~1 B T-cost
            for (int j = 0; j < 30; j++) if (!used[j] && sc[j] < best_v) { best_v = sc[j]; best_j = j; }
            if (best_j < 0) break;
            used[best_j] = true;
            cp[best_j] = &mut_cols[best_j];
            Z[best_j] = bz[best_j];
            int old_len = BASE_CODES[best_j] < 128 ? 1 : (BASE_CODES[best_j] < 2048 ? 2 : 3);
            t_extra += (3 - old_len);
            n_mut++;
            cur = best_v;
            mut_list += " j" + to_string(best_j);
        }
        double data_delta = cur - base;
        double net = data_delta + t_extra + code_bytes;
        cout << "  " << setw(28) << left << name
             << " | data=" << showpos << setw(6) << setprecision(2) << data_delta << noshowpos
             << " | T+=" << setw(2) << t_extra << " code+=" << setw(2) << code_bytes
             << " | NET=" << showpos << setw(6) << net << noshowpos
             << " B (" << n_mut << " muts:" << mut_list << ")\n" << flush;
    };

    cout << "=== GREEDY MULTI-MUTATION + Z-RETUNE FOR TOP 9TH-ELEMENT CANDIDATES ===\n";
    eval_9th("S.lastIndexOf(c)", [](const Dec& d){ return d.last_idx_c; }, 17);
    eval_9th("S.search(c)", [](const Dec& d){ return d.first_idx_c; }, 13);
    eval_9th("s.search(c) [left]", [](const Dec& d){ return d.s_search_c; }, 12);
    eval_9th("(s+c).search(/(.)\\1/)", [](const Dec& d){ return d.dbl_sc_pos; }, 22);
    eval_9th("dbl_Sc_pos [right]", [](const Dec& d){ return d.dbl_Sc_pos; }, 24);
    eval_9th("rep_pair (c==p3,p2==p3)", [](const Dec& d){ return d.rep_pair; }, 18);
    eval_9th("rep_combo (lastIdx+dbl)", [](const Dec& d){ return d.rep_combo; }, 26);
    eval_9th("new Set(s+c).size", [](const Dec& d){ return d.uniq_sc; }, 18);
    eval_9th("sibOr_bit (h1_drop3)", [](const Dec& d){ return d.sib_or_bit; }, 20);
    eval_9th("h1_drop2 (p0p1*p3c)", [](const Dec& d){ return d.h1_drop2; }, 20);
    eval_9th("h1_drop1 (p0*p2p3c)", [](const Dec& d){ return d.h1_drop1; }, 20);
    eval_9th("h1_drop0 (*p1p2p3c)", [](const Dec& d){ return d.h1_drop0; }, 14);
    eval_9th("h1_cnt (0..4)", [](const Dec& d){ return d.h1_cnt; }, 35);
    eval_9th("h1_mask (0..15)", [](const Dec& d){ return d.h1_mask; }, 35);
    eval_9th("h1_32 (drop3,drop2)", [](const Dec& d){ return d.h1_32; }, 28);
    eval_9th("sib_c_cnt (0..3)", [](const Dec& d){ return d.sib_c_cnt; }, 22);

    // Also test short JS per-j LR formulas with full 2-pass ord + w0d!
    cout << "\n=== SHORT JS PER-J LEARNING RATE FORMULAS ===\n";
    struct LrSpec { string js; int code_d; function<double(int)> fn; };
    vector<LrSpec> lrspecs = {
        {"/(50+j)", +4, [](int j){ return 50.0 + j; }},
        {"/(48+j)", +4, [](int j){ return 48.0 + j; }},
        {"/(9+j)/3", +5, [](int j){ return (9.0 + j) * 3.0; }},
        {"/(8+j)/3", +5, [](int j){ return (8.0 + j) * 3.0; }},
        {"/(9+j)/4", +5, [](int j){ return (9.0 + j) * 4.0; }},
        {"/(j+20)/2", +6, [](int j){ return (j + 20.0) * 2.0; }},
        {"/(j+18)/2", +6, [](int j){ return (j + 18.0) * 2.0; }},
        {"/(j+12)/3", +6, [](int j){ return (j + 12.0) * 3.0; }},
        {"/(j+8)/4", +5, [](int j){ return (j + 8.0) * 4.0; }},
        {"/(j+7)/4", +5, [](int j){ return (j + 7.0) * 4.0; }},
        {"/(j+5)/5", +5, [](int j){ return (j + 5.0) * 5.0; }},
        {"/30/1.04**j", +8, [](int j){ return 30.0 * pow(1.04, j); }},
        {"/(j*j/9+35)", +8, [](int j){ return j*j/9.0 + 35.0; }},
    };
    for (const auto& sp : lrspecs) {
        vector<double> lrs(30);
        for (int j = 0; j < 30; j++) lrs[j] = 1.0 / sp.fn(j);
        double v0 = eval_fast(cptr, BASE_Z, base_w0, lrs);
        // 1 pass ord
        auto cp = cptr; auto Z = BASE_Z; double cur = v0;
        for (int a = 0; a < 30; a++) {
            vector<double> sc(30, 1e9);
            atomic<int> nxt(a + 1); vector<thread> ts;
            for (int t = 0; t < 8; t++) ts.emplace_back([&]{
                while (true) {
                    int b = nxt.fetch_add(1); if (b >= 30) break;
                    auto cp2 = cp; auto Z2 = Z;
                    swap(cp2[a], cp2[b]); swap(Z2[a], Z2[b]);
                    sc[b] = eval_fast(cp2, Z2, base_w0, lrs);
                }
            });
            for (auto& t : ts) t.join();
            int best_b = -1; double best_v = cur;
            for (int b = a + 1; b < 30; b++) if (sc[b] < best_v) { best_v = sc[b]; best_b = b; }
            if (best_b >= 0) { swap(cp[a], cp[best_b]); swap(Z[a], Z[best_b]); cur = best_v; }
        }
        cout << "  " << setw(14) << left << sp.js << " (code+" << sp.code_d << ")"
             << " init=" << showpos << setw(6) << setprecision(2) << (v0-base)
             << " ord=" << setw(6) << (cur-base)
             << " NET=" << setw(6) << (cur-base+sp.code_d) << noshowpos << " B\n" << flush;
    }

    return 0;
}
