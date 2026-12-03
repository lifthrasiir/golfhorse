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
#include <algorithm>
using namespace std;

struct Dec {
    string s;
    int c, q, k, b, depth, ci;
    uint32_t sib_mask;
    int has_more;
};

static vector<string> words;
static unordered_set<string> pre[6];
static string Y_str = "uioeaywsfhdrnbltcmpgkjvzxq";
static int yidx[128];
static vector<Dec> D;

void build_decisions(const string& Y) {
    Y_str = Y;
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y[i]] = i;
    D.clear();
    function<void(string)> rec = [&](string s) {
        int k = 0, q = -1;
        uint32_t mask = 0;
        int d = (int)s.size();
        int last_child = -1;
        for (int ci = 0; ci < 26; ci++) if (pre[d + 1].count(s + Y[ci])) last_child = ci;
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci];
            string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            D.push_back({s, c, q, k, b, d, ci, mask, ci < last_child ? 1 : 0});
            if (b) {
                if (d < 4) rec(sc);
                k++; q = c; mask |= (1u << ci);
            }
        }
    };
    rec("");
}

int js_vowel(int x) {
    if (x < 0) return 1;
    return yidx[x] < 6 ? 1 : 0;
}

struct Col {
    vector<int> id;
    int n = 0;
};

// Right-aligned family with `padStart(4, ' ')` + depth mode `dm`:
// dm = 0: depth-independent (no depth in key)
// dm = 1: exact depth (0..4)
// dm = 2: is_final (depth == 4 ? 1 : 0)
// sp has 7 digits for [c, q, k, prev4, prev3, prev2, prev1] (matching padStart(4) order: p0,p1,p2,p3 at depth 4!)
Col make_col_ra(const string& sp, int dm) {
    Col col;
    col.id.resize(D.size());
    unordered_map<string, int> mp;
    mp.reserve(8192);
    string key;
    key.reserve(32);
    for (size_t i = 0; i < D.size(); i++) {
        const auto& d = D[i];
        string ps = string(4 - d.depth, ' ') + d.s; // padStart(4, ' ')
        int el[7] = {d.c, d.q, d.k, (unsigned char)ps[0], (unsigned char)ps[1], (unsigned char)ps[2], (unsigned char)ps[3]};
        key.clear();
        if (dm == 1) { key += (char)('0' + d.depth); key += ','; }
        else if (dm == 2) { key += (d.depth == 4 ? '1' : '0'); key += ','; }
        for (int j = 0; j < 7; j++) {
            int g = sp[j] - '0';
            int x = el[j];
            if (g == 0) {
                if (j == 1 && x == -1) key += "U";
                else if (j == 2) key += to_string(x);
                else key += (char)x;
            } else if (g == 1) {
                if (j == 1 && x == -1) key += "1";
                else if (j == 2) key += "1";
                else if (x == ' ') key += "2"; // distinct from vowel/consonant? Wait: in JS Y.search(' ') == -1 < 6 == true (1)!
                else key += (yidx[x] < 6 ? "1" : "0");
            }
            key += ',';
        }
        auto it = mp.find(key);
        int id = (it == mp.end()) ? (mp[key] = (int)mp.size()) : it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size();
    return col;
}

// Exact JS `Y.search(' ') < 6` == true (1), `Y.search('_') < 6` == true (1)
Col make_col_ra_js(const string& sp, int dm) {
    Col col;
    col.id.resize(D.size());
    unordered_map<string, int> mp;
    mp.reserve(8192);
    string key;
    key.reserve(32);
    for (size_t i = 0; i < D.size(); i++) {
        const auto& d = D[i];
        string ps = string(4 - d.depth, ' ') + d.s;
        int el[7] = {d.c, d.q, d.k, (unsigned char)ps[0], (unsigned char)ps[1], (unsigned char)ps[2], (unsigned char)ps[3]};
        key.clear();
        if (dm == 1) { key += (char)('0' + d.depth); key += ','; }
        else if (dm == 2) { key += (d.depth == 4 ? '1' : '0'); key += ','; }
        for (int j = 0; j < 7; j++) {
            int g = sp[j] - '0';
            int x = el[j];
            if (g == 0) {
                if (j == 1 && x == -1) key += "U";
                else if (j == 2) key += to_string(x);
                else key += (char)x;
            } else if (g == 1) {
                if (j == 1 && x == -1) key += "1";
                else if (j == 2) key += "1";
                else if (x == ' ') key += "1"; // exact JS Y.search(' ') < 6 == true!
                else key += (yidx[x] < 6 ? "1" : "0");
            }
            key += ',';
        }
        auto it = mp.find(key);
        int id = (it == mp.end()) ? (mp[key] = (int)mp.size()) : it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size();
    return col;
}

Col make_col_old(const string& sp) {
    Col col;
    col.id.resize(D.size());
    unordered_map<string, int> mp;
    mp.reserve(8192);
    string key;
    key.reserve(32);
    for (size_t i = 0; i < D.size(); i++) {
        const auto& d = D[i];
        int el[7]; int len = 3 + d.depth;
        el[0] = d.c; el[1] = d.q; el[2] = d.k;
        for (int p = 0; p < d.depth; p++) el[3 + p] = (unsigned char)d.s[p];
        key.clear();
        for (int j = 0; j < len; j++) {
            int g = sp[j] - '0'; int x = el[j];
            if (g == 0) {
                if (j == 1 && x == -1) key += "U";
                else if (j == 2) key += to_string(x);
                else key += (char)x;
            } else if (g == 1) {
                if (j == 1 && x == -1) key += "1";
                else if (j == 2) key += "1";
                else key += (yidx[x] < 6 ? "1" : "0");
            }
            key += ',';
        }
        auto it = mp.find(key);
        int id = (it == mp.end()) ? (mp[key] = (int)mp.size()) : it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size();
    return col;
}

double eval_cols(const vector<Col>& cols, const vector<int>& Z, double lr = 59.0, double w0d = 266.0, array<double, 5>* by_depth = nullptr) {
    int n = (int)cols.size();
    vector<vector<double>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j].n, 0.0);
    vector<double> I(n), A1(n), W0(n);
    for (int j = 0; j < n; j++) {
        int z = Z[j];
        I[j] = pow(2.0, 1.0 - (z % 11));
        A1[j] = pow(0.9, z) * 227.0;
        W0[j] = j / w0d;
    }
    double wts[10][64]; bool init[10] = {};
    double lg[64]; int ix[64];
    double bits = 0.0;
    if (by_depth) by_depth->fill(0.0);
    for (size_t i = 0; i < D.size(); i++) {
        int sk = D[i].depth * 2 + (D[i].k == 0);
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
        double* w = wts[sk];
        double t = 1.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j].id[i]; ix[j] = k;
            double y = (cnt[j][k] * I[j] + 0.2) / (cnt[j][k + 1] + A1[j]);
            lg[j] = 1.0 - pow(y, -0.1);
            t *= pow(y, w[j]);
        }
        double p = 1.0 / (1.0 + t);
        int b = D[i].b;
        double c = -log2(b ? p : 1.0 - p);
        bits += c;
        if (by_depth) (*by_depth)[D[i].depth] += c / log2(144.0);
        double er = (b - p) / lr;
        for (int j = 0; j < n; j++) { w[j] -= er * lg[j]; cnt[j][ix[j] + b] += 1.0; }
    }
    return bits / log2(144.0);
}

int main() {
    ifstream f("wordle/wordle.txt");
    string w;
    while (f >> w) {
        words.push_back(w);
        for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l));
    }
    build_decisions(Y_str);

    vector<string> feats = {
        "0222221","0222211","2222200","0121210","2222002","0222220","0221110","0222111","0220100","1220002",
        "1221012","0022200","0121100","0221011","0001010","2222001","0022221","0222000","1221100","0220122",
        "0202101","0021111","1220000","0201120","2220022","0222200","0220010","0022210","0221000"
    };
    vector<int> Z = {
        3,27,3,48,0,124,80,125,70,22,114,44,69,80,68,69,81,73,83,69,56,58,57,46,80,80,71,56,57
    };

    // 1. Compare OLD left-aligned vs PURE RIGHT-ALIGNED (NO depth digit, padStart(4)!) vs RIGHT-ALIGNED + depth digit!
    vector<Col> old_cols, ra0_cols, ra0js_cols, ra1_cols, ra2_cols;
    for (auto& sp : feats) {
        old_cols.push_back(make_col_old(sp));
        ra0_cols.push_back(make_col_ra(sp, 0));
        ra0js_cols.push_back(make_col_ra_js(sp, 0));
        ra1_cols.push_back(make_col_ra_js(sp, 1));
        ra2_cols.push_back(make_col_ra_js(sp, 2));
    }
    auto show = [&](const string& name, const vector<Col>& cols, const vector<int>& zz, double lr = 59.0) {
        array<double, 5> bd;
        double v = eval_cols(cols, zz, lr, 266.0, &bd);
        cout << setw(42) << left << name << " total=" << fixed << setprecision(2) << v
             << "  [d0=" << bd[0] << " d1=" << bd[1] << " d2=" << bd[2] << " d3=" << bd[3] << " d4=" << bd[4] << "]" << endl;
    };

    cout << "=== 1. SAME 29 FEATURES, CHANGING ONLY ALIGNMENT! ===" << endl;
    show("OLD left-aligned [...s] (baseline)", old_cols, Z);
    show("NEW padStart(4) NO depth (exact JS)", ra0js_cols, Z);
    show("NEW padStart(4) NO depth (pad='2')", ra0_cols, Z);
    show("NEW padStart(4) + exact depth", ra1_cols, Z);
    show("NEW padStart(4) + is_final(d==4)", ra2_cols, Z);
    for (double lr : {40.0, 50.0, 59.0, 70.0, 85.0}) {
        show("NEW padStart(4) NO depth JS lr=" + to_string((int)lr), ra0js_cols, Z, lr);
    }

    // 2. What about OLD + di2 + di3 breakdown by depth?
    cout << "\n=== 2. OLD + di2 + di3 depth breakdown ===" << endl;
    {
        auto c2 = old_cols; auto z2 = Z;
        c2.push_back(make_col_ra_js("0222220", 0)); z2.push_back(95); // c, prev1
        c2.push_back(make_col_ra_js("0222200", 0)); z2.push_back(95); // c, prev2, prev1
        show("OLD + di2 + di3", c2, z2);
    }

    // 3. Test MIXING depth-shared and depth-specific in padStart(4)!
    // Simply check flipping EACH of the 29 features in ra1_cols from dm=1 to dm=0 (or dm=2)!
    cout << "\n=== 3. Greedy flip dm in {0, 1, 2} on the 29 padStart(4) features ===" << endl;
    {
        vector<int> dm(29, 0);
        vector<Col> cur = ra0js_cols;
        double best = eval_cols(cur, Z);
        cout << "Start (all dm=0): " << fixed << setprecision(2) << best << endl;
        for (int pass = 0; pass < 3; pass++) {
            bool chg = false;
            for (int j = 0; j < 29; j++) {
                int best_m = dm[j];
                for (int m : {0, 1, 2}) {
                    if (m == dm[j]) continue;
                    Col save = cur[j];
                    cur[j] = (m == 0 ? ra0js_cols[j] : m == 1 ? ra1_cols[j] : ra2_cols[j]);
                    double v = eval_cols(cur, Z);
                    if (v < best - 0.05) {
                        best = v; best_m = m; chg = true;
                    } else {
                        cur[j] = save;
                    }
                }
                if (best_m != dm[j]) {
                    dm[j] = best_m;
                    cur[j] = (best_m == 0 ? ra0js_cols[j] : best_m == 1 ? ra1_cols[j] : ra2_cols[j]);
                }
            }
            if (!chg) break;
        }
        array<double, 5> bd;
        double v = eval_cols(cur, Z, 59.0, 266.0, &bd);
        cout << "After greedy dm flip: total=" << v << " [d0=" << bd[0] << " d1=" << bd[1] << " d2=" << bd[2] << " d3=" << bd[3] << " d4=" << bd[4] << "]" << endl;
        cout << "dm="; for (int m : dm) cout << m; cout << endl;
    }

    // 4. Test STOP-bit trie coding (oracle upper bound: how much is tail0 vs STOP-bit entropy?)
    cout << "\n=== 4. STOP-bit Trie Coding Analysis ===" << endl;
    {
        // Current model's exact cost on:
        // (a) decisions up to and including last child
        // (b) trailing zeros after last child
        // Compare with: predicting has_more at every b==1 decision using simple count context (depth, ci, k, p_last)!
        int n = (int)old_cols.size();
        vector<vector<double>> cnt(n);
        for (int j = 0; j < n; j++) cnt[j].assign(2 * old_cols[j].n, 0.0);
        vector<double> I(n), A1(n), W0(n);
        for (int j = 0; j < n; j++) {
            int z = Z[j]; I[j] = pow(2.0, 1.0 - (z % 11)); A1[j] = pow(0.9, z) * 227.0; W0[j] = j / 266.0;
        }
        double wts[10][64]; bool init[10] = {};
        double lg[64]; int ix[64];
        double active_bits = 0.0, tail_bits = 0.0;
        // Also measure simple stop-bit cost at b==1 (when ci < 25)
        unordered_map<string, array<double, 2>> stop_cnt;
        double stop_bits = 0.0;
        int stop_decs = 0;
        for (size_t i = 0; i < D.size(); i++) {
            const auto& d = D[i];
            int sk = d.depth * 2 + (d.k == 0);
            if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
            double* w = wts[sk];
            double t = 1.0;
            for (int j = 0; j < n; j++) {
                int k = old_cols[j].id[i]; ix[j] = k;
                double y = (cnt[j][k] * I[j] + 0.2) / (cnt[j][k + 1] + A1[j]);
                lg[j] = 1.0 - pow(y, -0.1);
                t *= pow(y, w[j]);
            }
            double p = 1.0 / (1.0 + t);
            int b = d.b;
            double c = -log2(b ? p : 1.0 - p);
            if (!b && !d.has_more && d.k > 0) tail_bits += c;
            else active_bits += c;
            if (b && d.ci < 25) {
                string key = to_string(d.depth) + "," + to_string(d.ci) + "," + to_string(min(d.k, 3));
                auto& sc = stop_cnt[key];
                double ps = (sc[1] + 0.5) / (sc[0] + sc[1] + 1.0);
                stop_bits -= log2(d.has_more ? ps : 1.0 - ps);
                sc[d.has_more] += 1.0;
                stop_decs++;
            }
            double er = (b - p) / 59.0;
            for (int j = 0; j < n; j++) { w[j] -= er * lg[j]; cnt[j][ix[j] + b] += 1.0; }
        }
        cout << "  active_bits=" << active_bits / log2(144.0) << " B, tail_bits=" << tail_bits / log2(144.0)
             << " B, naive_stop_bits=" << stop_bits / log2(144.0) << " B (for " << stop_decs << " stop decisions)" << endl;
    }

    // 5. Per-(depth, !k, c) bias & additive weight on padStart(4) NO-depth!
    cout << "\n=== 5. Combining padStart(4) NO-depth + Additive Fine Weights ===" << endl;
    for (int fmode : {0, 1, 2}) { // 0: (d, c), 1: (d, V(c)), 2: (d, !k, c)
        for (double flr : {100.0, 180.0, 300.0}) {
            int n = (int)ra0js_cols.size();
            vector<vector<double>> cnt(n);
            for (int j = 0; j < n; j++) cnt[j].assign(2 * ra0js_cols[j].n, 0.0);
            vector<double> I(n), A1(n), W0(n);
            for (int j = 0; j < n; j++) {
                int z = Z[j]; I[j] = pow(2.0, 1.0 - (z % 11)); A1[j] = pow(0.9, z) * 227.0; W0[j] = j / 266.0;
            }
            double wts[10][64]; bool init[10] = {};
            int nf = (fmode == 0) ? 130 : (fmode == 1 ? 10 : 260);
            vector<array<double, 64>> wf(nf);
            for (auto& a : wf) a.fill(0.0);
            double lg[64]; int ix[64];
            double bits = 0.0;
            for (size_t i = 0; i < D.size(); i++) {
                const auto& d = D[i];
                int sk = d.depth * 2 + (d.k == 0);
                if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
                int fk = (fmode == 0) ? (d.depth * 26 + d.ci) : (fmode == 1 ? (d.depth * 2 + js_vowel(d.c)) : (sk * 26 + d.ci));
                double t = 1.0;
                for (int j = 0; j < n; j++) {
                    int k = ra0js_cols[j].id[i]; ix[j] = k;
                    double y = (cnt[j][k] * I[j] + 0.2) / (cnt[j][k + 1] + A1[j]);
                    lg[j] = 1.0 - pow(y, -0.1);
                    t *= pow(y, wts[sk][j] + wf[fk][j]);
                }
                double p = 1.0 / (1.0 + t);
                int b = d.b;
                bits -= log2(b ? p : 1.0 - p);
                double er = (b - p) / 59.0;
                double fer = (b - p) / flr;
                for (int j = 0; j < n; j++) {
                    wts[sk][j] -= er * lg[j];
                    wf[fk][j] -= fer * lg[j];
                    cnt[j][ix[j] + b] += 1.0;
                }
            }
            cout << "  padStart(4) + add_wt fmode=" << fmode << " flr=" << flr << " -> " << fixed << setprecision(2) << bits / log2(144.0) << endl;
        }
    }

    return 0;
}
