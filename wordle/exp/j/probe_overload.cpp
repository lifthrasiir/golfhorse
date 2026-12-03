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

struct Dec { uint8_t el_ex[8], el_vc[8], depth, k0, k, ci, b; };
static vector<string> words;
static unordered_set<string> pre[6];
static int yidx[128];

vector<Dec> build_decs(int mode) {
    // mode 0: base (d||c, k, q, pad=' ')
    // mode 1: k||c
    // mode 2: k||d
    // mode 3: q||d
    // mode 4: q||c
    // mode 5: k||s[d+3]
    // mode 6: padStart(4, c)
    // mode 7: padStart(4, q)
    // mode 8: padStart(4, k)
    // mode 9: k||(c==s[d+3])
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y_STR[i]] = i;
    vector<Dec> D; D.reserve(310000);
    function<void(string)> rec = [&](string s) {
        int k = 0, q = -1, d = (int)s.size();
        for (int ci = 0; ci < 26; ci++) {
            char c = Y_STR[ci]; string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            Dec dec{}; dec.depth = d; dec.k0 = (k == 0); dec.k = k; dec.ci = ci; dec.b = b;
            dec.el_ex[0] = ci; dec.el_vc[0] = (ci < 6);
            for (int p = 0; p < 4; p++) {
                int sp_idx = p - (4 - d);
                if (sp_idx < 0) {
                    if (mode == 6) { dec.el_ex[1+p] = ci; dec.el_vc[1+p] = (ci < 6); }
                    else if (mode == 7) { dec.el_ex[1+p] = (q < 0 ? 26 : yidx[q]); dec.el_vc[1+p] = (q < 0 ? 1 : (yidx[q] < 6)); }
                    else if (mode == 8) { dec.el_ex[1+p] = 27 + k; dec.el_vc[1+p] = 1; }
                    else { dec.el_ex[1+p] = 26; dec.el_vc[1+p] = 1; }
                } else {
                    int ch = (unsigned char)s[sp_idx];
                    dec.el_ex[1+p] = yidx[ch]; dec.el_vc[1+p] = (yidx[ch] < 6);
                }
            }
            // q (el 5)
            if (q >= 0) { dec.el_ex[5] = yidx[q]; dec.el_vc[5] = (yidx[q] < 6); }
            else if (mode == 3) { dec.el_ex[5] = 27 + d; dec.el_vc[5] = 1; }
            else if (mode == 4) { dec.el_ex[5] = ci; dec.el_vc[5] = (ci < 6); }
            else { dec.el_ex[5] = 26; dec.el_vc[5] = 1; }
            // d||c (el 6)
            if (d < 4) { dec.el_ex[6] = d; dec.el_vc[6] = 1; }
            else { dec.el_ex[6] = 4 + ci; dec.el_vc[6] = (ci < 6); }
            // k (el 7)
            if (k > 0) { dec.el_ex[7] = k; dec.el_vc[7] = 1; }
            else if (mode == 1) { dec.el_ex[7] = 30 + ci; dec.el_vc[7] = (ci < 6); }
            else if (mode == 2) { dec.el_ex[7] = 30 + d; dec.el_vc[7] = 1; }
            else if (mode == 5) {
                if (d == 0) { dec.el_ex[7] = 56; dec.el_vc[7] = 1; }
                else { int ch = (unsigned char)s.back(); dec.el_ex[7] = 30 + yidx[ch]; dec.el_vc[7] = (yidx[ch] < 6); }
            }
            else if (mode == 9) { dec.el_ex[7] = (d > 0 && s.back() == c) ? 31 : 30; dec.el_vc[7] = 1; }
            else { dec.el_ex[7] = 0; dec.el_vc[7] = 1; }

            D.push_back(dec);
            if (b) { if (d < 4) rec(sc); k++; q = c; }
        }
    };
    rec(""); return D;
}

struct Col { vector<int> id; int n = 0; };
Col build_col(const vector<Dec>& D, int code) {
    int dig[8], tmp = code;
    for (int i = 0; i < 8; i++) { dig[i] = tmp % 3; tmp /= 3; }
    Col col; col.id.resize(D.size());
    unordered_map<uint64_t, int> mp; mp.reserve(16384);
    for (size_t i = 0; i < D.size(); i++) {
        uint64_t h = 0;
        for (int e = 0; e < 8; e++) {
            uint64_t v = (dig[e] == 0) ? 0 : (dig[e] == 1 ? (D[i].el_ex[e] + 1) : (D[i].el_vc[e] + 1));
            h = h * 61 + v;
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

double eval_d(const vector<Dec>& D, const vector<const Col*>& cols, const vector<int>& Z) {
    int n = (int)cols.size();
    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j]->n, 0);
    double wts[10][64]; bool init[10] = {};
    double lg[64]; int ix[64];
    double inv_lr = 1.0 / 57.0, nats = 0.0;
    for (size_t i = 0; i < D.size(); i++) {
        const auto& d = D[i]; int sk = d.depth * 2 + d.k0;
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = j / 230.0; }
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
        double er = (b - p) * inv_lr;
        for (int j = 0; j < n; j++) { w[j] -= er * lg[j]; cnt[j][ix[j] + b]++; }
    }
    return nats * INV_LN2 * INV_LOG2_144;
}

int main() {
    ifstream f("/Users/senokay/Works/git/golfhorse/wordle/wordle.txt");
    string w; while (f >> w) { words.push_back(w); for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l)); }
    init_tbl();
    auto D0 = build_decs(0);
    vector<Col> c0; vector<const Col*> p0;
    for (int code : BASE_CODES) c0.push_back(build_col(D0, code));
    for (auto& c : c0) p0.push_back(&c);
    double base = eval_d(D0, p0, BASE_Z);
    cout << "Base: " << fixed << setprecision(3) << base << " B\n\n";

    const char* MN[] = {"base", "k||c (+3B)", "k||d (+3B)", "q||d (+3B)", "q||c (+3B)", "k||s[d+3] (+8B)",
                        "padStart(4,c) (+2B)", "padStart(4,q) (+2B)", "padStart(4,k) (+2B)", "k||(c==s[d+3]) (+11B)"};
    for (int m = 1; m <= 9; m++) {
        auto Dm = build_decs(m);
        vector<Col> cm; vector<const Col*> pm;
        for (int code : BASE_CODES) cm.push_back(build_col(Dm, code));
        for (auto& c : cm) pm.push_back(&c);
        double v0 = eval_d(Dm, pm, BASE_Z);
        // For k||* modes, also test 2-step greedy using dig7=1 or dig7=2 on all 30 contexts!
        double vmut = v0; int bj = -1, bd = 0;
        if (m == 1 || m == 2 || m == 5 || m == 9) {
            for (int j = 0; j < 30; j++) {
                int old_d7 = (BASE_CODES[j] / 2187) % 3;
                for (int nd : {1, 2}) {
                    if (nd == old_d7) continue;
                    int nc = BASE_CODES[j] + (nd - old_d7) * 2187;
                    Col col = build_col(Dm, nc);
                    auto p2 = pm; p2[j] = &col;
                    double v = eval_d(Dm, p2, BASE_Z);
                    if (v < vmut) { vmut = v; bj = j; bd = nd; }
                }
            }
        }
        cout << "  " << setw(24) << left << MN[m]
             << " init=" << showpos << setprecision(2) << (v0 - base)
             << " best1mut=" << (vmut - base) << noshowpos << " B (j=" << bj << ",d7=" << bd << ")\n" << flush;
    }
    return 0;
}
