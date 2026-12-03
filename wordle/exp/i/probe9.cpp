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

static const int POW3[9] = {1, 3, 9, 27, 81, 243, 729, 2187, 6561};
static inline bool bad_char(int c) { return c == 10 || c == 13 || c == 34 || c == 92; }
static vector<string> words;
static unordered_set<string> pre[6];
static int yidx[128];

struct Dec {
    uint8_t el_ex[8];
    uint8_t el_vc[8];   // Y.search(x) < 6
    uint8_t el_c2[8];   // 2nd class: Y.search(x)/6|0 (5-class)
    uint8_t el_c3[8];   // 3rd class: Y.search(x)<14 (2-class freq)
    uint8_t el_k0;      // !k
    uint8_t depth, k0, ci, b;
};
static vector<Dec> D;
static int N_DEC = 0;

void build_decisions(const string& Y) {
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y[i]] = i;
    D.clear(); D.reserve(310000);
    function<void(string)> rec = [&](string s) {
        int k = 0, q = -1, d = (int)s.size();
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci]; string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            Dec dec; dec.depth = d; dec.k0 = (k == 0); dec.ci = ci; dec.b = b; dec.el_k0 = (k == 0);
            dec.el_ex[0] = (q < 0 ? 26 : yidx[q]);
            dec.el_vc[0] = (q < 0 ? 1 : (yidx[q] < 6 ? 1 : 0));
            dec.el_c2[0] = (q < 0 ? 0 : (yidx[q] / 6));
            dec.el_c3[0] = (q < 0 ? 1 : (yidx[q] < 14 ? 1 : 0));
            dec.el_ex[1] = k;
            dec.el_vc[1] = 1;
            dec.el_c2[1] = 0;
            dec.el_c3[1] = 1;
            dec.el_ex[2] = d;
            dec.el_vc[2] = (d < 4 ? 1 : 0);
            dec.el_c2[2] = (d < 4 ? 0 : 4);
            dec.el_c3[2] = (d < 4 ? 1 : 0);
            for (int p = 0; p < 4; p++) {
                int sp_idx = p - (4 - d);
                if (sp_idx < 0) {
                    dec.el_ex[3+p] = 26; dec.el_vc[3+p] = 1; dec.el_c2[3+p] = 0; dec.el_c3[3+p] = 1;
                } else {
                    int ch = (unsigned char)s[sp_idx];
                    dec.el_ex[3+p] = yidx[ch];
                    dec.el_vc[3+p] = (yidx[ch] < 6 ? 1 : 0);
                    dec.el_c2[3+p] = (yidx[ch] / 6);
                    dec.el_c3[3+p] = (yidx[ch] < 14 ? 1 : 0);
                }
            }
            dec.el_ex[7] = ci;
            dec.el_vc[7] = (ci < 6 ? 1 : 0);
            dec.el_c2[7] = (ci / 6);
            dec.el_c3[7] = (ci < 14 ? 1 : 0);
            D.push_back(dec);
            if (b) { if (d < 4) rec(sc); k++; q = c; }
        }
    };
    rec(""); N_DEC = (int)D.size();
}

struct Col { vector<int> id; int n = 0; };

// dig[j]: 0=exact, 1=vc, 2=ignored, 3=c2 (5-class), 4=c3 (<14), 5=!k (for j==1)
Col build_col_gen(const array<int, 8>& dig) {
    Col col; col.id.resize(N_DEC);
    unordered_map<uint64_t, int> mp; mp.reserve(16384);
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; uint64_t k = 0;
        for (int j = 0; j < 8; j++) {
            uint64_t v = 0;
            int g = dig[j];
            if (g == 0) v = d.el_ex[j];
            else if (g == 1) v = d.el_vc[j];
            else if (g == 3) v = d.el_c2[j];
            else if (g == 4) v = d.el_c3[j];
            else if (g == 5) v = d.el_k0;
            k = (k << 5) | v;
        }
        auto it = mp.find(k);
        int id = (it == mp.end()) ? (mp[k] = (int)mp.size()) : it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size(); return col;
}

array<int, 8> decode3(int code) {
    array<int, 8> d;
    for (int i = 0; i < 8; i++) { d[i] = code % 3; code /= 3; }
    return d;
}

struct FTbl {
    static const int MC = 4096;
    double ln0[128][MC], pn0[128][MC], ln1[128][MC], pn1[128][MC], I[128], A1[128];
    void init(function<double(int)> fnI, function<double(int)> fnA1) {
        for (int z = 0; z < 128; z++) {
            I[z] = fnI(z); A1[z] = fnA1(z);
            for (int c = 0; c < MC; c++) {
                double v0 = c * I[z] + 0.2; ln0[z][c] = log(v0); pn0[z][c] = pow(v0, -0.1);
                double v1 = c + A1[z]; ln1[z][c] = log(v1); pn1[z][c] = pow(v1, 0.1);
            }
        }
    }
};

double eval_cols(const vector<const Col*>& cols, const vector<int>& Z, double lr, double w0d, const FTbl& T) {
    int n = (int)cols.size();
    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j]->n, 0);
    double W0[64];
    for (int j = 0; j < n; j++) W0[j] = j / w0d;
    double wts[10][64]; bool init[10] = {};
    double lg[64]; int ix[64];
    double inv_lr = 1.0 / lr, nats = 0.0;
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; int sk = d.depth * 2 + d.k0;
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
        double* w = wts[sk]; double logt = 0.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j]->id[i]; ix[j] = k;
            int n0 = cnt[j][k], n1 = cnt[j][k + 1], zj = Z[j];
            double ly, p0, p1;
            if (n0 < FTbl::MC) { ly = T.ln0[zj][n0]; p0 = T.pn0[zj][n0]; }
            else { double v = n0 * T.I[zj] + 0.2; ly = log(v); p0 = pow(v, -0.1); }
            if (n1 < FTbl::MC) { ly -= T.ln1[zj][n1]; p1 = T.pn1[zj][n1]; }
            else { double v = n1 + T.A1[zj]; ly -= log(v); p1 = pow(v, 0.1); }
            lg[j] = 1.0 - p0 * p1;
            logt += w[j] * ly;
        }
        double p = 1.0 / (1.0 + exp(logt));
        int b = d.b; nats -= log(b ? p : 1.0 - p);
        double er = (b - p) * inv_lr;
        for (int j = 0; j < n; j++) { w[j] -= er * lg[j]; cnt[j][ix[j] + b]++; }
    }
    return nats / log(2.0) / log2(144.0);
}

vector<int> parse_arr(const string& s, const string& key) {
    auto p = s.find("\"" + key + "\""); p = s.find('[', p) + 1; auto q = s.find(']', p);
    string sub = s.substr(p, q - p); vector<int> out; size_t i = 0;
    while (i < sub.size()) {
        while (i < sub.size() && !isdigit(sub[i]) && sub[i] != '-') i++;
        if (i >= sub.size()) break; size_t j = i;
        while (j < sub.size() && (isdigit(sub[j]) || sub[j] == '-')) j++;
        out.push_back(stoi(sub.substr(i, j - i))); i = j;
    }
    return out;
}
double parse_num(const string& s, const string& key) {
    auto p = s.find("\"" + key + "\""); p = s.find(':', p) + 1; return stod(s.substr(p));
}
string parse_str(const string& s, const string& key) {
    auto p = s.find("\"" + key + "\""); p = s.find(':', p) + 1; p = s.find('"', p) + 1;
    return s.substr(p, s.find('"', p) - p);
}

int main(int argc, char** argv) {
    string st_path = argc > 1 ? argv[1] : "wordle/exp/i/st_m0.json";
    ifstream f("wordle/wordle.txt"); string w;
    while (f >> w) { words.push_back(w); for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l)); }
    ifstream sf(st_path); string js((istreambuf_iterator<char>(sf)), istreambuf_iterator<char>());
    auto codes = parse_arr(js, "codes");
    auto Z = parse_arr(js, "Z");
    string Y = parse_str(js, "Y");
    double lr = parse_num(js, "lr"), w0d = parse_num(js, "w0d");

    build_decisions(Y);
    vector<Col> cols; vector<const Col*> cptr;
    vector<array<int, 8>> digs;
    for (int c : codes) { auto d = decode3(c); digs.push_back(d); cols.push_back(build_col_gen(d)); }
    for (auto& c : cols) cptr.push_back(&c);

    auto fnI11 = [](int z){ return pow(2.0, 1.0 - z%11); };
    auto fnA1 = [](int z){ return pow(0.9, z) * 227.0; };
    static FTbl T0, Tcur;
    T0.init(fnI11, fnA1);
    double b0 = eval_cols(cptr, Z, lr, w0d, T0);
    cout << "Base (" << st_path << "): " << fixed << setprecision(3) << b0 << endl;

    auto run_par = [&](int njobs, function<void(int)> fn) {
        atomic<int> nxt(0); vector<thread> ts;
        for (int t = 0; t < 10; t++) ts.emplace_back([&]{ while (true) { int i = nxt.fetch_add(1); if (i >= njobs) break; fn(i); } });
        for (auto& t : ts) t.join();
    };
    vector<int> valid_Z; for (int z = 0; z < 128; z++) if (!bad_char(z)) valid_Z.push_back(z);

    // 1. Test full Z coordinate descent for 2**(1-z%7), 2**(1-z%8), 2**(-z%7), 2**(1-z%6), 2**(1-z%9)
    cout << "\n=== 1. Z-tuned I/A1 formulas ===" << endl;
    struct FSpec { string name; int cd; function<double(int)> fI, fA; };
    vector<FSpec> fspecs = {
        {"2**(1-z%7) .9**z*227", -1, [](int z){ return pow(2.0, 1.0 - z%7); }, [](int z){ return pow(0.9, z)*227.0; }},
        {"2**(1-z%8) .9**z*227", -1, [](int z){ return pow(2.0, 1.0 - z%8); }, [](int z){ return pow(0.9, z)*227.0; }},
        {"2**(1-z%6) .9**z*227", -1, [](int z){ return pow(2.0, 1.0 - z%6); }, [](int z){ return pow(0.9, z)*227.0; }},
        {"2**(-z%7)  .9**z*227", -2, [](int z){ return pow(2.0, -(z%7)); }, [](int z){ return pow(0.9, z)*227.0; }},
        {"2**(-z%8)  .9**z*227", -2, [](int z){ return pow(2.0, -(z%8)); }, [](int z){ return pow(0.9, z)*227.0; }},
        {"2**(1-z%7) .91**z*227", 0, [](int z){ return pow(2.0, 1.0 - z%7); }, [](int z){ return pow(0.91, z)*227.0; }},
        {"2**(1-z%7) .89**z*227", 0, [](int z){ return pow(2.0, 1.0 - z%7); }, [](int z){ return pow(0.89, z)*227.0; }},
    };
    for (auto& fs : fspecs) {
        Tcur.init(fs.fI, fs.fA);
        vector<int> Z2 = Z;
        for (size_t j = 0; j < Z.size(); j++) {
            double ti = log(fnI11(Z[j])), ta = log(fnA1(Z[j]));
            double bd = 1e18; int bz = Z[j];
            for (int z : valid_Z) {
                double d = pow(log(fs.fI(z)) - ti, 2) + pow(log(fs.fA(z)) - ta, 2);
                if (d < bd) { bd = d; bz = z; }
            }
            Z2[j] = bz;
        }
        double cur = eval_cols(cptr, Z2, lr, w0d, Tcur);
        for (size_t j = 0; j < Z2.size(); j++) {
            vector<double> sc(valid_Z.size());
            run_par((int)valid_Z.size(), [&](int idx) {
                auto zz = Z2; zz[j] = valid_Z[idx];
                sc[idx] = eval_cols(cptr, zz, lr, w0d, Tcur);
            });
            int bi = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[bi] < cur) { cur = sc[bi]; Z2[j] = valid_Z[bi]; }
        }
        cout << "  " << setw(24) << left << fs.name << " cd=" << setw(2) << fs.cd
             << " data=" << fixed << setprecision(3) << cur << " net_d=" << (cur - b0 + fs.cd) << endl;
    }

    // 2. Test k||'q' (!k as dig[1]=5) greedy mutations on existing 30 features
    cout << "\n=== 2. k||'q' (!k) greedy test (+5 B code) ===" << endl;
    {
        auto cur_cols = cols;
        auto cur_digs = digs;
        vector<const Col*> cp; for (auto& c : cur_cols) cp.push_back(&c);
        double cur = b0;
        for (int pass = 0; pass < 3; pass++) {
            vector<double> sc(cur_cols.size(), 1e18);
            run_par((int)cur_cols.size(), [&](int j) {
                if (cur_digs[j][1] == 5) return;
                auto d2 = cur_digs[j]; d2[1] = 5;
                Col nc = build_col_gen(d2);
                auto cc = cp; cc[j] = &nc;
                sc[j] = eval_cols(cc, Z, lr, w0d, T0);
            });
            int bj = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[bj] < cur - 0.1) {
                cout << "  flip j=" << bj << " -> " << sc[bj] << " (delta " << (sc[bj] - b0) << ")" << endl;
                cur = sc[bj]; cur_digs[bj][1] = 5; cur_cols[bj] = build_col_gen(cur_digs[bj]); cp[bj] = &cur_cols[bj];
            } else break;
        }
    }

    // 3. Test 2nd class (5-class Y.search(x)/6|0, dig=3) greedy mutations (up to 6 flips)
    cout << "\n=== 3. 2nd class (5-class Y.search(x)/6|0) greedy flips (+~25 B code+T) ===" << endl;
    {
        auto cur_cols = cols;
        auto cur_digs = digs;
        vector<const Col*> cp; for (auto& c : cur_cols) cp.push_back(&c);
        double cur = b0;
        for (int step = 0; step < 6; step++) {
            vector<pair<int,int>> jobs;
            for (int j = 0; j < (int)cur_cols.size(); j++)
                for (int p : {0, 3, 4, 5, 6, 7})
                    if (cur_digs[j][p] != 3) jobs.push_back({j, p});
            vector<double> sc(jobs.size(), 1e18);
            run_par((int)jobs.size(), [&](int idx) {
                int j = jobs[idx].first, p = jobs[idx].second;
                auto d2 = cur_digs[j]; d2[p] = 3;
                Col nc = build_col_gen(d2);
                auto cc = cp; cc[j] = &nc;
                sc[idx] = eval_cols(cc, Z, lr, w0d, T0);
            });
            int bi = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[bi] < cur - 0.1) {
                int j = jobs[bi].first, p = jobs[bi].second;
                cout << "  flip j=" << j << " pos=" << p << " -> " << sc[bi] << " (cum delta " << (sc[bi] - b0) << ")" << endl;
                cur = sc[bi]; cur_digs[j][p] = 3; cur_cols[j] = build_col_gen(cur_digs[j]); cp[j] = &cur_cols[j];
            } else break;
        }
    }
    return 0;
}
