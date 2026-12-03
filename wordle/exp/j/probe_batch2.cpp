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

// Batch 2 discovery probe on exact st_d1.json (DMODE=1: d||c, 9,924 B entry)
static const string Y_STR = "uioeaywsfhdrntbclmpgkjzvxq";
static const vector<int> BASE_CODES = {
    1621,101,108,235,1540,36,628,109,1675,961,
    889,4039,112,110,85,124,2779,82,937,1108,
    1135,352,118,122,2377,1213,932,1347,877,22
};
static const vector<int> BASE_Z = {
    20,11,2,29,106,2,44,77,124,74,
    74,67,68,84,57,58,48,102,75,57,
    75,40,71,49,41,59,67,67,63,76
};
static const double BASE_LR = 57.0, BASE_W0D = 230.0;
static const double INV_LOG2_144 = 1.0 / log2(144.0);
static const double INV_LN2 = 1.0 / log(2.0);

struct Dec {
    string s;
    uint8_t el_ex[8], el_vc[8];
    uint8_t depth, k0, k, ci, b;
    int q;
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
    function<void(string)> rec = [&](string s) {
        int k = 0, q = -1, d = (int)s.size();
        for (int ci = 0; ci < 26; ci++) {
            char c = Y_STR[ci]; string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            Dec dec{}; dec.s = s; dec.depth = d; dec.k0 = (k == 0); dec.k = k; dec.ci = ci; dec.b = b; dec.q = q;
            dec.el_ex[0] = ci; dec.el_vc[0] = (ci < 6);
            for (int p = 0; p < 4; p++) {
                int sp_idx = p - (4 - d);
                if (sp_idx < 0) { dec.el_ex[1+p] = 26; dec.el_vc[1+p] = 1; }
                else { int ch = (unsigned char)s[sp_idx]; dec.el_ex[1+p] = yidx[ch]; dec.el_vc[1+p] = (yidx[ch] < 6); }
            }
            dec.el_ex[5] = (q < 0 ? 26 : yidx[q]);
            dec.el_vc[5] = (q < 0 ? 1 : (yidx[q] < 6));
            if (d < 4) { dec.el_ex[6] = d; dec.el_vc[6] = 1; }
            else { dec.el_ex[6] = 4 + ci; dec.el_vc[6] = (ci < 6); }
            dec.el_ex[7] = k; dec.el_vc[7] = 1;
            D.push_back(dec);
            if (b) { if (d < 4) rec(sc); k++; q = c; }
        }
    };
    rec(""); N_DEC = (int)D.size();
}

struct Col { vector<int> id; int n = 0; };

Col build_col(int code, const vector<int>* xvals = nullptr, const vector<int>* xvc = nullptr, int dig8 = 1) {
    int dig[8], tmp = code;
    for (int i = 0; i < 8; i++) { dig[i] = tmp % 3; tmp /= 3; }
    Col col; col.id.resize(N_DEC);
    unordered_map<uint64_t, int> mp; mp.reserve(16384);
    for (int i = 0; i < N_DEC; i++) {
        uint64_t h = 0;
        if (xvals && dig8 == 1) h = (uint64_t)((*xvals)[i] + 10);
        else if (xvc && dig8 == 2) h = (uint64_t)((*xvc)[i] + 10);
        for (int e = 0; e < 8; e++) {
            uint64_t v = (dig[e] == 0) ? 0 : (dig[e] == 1 ? (D[i].el_ex[e] + 1) : (D[i].el_vc[e] + 1));
            h = h * 41 + v;
        }
        auto it = mp.find(h);
        int id = (it == mp.end()) ? (mp[h] = (int)mp.size()) : it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size();
    return col;
}

double eval_gen(const vector<const Col*>& cols, const vector<int>& Z, const vector<double>& W0, const vector<double>& LRS,
                const vector<double>& A0V, int fine_mode = 0, double fine_lr_div = 200.0) {
    int n = (int)cols.size();
    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j]->n, 0);
    double I[64], A1[64];
    for (int j = 0; j < n; j++) { I[j] = pow(2.0, 1.0 - (Z[j] % 8)); A1[j] = pow(0.9, Z[j]) * 225.0; }
    double wts[10][64]; bool init[10] = {};
    int nf = (fine_mode == 1) ? 26 : (fine_mode == 2 ? 130 : (fine_mode == 3 ? 260 : (fine_mode == 4 ? 52 : (fine_mode == 5 ? 10 : (fine_mode == 6 ? 27 : (fine_mode == 7 ? 135 : 1))))));
    vector<array<double, 64>> wf(nf);
    for (auto& a : wf) a.fill(0.0);
    double lg[64]; int ix[64];
    double nats = 0.0;

    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i];
        int sk = d.depth * 2 + d.k0;
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
        int fk = 0;
        if (fine_mode == 1) fk = d.ci;                          // c (26)
        else if (fine_mode == 2) fk = d.depth * 26 + d.ci;      // d+c (130)
        else if (fine_mode == 3) fk = sk * 26 + d.ci;           // E+c (260)
        else if (fine_mode == 4) fk = d.k0 * 26 + d.ci;         // !k+c (52)
        else if (fine_mode == 5) fk = d.depth * 2 + (d.ci < 6); // d+V(c) (10)
        else if (fine_mode == 6) fk = d.depth > 0 ? yidx[(unsigned char)d.s.back()] : 26; // p3 (27)
        else if (fine_mode == 7) fk = d.depth * 27 + (d.depth > 0 ? yidx[(unsigned char)d.s.back()] : 26); // d+p3 (135)

        double* w = wts[sk];
        double* fwp = fine_mode ? wf[fk].data() : nullptr;
        double logt = 0.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j]->id[i]; ix[j] = k;
            double v0 = cnt[j][k] * I[j] + A0V[j];
            double v1 = cnt[j][k + 1] + A1[j];
            double y = v0 / v1;
            lg[j] = 1.0 - pow(y, -0.1);
            logt += (w[j] + (fwp ? fwp[j] : 0.0)) * log(y);
        }
        double p = 1.0 / (1.0 + exp(logt));
        int b = d.b;
        nats -= log(b ? p : 1.0 - p);
        double er = b - p;
        for (int j = 0; j < n; j++) {
            w[j] -= er * lg[j] * LRS[j];
            if (fwp) fwp[j] -= er * lg[j] / fine_lr_div;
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

    vector<Col> base_cols;
    vector<const Col*> cptr;
    vector<double> W0(30), LRS(30, 1.0 / BASE_LR), A0V(30, 0.2);
    for (int j = 0; j < 30; j++) {
        base_cols.push_back(build_col(BASE_CODES[j]));
        W0[j] = j / BASE_W0D;
    }
    for (auto& c : base_cols) cptr.push_back(&c);
    double base = eval_gen(cptr, BASE_Z, W0, LRS, A0V);
    cout << "st_d1.json Baseline: " << fixed << setprecision(3) << base << " B\n\n";

    // 1. Additive fine mixer weights F[E+j] + F[fine+j]
    cout << "=== 1. ADDITIVE FINE MIXER WEIGHTS F[E+j] + F[fine+j] ===\n";
    const char* FN[] = {"", "c", "d+c", "E+c", "!k+c", "d+V(c)", "p3", "d+p3"};
    for (int fm = 1; fm <= 7; fm++) {
        double best = 1e9, bd = 200;
        for (double flr : {120.0, 200.0, 300.0, 450.0}) {
            double v = eval_gen(cptr, BASE_Z, W0, LRS, A0V, fm, flr);
            if (v < best) { best = v; bd = flr; }
        }
        cout << "  fine=" << setw(8) << left << FN[fm] << " -> " << best << " (" << showpos << setprecision(2) << (best - base) << noshowpos << " B, flr=" << setprecision(0) << bd << ")\n" << flush;
    }

    // 2. Per-j / Per-z a0 formulas!
    cout << "\n=== 2. PER-J / PER-Z a0 FORMULAS (vs .2) ===\n";
    auto test_a0 = [&](const string& name, function<double(int,int)> fn) {
        vector<double> a0(30);
        for (int j = 0; j < 30; j++) a0[j] = fn(j, BASE_Z[j]);
        double v = eval_gen(cptr, BASE_Z, W0, LRS, a0);
        cout << "  " << setw(22) << left << name << " -> " << setprecision(2) << v << " (" << showpos << (v - base) << noshowpos << " B)\n" << flush;
    };
    test_a0("a0 = z/300", [](int j, int z){ return z / 300.0; });
    test_a0("a0 = z/250", [](int j, int z){ return z / 250.0; });
    test_a0("a0 = (j+5)/99", [](int j, int z){ return (j + 5) / 99.0; });
    test_a0("a0 = (35-j)/99", [](int j, int z){ return (35 - j) / 99.0; });
    test_a0("a0 = .9**z*2", [](int j, int z){ return pow(0.9, z) * 2.0; });
    test_a0("a0 = 1/z", [](int j, int z){ return 1.0 / max(z, 1); });
    test_a0("a0 = 2**(1-z%8)/9", [](int j, int z){ return pow(2.0, 1.0 - (z % 8)) / 9.0; });

    // 3. Per-j LR on st_d1.json with w0d sweep (no ord yet + 1-pass ord on best)
    cout << "\n=== 3. PER-J LR ON st_d1.json ===\n";
    for (auto [name, K, m, cd] : vector<tuple<string,double,double,int>>{
        {"/(9+j)/3", 27, 3, 5}, {"/(j+8)/4", 32, 4, 5}, {"/(j+7)/4", 28, 4, 5},
        {"/(j+6)/4", 24, 4, 5}, {"/(j+5)/5", 25, 5, 5}, {"/(j+12)/3", 36, 3, 6},
        {"/(j+15)/2", 30, 2, 6}, {"/(45+j)", 45, 1, 4}
    }) {
        vector<double> lrs(30); for (int j = 0; j < 30; j++) lrs[j] = 1.0 / (K + m * j);
        double v0 = eval_gen(cptr, BASE_Z, W0, lrs, A0V);
        cout << "  " << setw(12) << left << name << " (code+" << cd << "): init=" << showpos << setprecision(2) << (v0 - base) << noshowpos << " B\n" << flush;
    }

    // 4. More short-JS 9th-element candidates (quick 1-mut + 3-mut check!)
    cout << "\n=== 4. BATCH 2 EXTRA 9TH-ELEMENT CANDIDATES (3-mut greedy on st_d1.json) ===\n";
    auto test_9th_quick = [&](const string& name, int code_b, function<int(const Dec&)> fn, function<int(const Dec&)> fn_vc = nullptr) {
        vector<int> xv(N_DEC), xvc(N_DEC);
        for (int i = 0; i < N_DEC; i++) { xv[i] = fn(D[i]); if (fn_vc) xvc[i] = fn_vc(D[i]); }
        vector<Col> m1(30), m2(30);
        {
            atomic<int> nxt(0); vector<thread> ts;
            for (int t = 0; t < 8; t++) ts.emplace_back([&]{
                while (true) {
                    int j = nxt.fetch_add(1); if (j >= 30) break;
                    m1[j] = build_col(BASE_CODES[j], &xv, nullptr, 1);
                    if (fn_vc) m2[j] = build_col(BASE_CODES[j], nullptr, &xvc, 2);
                }
            });
            for (auto& t : ts) t.join();
        }
        auto cp = cptr; vector<bool> used(30, false); double cur = base; int te = 0, nm = 0;
        for (int step = 0; step < 4; step++) {
            vector<double> sc(30, 1e9); vector<int> wdig(30, 1);
            atomic<int> nxt(0); vector<thread> ts;
            for (int t = 0; t < 8; t++) ts.emplace_back([&]{
                while (true) {
                    int j = nxt.fetch_add(1); if (j >= 30) break;
                    if (used[j]) continue;
                    auto cp2 = cp; cp2[j] = &m1[j];
                    double v1 = eval_gen(cp2, BASE_Z, W0, LRS, A0V);
                    double bv = v1; int bd = 1;
                    if (fn_vc) {
                        cp2[j] = &m2[j];
                        double v2 = eval_gen(cp2, BASE_Z, W0, LRS, A0V);
                        if (v2 < bv) { bv = v2; bd = 2; }
                    }
                    sc[j] = bv; wdig[j] = bd;
                }
            });
            for (auto& t : ts) t.join();
            int bj = -1; double bv = cur - 1.0;
            for (int j = 0; j < 30; j++) if (!used[j] && sc[j] < bv) { bv = sc[j]; bj = j; }
            if (bj < 0) break;
            used[bj] = true; cp[bj] = (wdig[bj] == 1) ? &m1[bj] : &m2[bj];
            int ol = BASE_CODES[bj] < 128 ? 1 : (BASE_CODES[bj] < 2048 ? 2 : 3);
            te += (3 - ol); nm++; cur = bv;
        }
        cout << "  " << setw(30) << left << name
             << " | data=" << showpos << setw(6) << setprecision(2) << (cur - base) << noshowpos
             << " | T+=" << setw(2) << te << " code+=" << setw(2) << code_b
             << " | naive_NET=" << showpos << setw(6) << (cur - base + te + code_b) << noshowpos << " B (" << nm << "m)\n" << flush;
    };

    // Dual-digit Y[(s+c).search(/(.)\1/)+6] -> dig1=pos, dig2=bool has_double!
    test_9th_quick("Y[(s+c).search(/(.)\\1/)+6]", 26,
        [](const Dec& d){ string sc = d.s + Y_STR[d.ci]; for (int i = 0; i+1 < (int)sc.size(); i++) if (sc[i]==sc[i+1]) return i; return -1; },
        [](const Dec& d){ string sc = d.s + Y_STR[d.ci]; for (int i = 0; i+1 < (int)sc.size(); i++) if (sc[i]==sc[i+1]) return 0; return 1; });
    // Dual-digit c==s[d+3]&&c -> dig1=false or c, dig2=double_consonant!
    test_9th_quick("c==s[d+3]&&c", 13,
        [](const Dec& d){ return (d.depth>0 && d.s.back()==Y_STR[d.ci]) ? (d.ci + 1) : 0; },
        [](const Dec& d){ return (d.depth>0 && d.s.back()==Y_STR[d.ci] && d.ci>=6) ? 0 : 1; });
    // s[3]==c (only depth 4 double, 8 B!)
    test_9th_quick("c==s[3] (d=4 only)", 8,
        [](const Dec& d){ return (d.depth==4 && d.s[3]==Y_STR[d.ci]) ? 1 : 0; });
    // /[aeiou]/.test(s) (true vowel excluding y!)
    test_9th_quick("/[aeiou]/.test(s)", 18,
        [](const Dec& d){ for (char ch : d.s) if (string("aeiou").find(ch)!=string::npos) return 1; return 0; });
    // /[aeiou]/.test(s+c)
    test_9th_quick("/[aeiou]/.test(s+c)", 20,
        [](const Dec& d){ string sc = d.s + Y_STR[d.ci]; for (char ch : sc) if (string("aeiou").find(ch)!=string::npos) return 1; return 0; });
    // /[lrnm]/.test(s[d+3]) (sonorant p3!)
    test_9th_quick("/[lrnm]/.test(s[d+3])", 22,
        [](const Dec& d){ return (d.depth>0 && string("lrnm").find(d.s.back())!=string::npos) ? 1 : 0; });
    // /[sxzch]/.test(s[d+3]) (sibilant p3!)
    test_9th_quick("/[sxzch]/.test(s[d+3])", 23,
        [](const Dec& d){ return (d.depth>0 && string("sxzch").find(d.s.back())!=string::npos) ? 1 : 0; });
    // s[d+1]==s[d+3] (ABA in s, 14 B!)
    test_9th_quick("s[d+1]==s[d+3]", 14,
        [](const Dec& d){ return (d.depth>=3 && d.s[d.depth-3]==d.s[d.depth-1]) ? 1 : 0; });
    // c==s[0] (first==curr, 8 B!)
    test_9th_quick("c==s[0]", 8,
        [](const Dec& d){ return (d.depth>=1 && d.s[0]==Y_STR[d.ci]) ? 1 : 0; });
    // dbl_cnt(s+c) [0,1,2]
    test_9th_quick("dbl_cnt(s+c) [0,1,2]", 22,
        [](const Dec& d){ string sc = d.s + Y_STR[d.ci]; int cnt=0; for (int i=0;i+1<(int)sc.size();) { if (sc[i]==sc[i+1]) { cnt++; i+=2; } else i++; } return cnt; });

    return 0;
}
