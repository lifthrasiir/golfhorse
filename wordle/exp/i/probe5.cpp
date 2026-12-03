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
    int q0; // first child of this node (-1 if none yet)
    int pk, pq; // parent's k and q
    int prev_sub; // subtree word count of previous child q (0 if none)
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
    function<int(string, int, int)> rec = [&](string s, int pk, int pq) -> int {
        int k = 0, q = -1, q0 = -1, prev_sub = 0, total_w = 0;
        uint32_t mask = 0;
        int d = (int)s.size();
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci];
            string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            D.push_back({s, c, q, k, b, d, ci, q0, pk, pq, prev_sub, mask});
            if (b) {
                int sub = (d < 4) ? rec(sc, k, q) : 1;
                prev_sub = sub;
                total_w += sub;
                if (q0 == -1) q0 = c;
                k++; q = c; mask |= (1u << ci);
            }
        }
        return total_w;
    };
    rec("", 0, -1);
}

struct Col {
    vector<int> id;
    int n = 0;
};

// padStart(4, ' ') with exact JS Y.search(x)<6 (true for ' ', undefined, numbers)
// dm: 0 = depth-independent, 1 = exact depth (0..4), 2 = is_final (d==4)
Col make_col_ps(const string& sp, int dm, bool xand = false) {
    Col col;
    col.id.resize(D.size());
    unordered_map<string, int> mp;
    mp.reserve(8192);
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
                if (xand) {
                    if ((j == 1 && x == -1) || (j >= 3 && x == ' ')) key += "";
                    else if (j == 2) key += (x == 0 ? "" : "1");
                    else key += (yidx[x] < 6 ? "1" : "0");
                } else {
                    if (j == 1 && x == -1) key += "1";
                    else if (j == 2) key += "1";
                    else if (x == ' ') key += "1";
                    else key += (yidx[x] < 6 ? "1" : "0");
                }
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

Col make_custom(function<string(const Dec&)> fn) {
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

double eval_cols(const vector<Col>& cols, const vector<int>& Z, const vector<double>& W0,
                 array<double, 5> lrs, double eps = 0.1, int add_fmode = -1, double flr = 200.0) {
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
    double lg[64]; int ix[64];
    double bits = 0.0;
    for (size_t i = 0; i < D.size(); i++) {
        const auto& d = D[i];
        int sk = d.depth * 2 + (d.k == 0);
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
        int fk = (add_fmode == 0) ? (d.depth * 26 + d.ci) : (add_fmode == 1 ? (d.depth * 2 + (yidx[d.c] < 6)) : (sk * 26 + d.ci));
        double logt = 0.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j].id[i]; ix[j] = k;
            double y = (cnt[j][k] * I[j] + 0.2) / (cnt[j][k + 1] + A1[j]);
            lg[j] = 1.0 - pow(y, -eps);
            double w = wts[sk][j] + (add_fmode >= 0 ? wf[fk][j] : 0.0);
            logt += w * log(y);
        }
        double p = 1.0 / (1.0 + exp(logt));
        int b = d.b;
        bits -= log2(b ? p : 1.0 - p);
        double er = (b - p) / lrs[d.depth];
        double fer = (b - p) / flr;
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
    array<double, 5> lr59 = {59, 59, 59, 59, 59};

    // Compare padStart(4) (xand=false) vs r (xand=true), both with greedy dm in {0, 1, 2}!
    for (bool xand : {false, true}) {
        vector<Col> c0, c1, c2;
        for (auto& sp : feats) {
            c0.push_back(make_col_ps(sp, 0, xand));
            c1.push_back(make_col_ps(sp, 1, xand));
            c2.push_back(make_col_ps(sp, 2, xand));
        }
        vector<int> dm(29, 0);
        vector<Col> cur = c0;
        double best = eval_cols(cur, Z, W0, lr59);
        for (int pass = 0; pass < 3; pass++) {
            for (int j = 0; j < 29; j++) {
                int bm = dm[j];
                for (int m : {0, 1, 2}) {
                    if (m == dm[j]) continue;
                    Col sv = cur[j];
                    cur[j] = (m == 0 ? c0[j] : m == 1 ? c1[j] : c2[j]);
                    double v = eval_cols(cur, Z, W0, lr59);
                    if (v < best - 0.05) { best = v; bm = m; }
                    else cur[j] = sv;
                }
                if (bm != dm[j]) { dm[j] = bm; cur[j] = (bm == 0 ? c0[j] : bm == 1 ? c1[j] : c2[j]); }
            }
        }
        cout << "=== xand=" << xand << " greedy dm{0,1,2}: " << fixed << setprecision(2) << best
             << " (dm0=" << count(dm.begin(),dm.end(),0) << ", dm1=" << count(dm.begin(),dm.end(),1)
             << ", dm2=" << count(dm.begin(),dm.end(),2) << ") ===" << endl;

        if (!xand) {
            // Test per-depth LR!
            cout << "\n--- Per-depth LR sweep on " << best << " ---" << endl;
            for (double scale : {150.0, 200.0, 250.0, 300.0}) {
                array<double, 5> lrs;
                for (int d = 0; d < 5; d++) lrs[d] = scale / (d + 1);
                cout << "  lr = " << scale << "/(d+1) -> " << eval_cols(cur, Z, W0, lrs) << endl;
            }
            for (double a : {10.0, 15.0, 20.0}) {
                array<double, 5> lrs = {a, a*1.5, a*2, a*3, a*4};
                // wait! larger depth has MORE decisions, so should larger depth have SMALLER or LARGER lr divisor?
                // Wait: er = (b - p) / lr. Smaller divisor = FASTER learning!
                // Depth 1 has 676 decisions, depth 2 has 8112, depth 3 has 71396, depth 4 has 226200!
                // Let's test BOTH directions!
                cout << "  lr = [a,1.5a,2a,3a,4a] a=" << a << " -> " << eval_cols(cur, Z, W0, lrs) << endl;
            }
            for (double c0 : {10.0, 15.0, 20.0, 25.0}) {
                for (double c1 : {8.0, 12.0, 16.0}) {
                    array<double, 5> lrs;
                    for (int d = 0; d < 5; d++) lrs[d] = c0 + c1 * d;
                    double v = eval_cols(cur, Z, W0, lrs);
                    if (v < best - 3.0) cout << "  lr = " << c0 << "+" << c1 << "*d -> " << v << endl;
                }
            }
            // Test lr = K * (d+1) vs K / (d+1)
            for (double k : {12.0, 15.0, 18.0, 20.0}) {
                array<double, 5> lrs;
                for (int d = 0; d < 5; d++) lrs[d] = k * (d + 1);
                cout << "  lr = " << k << "*(d+1) -> " << eval_cols(cur, Z, W0, lrs) << endl;
            }

            // Test additive fine weights ON TOP OF 9377!
            cout << "\n--- Additive fine weights on top of " << best << " ---" << endl;
            for (int fm : {0, 1, 2}) {
                for (double flr : {120.0, 200.0, 350.0}) {
                    cout << "  add_wt fm=" << fm << " flr=" << flr << " -> " << eval_cols(cur, Z, W0, lr59, 0.1, fm, flr) << endl;
                }
            }

            // Test eps sweep
            cout << "\n--- EPS sweep on " << best << " ---" << endl;
            for (double eps : {0.03, 0.06, 0.10, 0.14, 0.20}) {
                double lr_s = 59.0 * (eps / 0.1);
                array<double, 5> lrs = {lr_s, lr_s, lr_s, lr_s, lr_s};
                cout << "  eps=" << eps << " lr=" << lr_s << " -> " << eval_cols(cur, Z, W0, lrs, eps) << endl;
            }

            // Test 9th-element candidates on top of 9377!
            cout << "\n--- 9th-element candidate tests on top of " << best << " ---" << endl;
            auto test_one = [&](const string& name, function<string(const Dec&)> fn) {
                vector<Col> cc = cur; cc.push_back(make_custom(fn));
                vector<int> zz = Z; zz.push_back(0);
                vector<double> ww = W0; ww.push_back(0.0);
                double bv = 1e9; int bz = 0;
                for (int z : {22, 44, 57, 68, 80, 95, 110}) {
                    zz.back() = z;
                    double v = eval_cols(cc, zz, ww, lr59);
                    if (v < bv) { bv = v; bz = z; }
                }
                cout << "  +" << setw(34) << left << name << " -> " << fixed << setprecision(2) << bv
                     << " (delta " << (bv - best) << ", z=" << bz << ")" << endl;
            };
            test_one("q0(d,c,q0)", [](const Dec& d){ return to_string(d.depth)+(char)d.c+(d.q0<0?'U':(char)d.q0); });
            test_one("q0_di(c,q0,prev1)", [](const Dec& d){ return string(1,(char)d.c)+(d.q0<0?'U':(char)d.q0)+(d.depth?d.s.back():' '); });
            test_one("pq(d,c,pq)", [](const Dec& d){ return to_string(d.depth)+(char)d.c+(d.pq<0?'U':(char)d.pq); });
            test_one("pk(d,c,pk)", [](const Dec& d){ return to_string(d.depth)+(char)d.c+to_string(min(d.pk,6)); });
            test_one("prev_sub(d,c,log2(sub))", [](const Dec& d){
                int b = d.prev_sub == 0 ? 0 : (d.prev_sub == 1 ? 1 : (d.prev_sub <= 3 ? 2 : (d.prev_sub <= 7 ? 3 : 4)));
                return to_string(d.depth)+(char)d.c+to_string(b);
            });
            test_one("prev_sub_noc(d,log2(sub),q)", [](const Dec& d){
                int b = d.prev_sub == 0 ? 0 : (d.prev_sub == 1 ? 1 : (d.prev_sub <= 3 ? 2 : (d.prev_sub <= 7 ? 3 : 4)));
                return to_string(d.depth)+(d.q<0?'U':(char)d.q)+to_string(b);
            });
            test_one("dist_c(d,c,dist_prev_c)", [](const Dec& d){
                int p = (int)d.s.rfind((char)d.c);
                int dist = (p == (int)string::npos) ? 0 : (d.depth - p);
                return to_string(d.depth)+(char)d.c+to_string(dist);
            });
            test_one("triple(d,c,p2==p1,p1==c)", [](const Dec& d){
                int a = d.depth>=2 && d.s[d.depth-2]==d.s[d.depth-1];
                int b = d.depth>=1 && d.s.back()==d.c;
                return to_string(d.depth)+(char)d.c+to_string(a*2+b);
            });
            test_one("s0_di(c,s[0],prev1)", [](const Dec& d){
                return string(1,(char)d.c)+(d.depth?d.s[0]:' ')+(d.depth?d.s.back():' ');
            });
            test_one("s0_v_di(c,V(s[0]),prev2,prev1)", [](const Dec& d){
                string k(1,(char)d.c);
                k += (d.depth ? (yidx[(unsigned char)d.s[0]]<6?'1':'0') : '2');
                if (d.depth>=2) k += d.s[d.depth-2];
                if (d.depth>=1) k += d.s.back();
                return k;
            });
            test_one("sib_s_p1(d,c,has_s,V(prev1))", [](const Dec& d){
                int hs = (d.sib_mask>>yidx['s'])&1;
                int v1 = d.depth ? (yidx[(unsigned char)d.s.back()]<6) : 2;
                return to_string(d.depth)+(char)d.c+to_string(hs)+to_string(v1);
            });
            test_one("y_bucket4(d,c,p1_b4,p2_b4)", [](const Dec& d){
                string k = to_string(d.depth)+(char)d.c;
                if (d.depth>=1) k += (char)('0' + yidx[(unsigned char)d.s.back()]/7);
                if (d.depth>=2) k += (char)('0' + yidx[(unsigned char)d.s[d.depth-2]]/7);
                return k;
            });
        }
    }
    return 0;
}
