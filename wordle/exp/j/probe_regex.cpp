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

// Exact replica of exp/j/st_d1.json (9,924 B entry, DMODE=1: d||c!)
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
            Dec dec{}; dec.s = s; dec.depth = d; dec.k0 = (k == 0); dec.k = k; dec.ci = ci; dec.b = b;
            dec.el_ex[0] = ci; dec.el_vc[0] = (ci < 6);
            for (int p = 0; p < 4; p++) {
                int sp_idx = p - (4 - d);
                if (sp_idx < 0) { dec.el_ex[1+p] = 26; dec.el_vc[1+p] = 1; }
                else { int ch = (unsigned char)s[sp_idx]; dec.el_ex[1+p] = yidx[ch]; dec.el_vc[1+p] = (yidx[ch] < 6); }
            }
            dec.el_ex[5] = (q < 0 ? 26 : yidx[q]);
            dec.el_vc[5] = (q < 0 ? 1 : (yidx[q] < 6));
            // DMODE=1: d||c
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

Col build_col(int code, const vector<int>* xvals = nullptr) {
    int dig[8], tmp = code;
    for (int i = 0; i < 8; i++) { dig[i] = tmp % 3; tmp /= 3; }
    Col col; col.id.resize(N_DEC);
    unordered_map<uint64_t, int> mp; mp.reserve(16384);
    for (int i = 0; i < N_DEC; i++) {
        uint64_t h = xvals ? (uint64_t)((*xvals)[i] + 10) : 0;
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
        base_w0.push_back(j / BASE_W0D);
        base_lrs.push_back(1.0 / BASE_LR);
    }
    for (auto& c : base_cols) cptr.push_back(&c);
    double base = eval_fast(cptr, BASE_Z, base_w0, base_lrs);
    cout << "DMODE=1 (st_d1.json) Baseline: " << fixed << setprecision(4) << base << " B\n\n";

    auto test_9th = [&](const string& name, int code_b, function<int(const Dec&)> fn) {
        vector<int> xv(N_DEC);
        for (int i = 0; i < N_DEC; i++) xv[i] = fn(D[i]);
        vector<Col> mut_cols(30);
        {
            atomic<int> nxt(0); vector<thread> ts;
            for (int t = 0; t < 8; t++) ts.emplace_back([&]{
                while (true) { int j = nxt.fetch_add(1); if (j >= 30) break; mut_cols[j] = build_col(BASE_CODES[j], &xv); }
            });
            for (auto& t : ts) t.join();
        }
        auto cp = cptr; auto Z = BASE_Z;
        vector<bool> used(30, false);
        double cur = base; int t_extra = 0, n_mut = 0;
        for (int step = 0; step < 6; step++) {
            vector<double> sc(30, 1e9); vector<int> bz(30, 0);
            atomic<int> nxt(0); vector<thread> ts;
            for (int t = 0; t < 8; t++) ts.emplace_back([&]{
                while (true) {
                    int j = nxt.fetch_add(1); if (j >= 30) break;
                    if (used[j]) continue;
                    auto cp2 = cp; cp2[j] = &mut_cols[j];
                    auto Z2 = Z;
                    double bv = eval_fast(cp2, Z2, base_w0, base_lrs); int bestz = Z[j];
                    for (int dz : {-8, 8}) {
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
            int best_j = -1; double best_v = cur - 1.2;
            for (int j = 0; j < 30; j++) if (!used[j] && sc[j] < best_v) { best_v = sc[j]; best_j = j; }
            if (best_j < 0) break;
            used[best_j] = true; cp[best_j] = &mut_cols[best_j]; Z[best_j] = bz[best_j];
            int old_len = BASE_CODES[best_j] < 128 ? 1 : (BASE_CODES[best_j] < 2048 ? 2 : 3);
            t_extra += (3 - old_len); n_mut++; cur = best_v;
        }
        cout << "  " << setw(28) << left << name
             << " | data=" << showpos << setw(6) << setprecision(2) << (cur - base) << noshowpos
             << " | T+=" << setw(2) << t_extra << " code+=" << setw(2) << code_b
             << " | naive_NET=" << showpos << setw(6) << (cur - base + t_extra + code_b) << noshowpos
             << " B (" << n_mut << " muts)\n" << flush;
    };

    cout << "=== REPEAT / REGEX / SHORT-JS 9TH ELEMENTS ON st_d1.json ===\n";
    // 1. (s+c).search(/(.)\1/)
    test_9th("(s+c).search(/(.)\\1/)", 22, [](const Dec& d){
        string sc = d.s + Y_STR[d.ci];
        for (int i = 0; i + 1 < (int)sc.size(); i++) if (sc[i] == sc[i+1]) return i;
        return -1;
    });
    // 2. /(.)\1/.test(s+c)
    test_9th("/(.)\\1/.test(s+c)", 18, [](const Dec& d){
        string sc = d.s + Y_STR[d.ci];
        for (int i = 0; i + 1 < (int)sc.size(); i++) if (sc[i] == sc[i+1]) return 1;
        return 0;
    });
    // 3. /(.)\1/.exec(s+c) -> exact doubled letter!
    test_9th("/(.)\\1/.exec(s+c)", 18, [](const Dec& d){
        string sc = d.s + Y_STR[d.ci];
        for (int i = 0; i + 1 < (int)sc.size(); i++) if (sc[i] == sc[i+1]) return (int)(sc[i] - 'a') + 1;
        return 0;
    });
    // 4. s.search(/(.)\1/)
    test_9th("s.search(/(.)\\1/)", 18, [](const Dec& d){
        for (int i = 0; i + 1 < (int)d.s.size(); i++) if (d.s[i] == d.s[i+1]) return i;
        return -1;
    });
    // 5. /(.)\1/.test(s)
    test_9th("/(.)\\1/.test(s)", 16, [](const Dec& d){
        for (int i = 0; i + 1 < (int)d.s.size(); i++) if (d.s[i] == d.s[i+1]) return 1;
        return 0;
    });
    // 6. c==s[d+3]
    test_9th("c==s[d+3]", 10, [](const Dec& d){
        return (d.depth > 0 && d.s.back() == Y_STR[d.ci]) ? 1 : 0;
    });
    // 7. s[d+2]==s[d+3]
    test_9th("s[d+2]==s[d+3]", 14, [](const Dec& d){
        return (d.depth >= 2 && d.s[d.depth-2] == d.s[d.depth-1]) ? 1 : 0;
    });
    // 8. (s+c).search(/(.).?\1/) -> AA or ABA position
    test_9th("(s+c).search(/(.).?\\1/)", 24, [](const Dec& d){
        string sc = d.s + Y_STR[d.ci];
        for (int i = 0; i < (int)sc.size(); i++) {
            if (i + 1 < (int)sc.size() && sc[i] == sc[i+1]) return i;
            if (i + 2 < (int)sc.size() && sc[i] == sc[i+2]) return i;
        }
        return -1;
    });
    // 9. (s+c).search(/(.).*\1/) -> any repeat pos in s+c
    test_9th("(s+c).search(/(.).*\\1/)", 24, [](const Dec& d){
        string sc = d.s + Y_STR[d.ci];
        for (int i = 0; i < (int)sc.size(); i++)
            for (int j = i + 1; j < (int)sc.size(); j++)
                if (sc[i] == sc[j]) return i;
        return -1;
    });
    // 10. /(.).?\1/.test(s+c)
    test_9th("/(.).?\\1/.test(s+c)", 20, [](const Dec& d){
        string sc = d.s + Y_STR[d.ci];
        for (int i = 0; i < (int)sc.size(); i++) {
            if (i + 1 < (int)sc.size() && sc[i] == sc[i+1]) return 1;
            if (i + 2 < (int)sc.size() && sc[i] == sc[i+2]) return 1;
        }
        return 0;
    });
    // 11. /(.).*\1/.test(s+c)
    test_9th("/(.).*\\1/.test(s+c)", 20, [](const Dec& d){
        string sc = d.s + Y_STR[d.ci];
        for (int i = 0; i < (int)sc.size(); i++)
            for (int j = i + 1; j < (int)sc.size(); j++)
                if (sc[i] == sc[j]) return 1;
        return 0;
    });
    // 12. (s+c).match(/(.)\1/g) -> exact list of doubles (length + letters)
    test_9th("(s+c).match(/(.)\\1/g)", 22, [](const Dec& d){
        string sc = d.s + Y_STR[d.ci];
        int h = 0;
        for (int i = 0; i + 1 < (int)sc.size(); ) {
            if (sc[i] == sc[i+1]) { h = h * 27 + (sc[i] - 'a' + 1); i += 2; }
            else i++;
        }
        return h;
    });
    // 13. c==s[d+2] (ABA ending in c)
    test_9th("c==s[d+2]", 10, [](const Dec& d){
        return (d.depth >= 2 && d.s[d.depth-2] == Y_STR[d.ci]) ? 1 : 0;
    });
    // 14. c==s[0]
    test_9th("c==s[0]", 8, [](const Dec& d){
        return (d.depth >= 1 && d.s[0] == Y_STR[d.ci]) ? 1 : 0;
    });
    // 15. (s+c).split(c).length -> count of c in s+c (1,2,3)
    test_9th("s.split(c).length", 18, [](const Dec& d){
        int cnt = 0; for (char ch : d.s) if (ch == Y_STR[d.ci]) cnt++;
        return cnt;
    });
    // 16. c==s[d+3] || s[d+2]==s[d+3] (adjacent double in last 3 chars!)
    test_9th("c==s[d+3]|s[d+2]==s[d+3]", 25, [](const Dec& d){
        int a = (d.depth > 0 && d.s.back() == Y_STR[d.ci]);
        int b = (d.depth >= 2 && d.s[d.depth-2] == d.s[d.depth-1]);
        return a | b;
    });

    return 0;
}
