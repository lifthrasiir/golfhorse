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

static inline bool bad_char(int c) { return c == 10 || c == 13 || c == 34 || c == 92; }
static vector<string> words;
static unordered_set<string> pre[6];
static int yidx[128];

struct Dec { uint8_t el_ex[8], el_vc[8], depth, k0, k, ci, b, prev_b; };
static vector<Dec> D;
static int N_DEC = 0;

void build_decisions(const string& Y) {
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y[i]] = i;
    D.clear(); D.reserve(310000);
    int lb = 0;
    function<void(string)> rec = [&](string s) {
        int k = 0, q = -1, d = (int)s.size();
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci]; string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            Dec dec; dec.depth = d; dec.k0 = (k == 0); dec.k = k; dec.ci = ci; dec.b = b; dec.prev_b = lb;
            lb = b;
            dec.el_ex[0] = (q < 0 ? 26 : yidx[q]);
            dec.el_vc[0] = (q < 0 ? 1 : (yidx[q] < 6 ? 1 : 0));
            dec.el_ex[1] = k; dec.el_vc[1] = 1;
            dec.el_ex[2] = d; dec.el_vc[2] = (d < 4 ? 1 : 0);
            for (int p = 0; p < 4; p++) {
                int sp_idx = p - (4 - d);
                if (sp_idx < 0) { dec.el_ex[3+p] = 26; dec.el_vc[3+p] = 1; }
                else { int ch = (unsigned char)s[sp_idx]; dec.el_ex[3+p] = yidx[ch]; dec.el_vc[3+p] = (yidx[ch] < 6 ? 1 : 0); }
            }
            dec.el_ex[7] = ci; dec.el_vc[7] = (ci < 6 ? 1 : 0);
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
        const auto& d = D[i]; uint64_t k = 0;
        for (int j = 0; j < 8; j++) {
            uint64_t v = (dig[j] == 0) ? d.el_ex[j] : (dig[j] == 1 ? d.el_vc[j] : 0);
            k = (k << 5) | v;
        }
        auto it = mp.find(k);
        int id = (it == mp.end()) ? (mp[k] = (int)mp.size()) : it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size(); return col;
}

struct FTbl {
    static const int MC = 1024;
    double ln0[128][MC], pn0[128][MC], ln1[128][MC], pn1[128][MC], I[128], A1[128];
    void init(int imod, double ibase, double a1b, double a1c) {
        for (int z = 0; z < 128; z++) {
            I[z] = pow(2.0, ibase - (z % imod));
            A1[z] = pow(a1b, z) * a1c;
            for (int c = 0; c < MC; c++) {
                double v0 = c * I[z] + 0.2; ln0[z][c] = log(v0); pn0[z][c] = pow(v0, -0.1);
                double v1 = c + A1[z]; ln1[z][c] = log(v1); pn1[z][c] = pow(v1, 0.1);
            }
        }
    }
};

double eval_cols(const vector<Col>& cols, const vector<int>& Z, double lr, double w0d, const FTbl& T, int sel_mode = 0) {
    int n = (int)cols.size();
    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j].n, 0);
    double W0[64]; for (int j = 0; j < n; j++) W0[j] = j / w0d;
    double wts[64][64]; bool init[64] = {};
    double lg[64]; int ix[64];
    double inv_lr = 1.0 / lr, nats = 0.0;
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i];
        int sk = 0;
        if (sel_mode == 0) sk = d.depth * 2 + d.k0;                  // (!k, d)
        else if (sel_mode == 1) sk = d.depth * 2 + (d.k < 2);        // (k<2, d)
        else if (sel_mode == 2) sk = d.depth * 3 + min((int)d.k, 2); // (min(k,2), d)
        else if (sel_mode == 3) sk = d.depth * 4 + d.k0 * 2 + d.prev_b; // (!k, d, prev_b)
        else if (sel_mode == 4) sk = d.depth * 4 + d.k0 * 2 + (d.ci < 6); // (!k, d, V(c))
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
        double* w = wts[sk]; double logt = 0.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j].id[i]; ix[j] = k;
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

int main() {
    ifstream f("wordle/wordle.txt"); string w;
    while (f >> w) { words.push_back(w); for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l)); }
    ifstream sf("wordle/exp/i/st_m0_r2.json"); string js((istreambuf_iterator<char>(sf)), istreambuf_iterator<char>());
    auto codes = parse_arr(js, "codes");
    auto Z = parse_arr(js, "Z");
    double lr = parse_num(js, "lr"), w0d = parse_num(js, "w0d");
    string Y = "uioeaywsfhdrntbclmpgkjzvxq"; // new Y from ysearch!

    build_decisions(Y);
    vector<Col> cols; for (int c : codes) cols.push_back(build_col(c));

    static FTbl T;
    T.init(11, 1.0, 0.9, 227.0);
    double b0 = eval_cols(cols, Z, lr, w0d, T, 0);
    cout << "Base (new Y, z%11, .9**z*227): " << fixed << setprecision(3) << b0 << endl;

    cout << "\n=== 1. Weight-set selector E ===" << endl;
    const char* snames[] = {"(!k, d)", "(k<2, d)", "(min(k,2), d)", "(!k, d, prev_b)", "(!k, d, V(c))"};
    for (int sm = 0; sm < 5; sm++) {
        cout << "  " << setw(16) << left << snames[sm] << " -> " << eval_cols(cols, Z, lr, w0d, T, sm) << endl;
    }

    cout << "\n=== 2. z%8 with different a1c and ibase (Z remapped + 1 pass Z-descent) ===" << endl;
    vector<int> valid_Z; for (int z = 0; z < 128; z++) if (!bad_char(z)) valid_Z.push_back(z);
    auto run_par = [&](int njobs, function<void(int)> fn) {
        atomic<int> nxt(0); vector<thread> ts;
        for (int t = 0; t < 10; t++) ts.emplace_back([&]{ while (true) { int i = nxt.fetch_add(1); if (i >= njobs) break; fn(i); } });
        for (auto& t : ts) t.join();
    };
    struct Cfg { int imod; double ibase, a1b, a1c; int cd; };
    vector<Cfg> cfgs = {
        {8, 1.0, 0.9, 227.0, -1},
        {8, 1.0, 0.9, 300.0, -1},
        {8, 1.0, 0.9, 400.0, -1},
        {8, 1.0, 0.9, 500.0, -1},
        {8, 1.0, 0.89, 500.0, 0},
        {8, 2.0, 0.9, 227.0, -1},
        {8, 2.0, 0.9, 400.0, -1},
        {8, 1.0, 0.9, 180.0, -1},
    };
    for (auto& c : cfgs) {
        static FTbl T2; T2.init(c.imod, c.ibase, c.a1b, c.a1c);
        vector<int> Z2 = Z;
        for (size_t j = 0; j < Z.size(); j++) {
            double ti = log(T.I[Z[j]]), ta = log(T.A1[Z[j]]);
            double bd = 1e18; int bz = Z[j];
            for (int z : valid_Z) {
                double d = pow(log(T2.I[z]) - ti, 2) + pow(log(T2.A1[z]) - ta, 2);
                if (d < bd) { bd = d; bz = z; }
            }
            Z2[j] = bz;
        }
        double cur = eval_cols(cols, Z2, lr, w0d, T2, 0);
        for (size_t j = 0; j < Z2.size(); j++) {
            vector<double> sc(valid_Z.size());
            run_par((int)valid_Z.size(), [&](int idx) {
                auto zz = Z2; zz[j] = valid_Z[idx];
                sc[idx] = eval_cols(cols, zz, lr, w0d, T2, 0);
            });
            int bi = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[bi] < cur) { cur = sc[bi]; Z2[j] = valid_Z[bi]; }
        }
        cout << "  imod=" << c.imod << " ib=" << c.ibase << " a1b=" << c.a1b << " a1c=" << c.a1c
             << " cd=" << c.cd << " -> " << cur << " (net " << (cur - b0 + c.cd) << ")" << endl;
    }
    return 0;
}
