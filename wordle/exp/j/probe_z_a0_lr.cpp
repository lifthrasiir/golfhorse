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
    1621,101,108,235,1540,36,628,109,1675,961,
    889,4039,112,110,85,124,2779,82,937,1108,
    1135,352,118,122,2377,1213,932,1347,877,22
};
static const vector<int> BASE_Z = {
    20,11,2,29,106,2,44,77,124,74,
    74,67,68,84,57,58,48,102,75,57,
    75,40,71,49,41,59,67,67,63,76
};
static const double INV_LOG2_144 = 1.0 / log2(144.0);
static const double INV_LN2 = 1.0 / log(2.0);
static inline bool bad_char(int c) { return c == 10 || c == 13 || c == 34 || c == 92; }

struct Dec { uint8_t el_ex[8], el_vc[8], depth, k0, k, ci, b; string s; };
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
            Dec dec{}; dec.s = s; dec.depth = d; dec.k0 = (k == 0); dec.k = k; dec.ci = ci; dec.b = b;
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
Col build_col(int code) {
    int dig[8], tmp = code;
    for (int i = 0; i < 8; i++) { dig[i] = tmp % 3; tmp /= 3; }
    Col col; col.id.resize(N_DEC);
    unordered_map<uint64_t, int> mp; mp.reserve(16384);
    for (int i = 0; i < N_DEC; i++) {
        uint64_t h = 0;
        for (int e = 0; e < 8; e++) {
            uint64_t v = (dig[e] == 0) ? 0 : (dig[e] == 1 ? (D[i].el_ex[e] + 1) : (D[i].el_vc[e] + 1));
            h = h * 41 + v;
        }
        auto it = mp.find(h);
        int id = (it == mp.end()) ? (mp[h] = (int)mp.size()) : it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size(); return col;
}

struct Tbl {
    static const int MC = 1024;
    double ln0[128][MC], pn0[128][MC], ln1[128][MC], pn1[128][MC], I[128], A1[128], A0[128];
    void init(function<double(int)> a0_fn) {
        for (int z = 0; z < 128; z++) {
            I[z] = pow(2.0, 1.0 - (z % 8));
            A1[z] = pow(0.9, z) * 225.0;
            A0[z] = a0_fn(z);
            for (int c = 0; c < MC; c++) {
                double v0 = c * I[z] + A0[z]; ln0[z][c] = log(v0); pn0[z][c] = pow(v0, -0.1);
                double v1 = c + A1[z]; ln1[z][c] = log(v1); pn1[z][c] = pow(v1, 0.1);
            }
        }
    }
};

double eval_tbl(const vector<const Col*>& cols, const vector<int>& Z, const vector<double>& W0,
                const vector<double>& LRS, const Tbl& T, double t_asym = 1.0, double t_add = 0.0) {
    int n = (int)cols.size();
    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j]->n, 0);
    double wts[10][64]; bool init[10] = {};
    double lg[64]; int ix[64];
    double nats = 0.0;
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; int sk = d.depth * 2 + d.k0;
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
        double* w = wts[sk]; double logt = 0.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j]->id[i]; ix[j] = k;
            int n0 = cnt[j][k], n1 = cnt[j][k + 1], zj = Z[j];
            double ly, p0, p1;
            if (n0 < Tbl::MC) { ly = T.ln0[zj][n0]; p0 = T.pn0[zj][n0]; }
            else { double v = n0 * T.I[zj] + T.A0[zj]; ly = log(v); p0 = pow(v, -0.1); }
            if (n1 < Tbl::MC) { ly -= T.ln1[zj][n1]; p1 = T.pn1[zj][n1]; }
            else { double v = n1 + T.A1[zj]; ly -= log(v); p1 = pow(v, 0.1); }
            lg[j] = 1.0 - p0 * p1;
            logt += w[j] * ly;
        }
        double t = exp(logt);
        if (t_asym != 1.0 && logt < 0) t = exp(logt * t_asym);
        if (t_add != 0.0) t += t_add * sqrt(t);
        double p = 1.0 / (1.0 + t);
        int b = d.b; nats -= log(b ? p : 1.0 - p);
        double er = b - p;
        for (int j = 0; j < n; j++) { w[j] -= er * lg[j] * LRS[j]; cnt[j][ix[j] + b]++; }
    }
    return nats * INV_LN2 * INV_LOG2_144;
}

int main() {
    ifstream f("/Users/senokay/Works/git/golfhorse/wordle/wordle.txt");
    string w; while (f >> w) { words.push_back(w); for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l)); }
    build_decisions();
    vector<Col> base_cols; vector<const Col*> cptr;
    vector<double> W0(30), LRS(30, 1.0 / 57.0);
    for (int j = 0; j < 30; j++) { base_cols.push_back(build_col(BASE_CODES[j])); W0[j] = j / 230.0; }
    for (auto& c : base_cols) cptr.push_back(&c);
    static Tbl T0, Tcur;
    T0.init([](int){ return 0.2; });
    double base = eval_tbl(cptr, BASE_Z, W0, LRS, T0);
    cout << "st_d1.json Base: " << fixed << setprecision(3) << base << " B\n\n";

    // 1. Z-tuned a0 = z/K (fast: test 24 candidate Z values around current Z[j] + coarse grid)
    cout << "=== 1. a0 = z/K WITH 1-PASS Z DESCENT ===\n";
    for (auto [name, denom, cd] : vector<tuple<string,double,int>>{
        {"z/3e2", 300.0, 3}, {"z/2e2", 200.0, 3}, {"z/4e2", 400.0, 3}, {"z/99", 99.0, 2}
    }) {
        double dn = denom;
        Tcur.init([dn](int z){ return z / dn; });
        auto Z = BASE_Z;
        double cur = eval_tbl(cptr, Z, W0, LRS, Tcur);
        double init_v = cur;
        for (int j = 0; j < 30; j++) {
            vector<int> cands;
            for (int dz : {-32,-24,-16,-8,-4,-2,-1,1,2,4,8,16,24,32}) {
                int nz = Z[j] + dz;
                if (nz >= 1 && nz < 128 && !bad_char(nz)) cands.push_back(nz);
            }
            vector<double> sc(cands.size(), 1e9);
            atomic<int> nxt(0); vector<thread> ts;
            for (int t = 0; t < 8; t++) ts.emplace_back([&]{
                while (true) {
                    int idx = nxt.fetch_add(1); if (idx >= (int)cands.size()) break;
                    auto Z2 = Z; Z2[j] = cands[idx];
                    sc[idx] = eval_tbl(cptr, Z2, W0, LRS, Tcur);
                }
            });
            for (auto& t : ts) t.join();
            int bi = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[bi] < cur) { cur = sc[bi]; Z[j] = cands[bi]; }
        }
        cout << "  a0=" << setw(6) << left << name << " (code+" << cd << ") init=" << showpos << setprecision(2) << (init_v-base)
             << " ztuned=" << (cur-base) << " NET=" << (cur-base+cd) << noshowpos << " B\n" << flush;
    }

    // 2. Per-j LR on st_d1.json with 1-pass ord + w0d
    cout << "\n=== 2. PER-J LR ON st_d1.json WITH 1-PASS ORD ===\n";
    for (auto [name, cd, fn] : vector<tuple<string,int,function<double(int)>>>{
        {"/(9+j)/3", 5, [](int j){ return (9+j)*3.0; }},
        {"/(8+j)/3", 5, [](int j){ return (8+j)*3.0; }},
        {"/(7+j)/3", 5, [](int j){ return (7+j)*3.0; }},
        {"/(6+j)/4", 5, [](int j){ return (6+j)*4.0; }},
        {"/(7+j)/4", 5, [](int j){ return (7+j)*4.0; }},
        {"/(j*j/9+25)", 8, [](int j){ return j*j/9.0 + 25.0; }},
        {"/(45+j)", 4, [](int j){ return 45.0 + j; }}
    }) {
        vector<double> lrs(30); for (int j = 0; j < 30; j++) lrs[j] = 1.0 / fn(j);
        auto cp = cptr; auto Z = BASE_Z;
        double init_v = eval_tbl(cp, Z, W0, lrs, T0);
        double cur = init_v;
        for (int a = 0; a < 30; a++) {
            vector<double> sc(30, 1e9); atomic<int> nxt(a+1); vector<thread> ts;
            for (int t = 0; t < 8; t++) ts.emplace_back([&]{
                while (true) {
                    int b = nxt.fetch_add(1); if (b >= 30) break;
                    auto cp2 = cp; auto Z2 = Z; swap(cp2[a], cp2[b]); swap(Z2[a], Z2[b]);
                    sc[b] = eval_tbl(cp2, Z2, W0, lrs, T0);
                }
            });
            for (auto& t : ts) t.join();
            int bb = -1; double bv = cur;
            for (int b = a+1; b < 30; b++) if (sc[b] < bv) { bv = sc[b]; bb = b; }
            if (bb >= 0) { swap(cp[a], cp[bb]); swap(Z[a], Z[bb]); cur = bv; }
        }
        double best_w = cur, bw0 = 230;
        for (double wd : {160.0, 200.0, 230.0, 270.0, 320.0, 400.0}) {
            vector<double> W2(30); for (int j=0;j<30;j++) W2[j]=j/wd;
            double v = eval_tbl(cp, Z, W2, lrs, T0);
            if (v < best_w) { best_w = v; bw0 = wd; }
        }
        cout << "  " << setw(12) << left << name << " (code+" << cd << ") init=" << showpos << setprecision(2) << (init_v-base)
             << " ord=" << (cur-base) << " +w0(" << setprecision(0) << bw0 << ")=" << setprecision(2) << (best_w-base)
             << " NET=" << (best_w-base+cd) << noshowpos << " B\n" << flush;
    }

    // 3. Nonlinear calibration on t
    cout << "\n=== 3. NONLINEAR CALIBRATION ON t ===\n";
    for (double ta : {0.92, 0.96, 1.0, 1.04, 1.08, 1.12}) {
        double v = eval_tbl(cptr, BASE_Z, W0, LRS, T0, ta, 0.0);
        cout << "  asym_t(t<1: t**" << ta << ") -> " << setprecision(2) << v << " (" << showpos << (v-base) << noshowpos << " B)\n";
    }
    for (double tc : {-0.08, -0.04, 0.04, 0.08, 0.15}) {
        double v = eval_tbl(cptr, BASE_Z, W0, LRS, T0, 1.0, tc);
        cout << "  t + " << tc << "*sqrt(t) -> " << setprecision(2) << v << " (" << showpos << (v-base) << noshowpos << " B)\n";
    }

    return 0;
}
