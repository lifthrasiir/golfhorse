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
        int k = 0, q = -1, d = (int)s.size();
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci];
            string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            D.push_back({s, c, q, k, b, d, ci});
            if (b) { if (d < 4) rec(sc); k++; q = c; }
        }
    };
    rec("");
}

struct Col { vector<int> id; int n = 0; };

Col make_col_ps(const string& sp, int dm) {
    Col col; col.id.resize(D.size());
    unordered_map<string, int> mp; mp.reserve(8192);
    string key; key.reserve(32);
    for (size_t i = 0; i < D.size(); i++) {
        const auto& d = D[i];
        string ps = string(4 - d.depth, ' ') + d.s;
        int el[7] = {d.c, d.q, d.k, (unsigned char)ps[0], (unsigned char)ps[1], (unsigned char)ps[2], (unsigned char)ps[3]};
        key.clear();
        if (dm == 1) { key += (char)('0' + d.depth); key += ','; }
        else if (dm == 2) { key += (d.depth == 4 ? '1' : '0'); key += ','; }
        for (int j = 0; j < 7; j++) {
            int g = sp[j] - '0'; int x = el[j];
            if (g == 0) {
                if (j == 1 && x == -1) key += "U";
                else if (j == 2) key += to_string(x);
                else key += (char)x;
            } else if (g == 1) {
                if (j == 1 && x == -1) key += "1";
                else if (j == 2) key += "1";
                else if (x == ' ') key += "1";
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

double eval_add(const vector<Col>& cols, const vector<int>& Z, double lr, double flr, int fmode, bool same_init = false) {
    int n = (int)cols.size();
    vector<vector<double>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j].n, 0.0);
    vector<double> I(n), A1(n), W0(n);
    for (int j = 0; j < n; j++) {
        int z = Z[j]; I[j] = pow(2.0, 1.0 - (z % 11)); A1[j] = pow(0.9, z) * 227.0; W0[j] = j / 266.0;
    }
    double wts[10][64]; bool init[10] = {};
    int nf = 300;
    vector<array<double, 64>> wf(nf);
    vector<bool> finit(nf, false);
    for (auto& a : wf) a.fill(0.0);
    double lg[64]; int ix[64];
    double bits = 0.0;
    for (size_t i = 0; i < D.size(); i++) {
        const auto& d = D[i];
        int sk = d.depth * 2 + (d.k == 0);
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = same_init ? W0[j]*0.5 : W0[j]; }
        int fk = 0;
        if (fmode == 0) fk = d.depth * 26 + d.ci;          // (d, c)
        else if (fmode == 1) fk = sk * 26 + d.ci;          // (d, !k, c)
        else if (fmode == 2) fk = d.ci;                    // (c)
        else if (fmode == 3) fk = (d.k == 0) * 26 + d.ci;  // (!k, c)
        else if (fmode == 4) fk = d.depth * 26 + (d.depth ? yidx[(unsigned char)d.s.back()] : 0); // (d, prev1)
        else if (fmode == 5) fk = d.depth * 10 + min(d.k, 9); // (d, k)
        else if (fmode == 6) fk = (d.depth == 4 ? 1 : 0) * 26 + d.ci; // (is_final, c)
        else if (fmode == 7) fk = d.depth * 26 + (d.q < 0 ? 0 : yidx[d.q]); // (d, q)
        if (!finit[fk]) { finit[fk] = true; if (same_init) for (int j = 0; j < n; j++) wf[fk][j] = W0[j]*0.5; }
        double logt = 0.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j].id[i]; ix[j] = k;
            double y = (cnt[j][k] * I[j] + 0.2) / (cnt[j][k + 1] + A1[j]);
            lg[j] = 1.0 - pow(y, -0.1);
            logt += (wts[sk][j] + wf[fk][j]) * log(y);
        }
        double p = 1.0 / (1.0 + exp(logt));
        int b = d.b;
        bits -= log2(b ? p : 1.0 - p);
        double er = (b - p) / lr;
        double fer = (b - p) / flr;
        for (int j = 0; j < n; j++) {
            wts[sk][j] -= er * lg[j];
            wf[fk][j] -= fer * lg[j];
            cnt[j][ix[j] + b] += 1.0;
        }
    }
    return bits / log2(144.0);
}

int main() {
    ifstream f("wordle/wordle.txt");
    string w;
    while (f >> w) { words.push_back(w); for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l)); }
    build_decisions(Y_str);

    vector<string> feats = {
        "0222221","0222211","2222200","0121210","2222002","0222220","0221110","0222111","0220100","1220002",
        "1221012","0022200","0121100","0221011","0001010","2222001","0022221","0222000","1221100","0220122",
        "0202101","0021111","1220000","0201120","2220022","0222200","0220010","0022210","0221000"
    };
    vector<int> Z = {
        3,27,3,48,0,124,80,125,70,22,114,44,69,80,68,69,81,73,83,69,56,58,57,46,80,80,71,56,57
    };
    // Use the dm from probe3: "10020211110011011000010010120"
    string dms = "10020211110011011000010010120";
    vector<Col> cols;
    for (int j = 0; j < 29; j++) cols.push_back(make_col_ps(feats[j], dms[j] - '0'));

    const char* fnames[] = {"(d,c)", "(d,!k,c)", "(c)", "(!k,c)", "(d,prev1)", "(d,k)", "(d==4,c)", "(d,q)"};
    for (int fm = 0; fm < 8; fm++) {
        double best = 1e9, blr = 0, bflr = 0;
        for (double lr : {59.0, 80.0, 110.0}) {
            for (double flr : {59.0, 80.0, 110.0, 150.0}) {
                double v = eval_add(cols, Z, lr, flr, fm);
                if (v < best) { best = v; blr = lr; bflr = flr; }
            }
        }
        double vsame = eval_add(cols, Z, 80.0, 80.0, fm, true);
        double vsame2 = eval_add(cols, Z, 100.0, 100.0, fm, true);
        cout << setw(12) << left << fnames[fm]
             << " best=" << fixed << setprecision(2) << best << " (lr=" << blr << ",flr=" << bflr << ")"
             << " same_lr80=" << vsame << " same_lr100=" << vsame2 << endl;
    }
    return 0;
}
