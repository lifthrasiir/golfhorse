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
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci];
            string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            D.push_back({s, c, q, k, b, d, ci, mask});
            if (b) {
                if (d < 4) rec(sc);
                k++; q = c; mask |= (1u << ci);
            }
        }
    };
    rec("");
}

struct Col {
    vector<int> id;
    int n = 0;
};

// Right-aligned with r = reversed(s) (r[0]=prev1, r[1]=prev2, r[2]=prev3, r[3]=prev4, missing=-1)
// Exact JS: `x && Y.search(x) < 6` gives:
//   missing (-1) -> "" (2)
//   vowel (yidx<6) -> "1"
//   consonant (yidx>=6) -> "0"
// dm: 0 = no depth, 1 = exact depth (0..4), 2 = is_final (d==4)
// sp: 7 digits [c, q, k, prev4, prev3, prev2, prev1]
Col make_col_r(const string& sp, int dm) {
    Col col;
    col.id.resize(D.size());
    unordered_map<string, int> mp;
    mp.reserve(8192);
    string key;
    key.reserve(32);
    for (size_t i = 0; i < D.size(); i++) {
        const auto& d = D[i];
        int r[4] = {-1, -1, -1, -1};
        for (int p = 0; p < d.depth; p++) r[p] = (unsigned char)d.s[d.depth - 1 - p];
        // Match sp ordering [c, q, k, prev4(r3), prev3(r2), prev2(r1), prev1(r0)]
        int el[7] = {d.c, d.q, d.k, r[3], r[2], r[1], r[0]};
        key.clear();
        if (dm == 1) { key += (char)('0' + d.depth); key += ','; }
        else if (dm == 2) { key += (d.depth == 4 ? '1' : '0'); key += ','; }
        for (int j = 0; j < 7; j++) {
            int g = sp[j] - '0';
            int x = el[j];
            if (g == 0) {
                if (x == -1) key += ""; // undefined -> ""
                else if (j == 2) key += to_string(x);
                else key += (char)x;
            } else if (g == 1) {
                if (x == -1) key += ""; // x && ... -> undefined -> ""
                else if (j == 2) key += (x == 0 ? "" : "1"); // k && Y.search(k)<6: 0 -> "0", >0 -> "true"!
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

Col make_custom_col(function<string(const Dec&)> fn) {
    Col col;
    col.id.resize(D.size());
    unordered_map<string, int> mp;
    mp.reserve(8192);
    for (size_t i = 0; i < D.size(); i++) {
        string k = fn(D[i]);
        auto it = mp.find(k);
        int id = (it == mp.end()) ? (mp[k] = (int)mp.size()) : it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size();
    return col;
}

double eval_cols(const vector<Col>& cols, const vector<int>& Z, const vector<double>& W0, double lr = 59.0, int add_fmode = -1, double flr = 200.0, double bias_lr = 0.0, int bias_mode = 0) {
    int n = (int)cols.size();
    vector<vector<double>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j].n, 0.0);
    vector<double> I(n), A1(n);
    for (int j = 0; j < n; j++) {
        int z = Z[j];
        I[j] = pow(2.0, 1.0 - (z % 11));
        A1[j] = pow(0.9, z) * 227.0;
    }
    double wts[10][64]; bool init[10] = {};
    vector<array<double, 64>> wf(260);
    for (auto& a : wf) a.fill(0.0);
    vector<double> bias(260, 0.0);
    double lg[64]; int ix[64];
    double bits = 0.0;
    for (size_t i = 0; i < D.size(); i++) {
        const auto& d = D[i];
        int sk = d.depth * 2 + (d.k == 0);
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
        int fk = 0;
        if (add_fmode == 0) fk = d.depth * 26 + d.ci;
        else if (add_fmode == 1) fk = d.depth * 2 + (yidx[d.c] < 6);
        else if (add_fmode == 2) fk = sk * 26 + d.ci;
        else if (add_fmode == 3) fk = d.depth * 4 + (d.k == 0) * 2 + (yidx[d.c] < 6);
        int bk = (bias_mode == 0) ? (d.depth * 26 + d.ci) : (sk * 26 + d.ci);

        double logt = (bias_lr > 0 ? bias[bk] : 0.0);
        for (int j = 0; j < n; j++) {
            int k = cols[j].id[i]; ix[j] = k;
            double y = (cnt[j][k] * I[j] + 0.2) / (cnt[j][k + 1] + A1[j]);
            lg[j] = 1.0 - pow(y, -0.1);
            double w = wts[sk][j] + (add_fmode >= 0 ? wf[fk][j] : 0.0);
            logt += w * log(y);
        }
        double p = 1.0 / (1.0 + exp(logt));
        int b = d.b;
        bits -= log2(b ? p : 1.0 - p);
        double er = (b - p) / lr;
        double fer = (b - p) / flr;
        if (bias_lr > 0) bias[bk] -= (b - p) * bias_lr;
        for (int j = 0; j < n; j++) {
            wts[sk][j] -= er * lg[j];
            if (add_fmode >= 0) wf[fk][j] -= fer * lg[j];
            cnt[j][ix[j] + b] += 1.0;
        }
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
    vector<double> W0(29);
    for (int j = 0; j < 29; j++) W0[j] = j / 266.0;

    // 1. Test `x && Y.search(x) < 6` with r = reversed(s) (NO depth digit vs greedy dm in {0, 1})!
    vector<Col> r0, r1, r2;
    for (auto& sp : feats) {
        r0.push_back(make_col_r(sp, 0));
        r1.push_back(make_col_r(sp, 1));
        r2.push_back(make_col_r(sp, 2));
    }
    cout << "=== 1. Right-aligned r (x&&V(x)) ===" << endl;
    cout << "  r all dm=0 (ZERO depth digit!): " << fixed << setprecision(2) << eval_cols(r0, Z, W0) << endl;
    cout << "  r all dm=1 (exact depth):       " << eval_cols(r1, Z, W0) << endl;
    cout << "  r all dm=2 (is_final):          " << eval_cols(r2, Z, W0) << endl;

    // Greedy flip dm in {0, 1} ONLY (2-state depth flag!)
    vector<int> dm01(29, 0);
    vector<Col> cur = r0;
    double best = eval_cols(cur, Z, W0);
    for (int pass = 0; pass < 3; pass++) {
        for (int j = 0; j < 29; j++) {
            int alt = 1 - dm01[j];
            Col sv = cur[j];
            cur[j] = alt ? r1[j] : r0[j];
            double v = eval_cols(cur, Z, W0);
            if (v < best - 0.05) { best = v; dm01[j] = alt; }
            else cur[j] = sv;
        }
    }
    cout << "  r greedy dm in {0,1}:           " << best << " (n_dm1=" << count(dm01.begin(), dm01.end(), 1) << ")" << endl;

    // Now test COMBINING r greedy dm01 WITH additive fine weights and/or scalar bias!
    cout << "\n=== 2. r_dm01 + Additive Fine Weights / Scalar Bias ===" << endl;
    for (double blr : {0.01, 0.03, 0.06, 0.1}) {
        cout << "  +scalar_bias(d,c) lr=" << blr << "    -> " << eval_cols(cur, Z, W0, 59.0, -1, 200.0, blr, 0) << endl;
        cout << "  +scalar_bias(d,!k,c) lr=" << blr << " -> " << eval_cols(cur, Z, W0, 59.0, -1, 200.0, blr, 1) << endl;
    }
    for (int fm : {0, 1, 2, 3}) {
        for (double flr : {120.0, 200.0, 350.0}) {
            cout << "  +add_wt fmode=" << fm << " flr=" << flr << " -> " << eval_cols(cur, Z, W0, 59.0, fm, flr) << endl;
        }
    }

    // 3. Clean W0=0 test of ALL extra feature ideas on top of r_dm01!
    cout << "\n=== 3. Clean W0=0 Extra Feature Tests on top of r_dm01 (" << best << ") ===" << endl;
    auto test_one = [&](const string& name, function<string(const Dec&)> fn) {
        vector<Col> c2 = cur;
        c2.push_back(make_custom_col(fn));
        vector<int> z2 = Z; z2.push_back(0);
        vector<double> w2 = W0; w2.push_back(0.0);
        double bv = 1e9; int bz = 0;
        for (int z : {22, 44, 57, 68, 80, 95, 110}) {
            z2.back() = z;
            double v = eval_cols(c2, z2, w2);
            if (v < bv) { bv = v; bz = z; }
        }
        cout << "  +" << setw(34) << left << name << " -> " << fixed << setprecision(2) << bv
             << " (delta " << (bv - best) << ", z=" << bz << ")" << endl;
    };

    test_one("di_2gram(prev1,c)", [](const Dec& d){ return d.depth<1 ? string("0") : string(1, d.s.back())+(char)d.c; });
    test_one("di_3gram(prev2,prev1,c)", [](const Dec& d){ return d.depth<2 ? string("0") : d.s.substr(d.depth-2)+(char)d.c; });
    test_one("double(d,c,prev1==c)", [](const Dec& d){ return to_string(d.depth)+(char)d.c+(d.depth>0&&d.s.back()==d.c?'1':'0'); });
    test_one("di_double(c,prev1==c)", [](const Dec& d){ return string(1,(char)d.c)+(d.depth>0&&d.s.back()==d.c?'1':'0'); });
    test_one("aba(d,c,prev2==c)", [](const Dec& d){ return to_string(d.depth)+(char)d.c+(d.depth>1&&d.s[d.depth-2]==d.c?'1':'0'); });
    test_one("in_s(d,c,s.has(c))", [](const Dec& d){ return to_string(d.depth)+(char)d.c+(d.s.find((char)d.c)!=string::npos?'1':'0'); });
    test_one("triple(d,c,p2==p1,p1==c)", [](const Dec& d){
        int a = d.depth>=2 && d.s[d.depth-2]==d.s[d.depth-1];
        int b = d.depth>=1 && d.s.back()==d.c;
        return to_string(d.depth)+(char)d.c+to_string(a*2+b);
    });
    test_one("sib_has_s(d,c,has_s)", [](const Dec& d){ return to_string(d.depth)+(char)d.c+to_string((d.sib_mask>>yidx['s'])&1); });
    test_one("sib_has_e(d,c,has_e)", [](const Dec& d){ return to_string(d.depth)+(char)d.c+to_string((d.sib_mask>>yidx['e'])&1); });
    test_one("sib_has_es(d,c,mask_es)", [](const Dec& d){
        int m = (((d.sib_mask>>yidx['e'])&1)<<1) | ((d.sib_mask>>yidx['s'])&1);
        return to_string(d.depth)+(char)d.c+to_string(m);
    });
    test_one("sib_has_eays(d,c,mask4)", [](const Dec& d){
        int m = (((d.sib_mask>>yidx['e'])&1)<<3) | (((d.sib_mask>>yidx['a'])&1)<<2)
              | (((d.sib_mask>>yidx['y'])&1)<<1) | ((d.sib_mask>>yidx['s'])&1);
        return to_string(d.depth)+(char)d.c+to_string(m);
    });
    test_one("vowel_cnt(d,c,vcnt)", [](const Dec& d){
        int vc=0; for (char ch: d.s) if (yidx[(unsigned char)ch]<6) vc++;
        return to_string(d.depth)+(char)d.c+to_string(vc);
    });
    test_one("bfs_sh1(d,c,has(s[1:]+c))", [](const Dec& d){
        if (d.depth < 1) return string("0");
        return to_string(d.depth)+(char)d.c+to_string((int)pre[d.depth].count(d.s.substr(1)+(char)d.c));
    });
    test_one("bfs_sh1_bare(d,has(s[1:]+c))", [](const Dec& d){
        if (d.depth < 1) return string("0");
        return to_string(d.depth)+to_string((int)pre[d.depth].count(d.s.substr(1)+(char)d.c));
    });
    test_one("dfs_sh1(d,c,vis_has(s[1:]+c))", [](const Dec& d){
        if (d.depth < 2) return string("0");
        int vis = yidx[(unsigned char)d.s[1]] < yidx[(unsigned char)d.s[0]];
        int h = vis ? (int)pre[d.depth].count(d.s.substr(1)+(char)d.c) : 2;
        return to_string(d.depth)+(char)d.c+to_string(h);
    });
    auto ph4 = [](char ch) -> char {
        if (string("aeiouy").find(ch) != string::npos) return '0';
        if (string("lrnmw").find(ch) != string::npos) return '1';
        if (string("stdcz").find(ch) != string::npos) return '2';
        return '3';
    };
    test_one("ph4_di(c,p2_4,p1_4)", [&](const Dec& d){
        string k(1, (char)d.c);
        if (d.depth >= 1) k += ph4(d.s.back());
        if (d.depth >= 2) k += ph4(d.s[d.depth-2]);
        return k;
    });
    test_one("ph4_d(d,c,p3_4,p2_4,p1_ex)", [&](const Dec& d){
        string k = to_string(d.depth) + (char)d.c;
        if (d.depth >= 1) k += d.s.back();
        if (d.depth >= 2) k += ph4(d.s[d.depth-2]);
        if (d.depth >= 3) k += ph4(d.s[d.depth-3]);
        return k;
    });
    test_one("first_ch(d,c,s[0],prev1)", [](const Dec& d){
        if (d.depth < 1) return string("0");
        return to_string(d.depth) + (char)d.c + d.s[0] + d.s.back();
    });
    test_one("is_final_2gram(d==4,c,prev1)", [](const Dec& d){
        if (d.depth < 1) return string("0");
        return string(1, d.depth==4?'1':'0') + (char)d.c + d.s.back();
    });
    test_one("is_final_3gram(d==4,c,prev2,prev1)", [](const Dec& d){
        if (d.depth < 2) return string("0");
        return string(1, d.depth==4?'1':'0') + (char)d.c + d.s.substr(d.depth-2);
    });

    // 4. Cold-start ceiling test: what if counts were pre-warmed (2 epochs)?
    cout << "\n=== 4. Cold-Start Ceiling Check (2-pass / oracle counts) ===" << endl;
    {
        int n = (int)cur.size();
        vector<vector<double>> cnt(n);
        for (int j = 0; j < n; j++) cnt[j].assign(2 * cur[j].n, 0.0);
        vector<double> I(n), A1(n);
        for (int j = 0; j < n; j++) {
            int z = Z[j]; I[j] = pow(2.0, 1.0 - (z % 11)); A1[j] = pow(0.9, z) * 227.0;
        }
        double wts[10][64]; bool init[10] = {};
        double lg[64]; int ix[64];
        for (int ep = 0; ep < 2; ep++) {
            double bits = 0.0;
            for (size_t i = 0; i < D.size(); i++) {
                int sk = D[i].depth * 2 + (D[i].k == 0);
                if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
                double t = 1.0;
                for (int j = 0; j < n; j++) {
                    int k = cur[j].id[i]; ix[j] = k;
                    double y = (cnt[j][k] * I[j] + 0.2) / (cnt[j][k + 1] + A1[j]);
                    lg[j] = 1.0 - pow(y, -0.1);
                    t *= pow(y, wts[sk][j]);
                }
                double p = 1.0 / (1.0 + t);
                int b = D[i].b;
                bits -= log2(b ? p : 1.0 - p);
                double er = (b - p) / 59.0;
                for (int j = 0; j < n; j++) { wts[sk][j] -= er * lg[j]; if (ep == 0) cnt[j][ix[j] + b] += 1.0; }
            }
            cout << "  epoch " << ep << ": " << fixed << setprecision(2) << bits / log2(144.0) << " B" << endl;
        }
    }
    return 0;
}
