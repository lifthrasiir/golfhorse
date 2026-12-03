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

struct Dec { uint8_t el_ex[8], el_vc[8], depth, k0, k, ci, b; string s; uint8_t sib_or; };
static vector<string> words;
static unordered_set<string> pre[6];
static int yidx[128];
static vector<Dec> D;
static int N_DEC = 0;

void build_decisions() {
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y_STR[i]] = i;
    D.clear(); D.reserve(310000);
    unordered_set<string> seen_h3;
    function<void(string)> rec = [&](string s) {
        int k = 0, q = -1, d = (int)s.size();
        string S = string(4 - d, ' ') + s;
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
            string k3 = to_string(d) + S.substr(0, 3) + "_" + c;
            dec.sib_or = seen_h3.count(k3) > 0;
            D.push_back(dec);
            if (b) { seen_h3.insert(k3); if (d < 4) rec(sc); k++; q = c; }
        }
    };
    rec(""); N_DEC = (int)D.size();
}

struct Col { vector<int> id; int n = 0; };
Col build_col(int code, const vector<int>* x1 = nullptr, const vector<int>* x2 = nullptr) {
    int dig[8], tmp = code;
    for (int i = 0; i < 8; i++) { dig[i] = tmp % 3; tmp /= 3; }
    Col col; col.id.resize(N_DEC);
    unordered_map<uint64_t, int> mp; mp.reserve(16384);
    for (int i = 0; i < N_DEC; i++) {
        uint64_t h = x1 ? (uint64_t)((*x1)[i] + 10) : 0;
        if (x2) h = h * 19 + (uint64_t)((*x2)[i] + 10);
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

static const int MC = 1024;
static double LN0[128][MC], PN0[128][MC], LN1[128][MC], PN1[128][MC], IV[128], A1V[128];
void init_tbl() {
    for (int z = 0; z < 128; z++) {
        IV[z] = pow(2.0, 1.0 - (z % 8)); A1V[z] = pow(0.9, z) * 225.0;
        for (int c = 0; c < MC; c++) {
            double v0 = c * IV[z] + 0.2; LN0[z][c] = log(v0); PN0[z][c] = pow(v0, -0.1);
            double v1 = c + A1V[z]; LN1[z][c] = log(v1); PN1[z][c] = pow(v1, 0.1);
        }
    }
}

double eval_lr(const vector<const Col*>& cols, const vector<int>& Z, const vector<double>& W0, function<double(int,int)> div_fn) {
    int n = (int)cols.size();
    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j]->n, 0);
    double wts[10][64]; bool init[10] = {};
    double lg[64]; int ix[64];
    double inv_lr[5][64];
    for (int d = 0; d < 5; d++) for (int j = 0; j < n; j++) inv_lr[d][j] = 1.0 / div_fn(j, d - 4);
    double nats = 0.0;
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; int sk = d.depth * 2 + d.k0;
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
        int b = d.b; nats -= log(b ? p : 1.0 - p);
        double er = b - p;
        double* il = inv_lr[d.depth];
        for (int j = 0; j < n; j++) { w[j] -= er * lg[j] * il[j]; cnt[j][ix[j] + b]++; }
    }
    return nats * INV_LN2 * INV_LOG2_144;
}

int main() {
    ifstream f("/Users/senokay/Works/git/golfhorse/wordle/wordle.txt");
    string w; while (f >> w) { words.push_back(w); for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l)); }
    build_decisions(); init_tbl();
    vector<Col> base_cols; vector<const Col*> cptr; vector<double> W0(30);
    for (int j = 0; j < 30; j++) { base_cols.push_back(build_col(BASE_CODES[j])); W0[j] = j / 230.0; }
    for (auto& c : base_cols) cptr.push_back(&c);
    auto lr57 = [](int,int){ return 57.0; };
    double base = eval_lr(cptr, BASE_Z, W0, lr57);
    cout << "Base: " << fixed << setprecision(3) << base << " B\n\n";

    // Build 5-mut /(.)\1/.test(s+c) state first
    vector<int> x_dbl(N_DEC);
    for (int i = 0; i < N_DEC; i++) {
        string sc = D[i].s + Y_STR[D[i].ci]; int h = 0;
        for (int u = 0; u + 1 < (int)sc.size(); u++) if (sc[u] == sc[u+1]) { h = 1; break; }
        x_dbl[i] = h;
    }
    vector<Col> m_dbl(30);
    for (int j = 0; j < 30; j++) m_dbl[j] = build_col(BASE_CODES[j], &x_dbl);
    auto cp_d = cptr; vector<bool> used_d(30, false); double cur_d = base;
    for (int step = 0; step < 5; step++) {
        vector<double> sc(30, 1e9); atomic<int> nxt(0); vector<thread> ts;
        for (int t = 0; t < 8; t++) ts.emplace_back([&]{
            while (true) { int j = nxt.fetch_add(1); if (j >= 30) break; if (used_d[j]) continue; auto cp2 = cp_d; cp2[j] = &m_dbl[j]; sc[j] = eval_lr(cp2, BASE_Z, W0, lr57); }
        });
        for (auto& t : ts) t.join();
        int bj = -1; double bv = cur_d - 1.0;
        for (int j = 0; j < 30; j++) if (!used_d[j] && sc[j] < bv) { bv = sc[j]; bj = j; }
        if (bj < 0) break;
        used_d[bj] = true; cp_d[bj] = &m_dbl[bj]; cur_d = bv;
    }
    cout << "After 5-mut /(.)\\1/.test(s+c): " << cur_d << " (" << showpos << (cur_d - base) << noshowpos << " B)\n";

    // Test 10th element ON TOP OF /(.)\1/.test(s+c)!
    cout << "\n=== 1. 10TH ELEMENT ON TOP OF /(.)\\1/.test(s+c) (3-mut greedy!) ===\n";
    auto test_10th = [&](const string& name, int cd, function<int(const Dec&)> fn) {
        vector<int> x2(N_DEC);
        for (int i = 0; i < N_DEC; i++) x2[i] = fn(D[i]);
        vector<Col> m2(30);
        for (int j = 0; j < 30; j++) m2[j] = build_col(BASE_CODES[j], used_d[j] ? &x_dbl : nullptr, &x2);
        auto cp = cp_d; vector<bool> u2(30, false); double cur = cur_d; int te = 0, nm = 0;
        for (int step = 0; step < 3; step++) {
            vector<double> sc(30, 1e9); atomic<int> nxt(0); vector<thread> ts;
            for (int t = 0; t < 8; t++) ts.emplace_back([&]{
                while (true) { int j = nxt.fetch_add(1); if (j >= 30) break; if (u2[j]) continue; auto cp2 = cp; cp2[j] = &m2[j]; sc[j] = eval_lr(cp2, BASE_Z, W0, lr57); }
            });
            for (auto& t : ts) t.join();
            int bj = -1; double bv = cur - 0.8;
            for (int j = 0; j < 30; j++) if (!u2[j] && sc[j] < bv) { bv = sc[j]; bj = j; }
            if (bj < 0) break;
            u2[bj] = true; cp[bj] = &m2[bj];
            if (!used_d[bj]) { int ol = BASE_CODES[bj] < 128 ? 1 : (BASE_CODES[bj] < 2048 ? 2 : 3); te += (3 - ol); }
            nm++; cur = bv;
        }
        cout << "  +" << setw(22) << left << name << " (code+" << setw(2) << cd << ", T+" << te << ")"
             << " extra=" << showpos << setw(6) << setprecision(2) << (cur - cur_d)
             << " total=" << setw(6) << (cur - base) << noshowpos << " B (" << nm << "m)\n" << flush;
    };
    test_10th("s.search(c)", 12, [](const Dec& d){ auto p = d.s.find(Y_STR[d.ci]); return p == string::npos ? -1 : (int)p; });
    test_10th("c==s[d+3]", 10, [](const Dec& d){ return (d.depth > 0 && d.s.back() == Y_STR[d.ci]) ? 1 : 0; });
    test_10th("c==s[d+2]", 10, [](const Dec& d){ return (d.depth >= 2 && d.s[d.depth-2] == Y_STR[d.ci]) ? 1 : 0; });
    test_10th("sibOr_bit", 18, [](const Dec& d){ return (int)d.sib_or; });

    // Test /(6+j)/4 + 1-pass ord ON TOP OF /(.)\1/.test(s+c)!
    cout << "\n=== 2. /(6+j)/4 & /(6+j+d)/4 STACKED ON TOP OF /(.)\\1/.test(s+c) (1-pass ord!) ===\n";
    for (auto [name, cd, fn] : vector<tuple<string,int,function<double(int,int)>>>{
        {"/(6+j)/4",   5, [](int j,int){ return (6+j)*4.0; }},
        {"/(5+j)/4",   5, [](int j,int){ return (5+j)*4.0; }},
        {"/(9+j)/3",   5, [](int j,int){ return (9+j)*3.0; }},
        {"/(6+j+d)/4", 7, [](int j,int d){ return (6+j+d)*4.0; }},
    }) {
        auto cp = cp_d; auto Z = BASE_Z;
        double init_v = eval_lr(cp, Z, W0, fn);
        double cur = init_v;
        for (int a = 0; a < 30; a++) {
            vector<double> sc(30, 1e9); atomic<int> nxt(a+1); vector<thread> ts;
            for (int t = 0; t < 8; t++) ts.emplace_back([&]{
                while (true) { int b = nxt.fetch_add(1); if (b >= 30) break; auto cp2 = cp; auto Z2 = Z; swap(cp2[a], cp2[b]); swap(Z2[a], Z2[b]); sc[b] = eval_lr(cp2, Z2, W0, fn); }
            });
            for (auto& t : ts) t.join();
            int bb = -1; double bv = cur;
            for (int b = a+1; b < 30; b++) if (sc[b] < bv) { bv = sc[b]; bb = b; }
            if (bb >= 0) { swap(cp[a], cp[bb]); swap(Z[a], Z[bb]); cur = bv; }
        }
        cout << "  " << setw(12) << left << name << " (code+" << cd << "): extra_init=" << showpos << setprecision(2) << (init_v - cur_d)
             << " extra_ord=" << (cur - cur_d) << " | TOTAL_DATA=" << (cur - base)
             << " | STACK_NET(18+6+" << cd << ")=" << (cur - base + 24 + cd) << noshowpos << " B\n" << flush;
    }
    return 0;
}
