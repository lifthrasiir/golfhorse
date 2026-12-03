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
Col build_col(int code, const vector<int>* x1 = nullptr, const vector<int>* x2 = nullptr) {
    int dig[8], tmp = code;
    for (int i = 0; i < 8; i++) { dig[i] = tmp % 3; tmp /= 3; }
    Col col; col.id.resize(N_DEC);
    unordered_map<uint64_t, int> mp; mp.reserve(16384);
    for (int i = 0; i < N_DEC; i++) {
        uint64_t h = x1 ? (uint64_t)((*x1)[i] + 1) : 0;
        if (x2) h = h * 17 + (uint64_t)((*x2)[i] + 1);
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

double eval_cal(const vector<const Col*>& cols, const vector<int>& Z, const vector<double>& W0,
                const vector<double>& LRS, int cal_mode = 0, double cal_lr = 100.0) {
    // cal_mode: 0=none, 1=temp per c, 2=temp per d+c, 3=temp per E+c, 4=bias per c, 5=bias per d+c, 6=bias per E+c, 7=temp+bias per c
    int n = (int)cols.size();
    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j]->n, 0);
    double wts[10][64]; bool init[10] = {};
    double lg[64]; int ix[64];
    vector<double> temp(300, 1.0), bias(300, 0.0);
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
        int ck = (cal_mode == 1 || cal_mode == 4 || cal_mode == 7) ? d.ci :
                 (cal_mode == 2 || cal_mode == 5) ? (d.depth * 26 + d.ci) : (sk * 26 + d.ci);
        double lt = logt;
        if (cal_mode >= 1 && cal_mode <= 3) lt = logt * temp[ck];
        else if (cal_mode >= 4 && cal_mode <= 6) lt = logt + bias[ck];
        else if (cal_mode == 7) lt = logt * temp[ck] + bias[ck];
        double p = 1.0 / (1.0 + exp(lt));
        int b = d.b; nats -= log(b ? p : 1.0 - p);
        double er = b - p;
        if (cal_mode >= 1 && cal_mode <= 3) temp[ck] -= er * logt / cal_lr;
        else if (cal_mode >= 4 && cal_mode <= 6) bias[ck] -= er / cal_lr;
        else if (cal_mode == 7) { temp[ck] -= er * logt / cal_lr; bias[ck] -= er / cal_lr; }
        for (int j = 0; j < n; j++) { w[j] -= er * lg[j] * LRS[j]; cnt[j][ix[j] + b]++; }
    }
    return nats * INV_LN2 * INV_LOG2_144;
}

int main() {
    ifstream f("/Users/senokay/Works/git/golfhorse/wordle/wordle.txt");
    string w; while (f >> w) { words.push_back(w); for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l)); }
    build_decisions(); init_tbl();
    vector<Col> base_cols; vector<const Col*> cptr; vector<double> W0(30), LRS(30, 1.0/57.0);
    for (int j = 0; j < 30; j++) { base_cols.push_back(build_col(BASE_CODES[j])); W0[j] = j / 230.0; }
    for (auto& c : base_cols) cptr.push_back(&c);
    double base = eval_cal(cptr, BASE_Z, W0, LRS);
    cout << "st_d1.json Base: " << fixed << setprecision(3) << base << " B\n\n";

    cout << "=== 1. SCALAR TEMPERATURE & BIAS CALIBRATION (ZERO WEIGHT LOOP!) ===\n";
    const char* CN[] = {"", "temp(c)", "temp(d,c)", "temp(E,c)", "bias(c)", "bias(d,c)", "bias(E,c)", "temp+bias(c)"};
    for (int cm = 1; cm <= 7; cm++) {
        double best = 1e9, blr = 0;
        for (double lr : {20.0, 50.0, 100.0, 200.0, 400.0, 800.0}) {
            double v = eval_cal(cptr, BASE_Z, W0, LRS, cm, lr);
            if (v < best) { best = v; blr = lr; }
        }
        cout << "  " << setw(15) << left << CN[cm] << " -> " << setprecision(2) << best
             << " (" << showpos << (best - base) << noshowpos << " B, lr=" << setprecision(0) << blr << ")\n";
    }

    cout << "\n=== 2. 4-STATE & 3-STATE DOUBLE FEATURES + STACKING WITH /(6+j)/4 ===\n";
    auto test_x = [&](const string& name, int cd, function<int(const Dec&)> fn, bool also_lr = false) {
        vector<int> xv(N_DEC);
        for (int i = 0; i < N_DEC; i++) xv[i] = fn(D[i]);
        vector<Col> muts(30);
        {
            atomic<int> nxt(0); vector<thread> ts;
            for (int t = 0; t < 8; t++) ts.emplace_back([&]{
                while (true) { int j = nxt.fetch_add(1); if (j >= 30) break; muts[j] = build_col(BASE_CODES[j], &xv); }
            });
            for (auto& t : ts) t.join();
        }
        auto cp = cptr; vector<bool> used(30, false); double cur = base; int te = 0, nm = 0;
        for (int step = 0; step < 5; step++) {
            vector<double> sc(30, 1e9);
            atomic<int> nxt(0); vector<thread> ts;
            for (int t = 0; t < 8; t++) ts.emplace_back([&]{
                while (true) {
                    int j = nxt.fetch_add(1); if (j >= 30) break;
                    if (used[j]) continue;
                    auto cp2 = cp; cp2[j] = &muts[j];
                    sc[j] = eval_cal(cp2, BASE_Z, W0, LRS);
                }
            });
            for (auto& t : ts) t.join();
            int bj = -1; double bv = cur - 1.0;
            for (int j = 0; j < 30; j++) if (!used[j] && sc[j] < bv) { bv = sc[j]; bj = j; }
            if (bj < 0) break;
            used[bj] = true; cp[bj] = &muts[bj];
            int ol = BASE_CODES[bj] < 128 ? 1 : (BASE_CODES[bj] < 2048 ? 2 : 3);
            te += (3 - ol); nm++; cur = bv;
        }
        cout << "  " << setw(30) << left << name
             << " | data=" << showpos << setw(6) << setprecision(2) << (cur - base) << noshowpos
             << " | T+=" << setw(2) << te << " code+=" << setw(2) << cd
             << " | naive_NET=" << showpos << setw(6) << (cur - base + te + cd) << noshowpos << " B (" << nm << "m)";
        if (also_lr) {
            vector<double> l2(30); for (int j=0;j<30;j++) l2[j]=1.0/((6+j)*4.0);
            double vlr = eval_cal(cp, BASE_Z, W0, l2);
            cout << " | +/(6+j)/4(init)=" << showpos << (vlr - base) << noshowpos << " B";
        }
        cout << "\n" << flush;
    };

    test_x("[/(.)\\1/.test(s),c==s[d+3]]", 28, [](const Dec& d){
        int a = 0; for (int i=0;i+1<(int)d.s.size();i++) if (d.s[i]==d.s[i+1]) a = 1;
        int b = (d.depth > 0 && d.s.back() == Y_STR[d.ci]);
        return a * 2 + b;
    }, true);
    test_x("/(.)\\1/.test(s)+(c==s[d+3])", 27, [](const Dec& d){
        int a = 0; for (int i=0;i+1<(int)d.s.size();i++) if (d.s[i]==d.s[i+1]) a = 1;
        int b = (d.depth > 0 && d.s.back() == Y_STR[d.ci]);
        return a + b;
    }, false);
    test_x("/(.)\\1/.test(s+c) [ref]", 18, [](const Dec& d){
        string sc = d.s + Y_STR[d.ci];
        for (int i=0;i+1<(int)sc.size();i++) if (sc[i]==sc[i+1]) return 1;
        return 0;
    }, true);
    test_x("c==s[d+3] [ref]", 10, [](const Dec& d){
        return (d.depth > 0 && d.s.back() == Y_STR[d.ci]) ? 1 : 0;
    }, true);

    return 0;
}
