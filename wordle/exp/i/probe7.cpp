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

// Fast probe on top of a loaded state JSON (st_m0.json):
// Tests:
// 1. Per-depth lr: K * (d+1) (JS: /K/~d, +3 B code!) and K0 + K1*d
// 2. Per-weight-set adaptive lr: lr0 + c1 * n^alpha
// 3. Formula retune: ibase, a1c, a1_base (.88, .9, .92), a0 (.1, .15, .2, .3, .4), z%M (M=9,10,11,12,13), eps
// 4. Additive fine weights: (c), (!k,c), (d,c), (d,!k,c), and 2-level [E, c, !k+c]
// 5. Class threshold K in Y.search(x) < K (K=4,5,6,7,8) and multi-class Y.search(x)/D|0

static const int POW3[9] = {1, 3, 9, 27, 81, 243, 729, 2187, 6561};
static vector<string> words;
static unordered_set<string> pre[6];
static string Y_cur;
static int yidx[128];

struct Dec {
    uint8_t el_ex[8];
    uint8_t el_vc[8];
    uint8_t depth, k0, ci, b;
};
static vector<Dec> D;
static int N_DEC = 0;

void build_decisions(const string& Y, int cls_mode, int cls_k) {
    // cls_mode 0: idx < cls_k; cls_mode 1: idx / cls_k
    Y_cur = Y;
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y[i]] = i;
    auto vc = [&](int idx) -> uint8_t {
        if (cls_mode == 0) return idx < cls_k ? 1 : 0;
        return (uint8_t)(idx < 0 ? 0 : (idx / cls_k));
    };
    D.clear(); D.reserve(310000);
    function<void(string)> rec = [&](string s) {
        int k = 0, q = -1, d = (int)s.size();
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci];
            string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            Dec dec;
            dec.depth = d; dec.k0 = (k == 0); dec.ci = ci; dec.b = b;
            dec.el_ex[0] = (q < 0 ? 26 : yidx[q]);
            dec.el_vc[0] = (q < 0 ? (cls_mode == 0 ? 1 : 0) : vc(yidx[q]));
            dec.el_ex[1] = k;
            dec.el_vc[1] = (cls_mode == 0 ? 1 : 0);
            dec.el_ex[2] = d;
            dec.el_vc[2] = (d < 4 ? (cls_mode == 0 ? 1 : 0) : vc(25));
            for (int p = 0; p < 4; p++) {
                int sp_idx = p - (4 - d);
                if (sp_idx < 0) { dec.el_ex[3+p] = 26; dec.el_vc[3+p] = (cls_mode == 0 ? 1 : 0); }
                else { int ch = (unsigned char)s[sp_idx]; dec.el_ex[3+p] = yidx[ch]; dec.el_vc[3+p] = vc(yidx[ch]); }
            }
            dec.el_ex[7] = ci;
            dec.el_vc[7] = vc(ci);
            D.push_back(dec);
            if (b) { if (d < 4) rec(sc); k++; q = c; }
        }
    };
    rec("");
    N_DEC = (int)D.size();
}

struct Col { vector<int> id; int n = 0; };
Col build_col(int code) {
    int dig[8], tmp = code;
    for (int i = 0; i < 8; i++) { dig[i] = tmp % 3; tmp /= 3; }
    Col col; col.id.resize(N_DEC);
    unordered_map<uint64_t, int> mp; mp.reserve(16384);
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i];
        uint64_t k = 0;
        for (int j = 0; j < 8; j++) {
            uint64_t v = (dig[j] == 0) ? d.el_ex[j] : (dig[j] == 1 ? d.el_vc[j] : 0);
            k = (k << 5) | v;
        }
        auto it = mp.find(k);
        int id = (it == mp.end()) ? (mp[k] = (int)mp.size()) : it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size();
    return col;
}

struct Params {
    double lr = 59.0, w0d = 266.0;
    double ibase = 1.0, a1c = 227.0, a1b = 0.9, a0 = 0.2, eps = 0.1;
    int imod = 11;
    bool depth_lr = false; // lr = lr * (d+1)
    double adapt_c0 = 0.0, adapt_c1 = 0.0, adapt_pow = 0.5; // if adapt_c1 > 0: lr_eff = adapt_c0 + adapt_c1 * n^adapt_pow
    int add_mode = 0; // 0: none, 1: c, 2: !k+c, 3: d+c, 4: !k+d+c
    double flr_mul = 2.0;
};

double eval_p(const vector<Col>& cols, const vector<int>& Z, const Params& P) {
    int n = (int)cols.size();
    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j].n, 0);
    double I[64], A1[64], W0[64];
    for (int j = 0; j < n; j++) {
        I[j] = pow(2.0, P.ibase - (Z[j] % P.imod));
        A1[j] = pow(P.a1b, Z[j]) * P.a1c;
        W0[j] = j / P.w0d;
    }
    double wts[10][64]; bool init[10] = {};
    int scnt[10] = {};
    double wf[260][64]; if (P.add_mode > 0) memset(wf, 0, sizeof(wf));
    double lg[64]; int ix[64];
    double nats = 0.0;
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i];
        int sk = d.depth * 2 + d.k0;
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
        int fk = 0;
        if (P.add_mode == 1) fk = d.ci;
        else if (P.add_mode == 2) fk = d.k0 * 26 + d.ci;
        else if (P.add_mode == 3) fk = d.depth * 26 + d.ci;
        else if (P.add_mode == 4) fk = sk * 26 + d.ci;
        double logt = 0.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j].id[i]; ix[j] = k;
            double y = (cnt[j][k] * I[j] + P.a0) / (cnt[j][k + 1] + A1[j]);
            lg[j] = 1.0 - pow(y, -P.eps);
            double wj = wts[sk][j] + (P.add_mode > 0 ? wf[fk][j] : 0.0);
            logt += wj * log(y);
        }
        double p = 1.0 / (1.0 + exp(logt));
        int b = d.b;
        nats -= log(b ? p : 1.0 - p);
        double lr_eff = P.lr;
        if (P.depth_lr) lr_eff = P.lr * (d.depth + 1);
        else if (P.adapt_c1 > 0) lr_eff = P.adapt_c0 + P.adapt_c1 * pow(++scnt[sk], P.adapt_pow);
        double er = (b - p) / lr_eff;
        double fer = (b - p) / (lr_eff * P.flr_mul);
        for (int j = 0; j < n; j++) {
            wts[sk][j] -= er * lg[j];
            if (P.add_mode > 0) wf[fk][j] -= fer * lg[j];
            cnt[j][ix[j] + b]++;
        }
    }
    return nats / log(2.0) / log2(144.0);
}

// Simple JSON array extractor
vector<int> parse_arr(const string& s, const string& key) {
    auto p = s.find("\"" + key + "\"");
    p = s.find('[', p) + 1;
    auto q = s.find(']', p);
    string sub = s.substr(p, q - p);
    vector<int> out;
    size_t i = 0;
    while (i < sub.size()) {
        while (i < sub.size() && !isdigit(sub[i]) && sub[i] != '-') i++;
        if (i >= sub.size()) break;
        size_t j = i;
        while (j < sub.size() && (isdigit(sub[j]) || sub[j] == '-')) j++;
        out.push_back(stoi(sub.substr(i, j - i)));
        i = j;
    }
    return out;
}
double parse_num(const string& s, const string& key) {
    auto p = s.find("\"" + key + "\"");
    p = s.find(':', p) + 1;
    return stod(s.substr(p));
}
string parse_str(const string& s, const string& key) {
    auto p = s.find("\"" + key + "\"");
    p = s.find(':', p) + 1;
    p = s.find('"', p) + 1;
    auto q = s.find('"', p);
    return s.substr(p, q - p);
}

int main(int argc, char** argv) {
    string st_path = argc > 1 ? argv[1] : "wordle/exp/i/st_m0.json";
    ifstream f("wordle/wordle.txt"); string w;
    while (f >> w) { words.push_back(w); for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l)); }
    ifstream sf(st_path); string js((istreambuf_iterator<char>(sf)), istreambuf_iterator<char>());
    auto codes = parse_arr(js, "codes");
    auto Z = parse_arr(js, "Z");
    string Y = parse_str(js, "Y");
    Params base;
    base.lr = parse_num(js, "lr");
    base.w0d = parse_num(js, "w0d");

    build_decisions(Y, 0, 6);
    vector<Col> cols;
    for (int c : codes) cols.push_back(build_col(c));
    double b0 = eval_p(cols, Z, base);
    cout << "Loaded " << st_path << " n=" << codes.size() << " lr=" << base.lr << " w0d=" << base.w0d
         << " base_data=" << fixed << setprecision(3) << b0 << endl;

    cout << "\n--- 1. Per-depth lr (/K/~d, +3 B code!) ---" << endl;
    for (double k : {9.0, 10.0, 11.0, 12.0, 13.0, 14.0, 15.0}) {
        Params p = base; p.depth_lr = true; p.lr = k;
        double v = eval_p(cols, Z, p);
        cout << "  /" << k << "/~d -> " << v << " (delta " << (v - b0) << ")" << endl;
    }

    cout << "\n--- 2. Adaptive per-weight-set lr (c0 + c1 * n^pow) ---" << endl;
    for (double pw : {0.5, 1.0}) {
        for (double c0 : {10.0, 20.0, 30.0}) {
            for (double c1 : {0.1, 0.2, 0.35, 0.5, 0.001, 0.002}) {
                if (pw == 0.5 && c1 < 0.05) continue;
                if (pw == 1.0 && c1 > 0.05) continue;
                Params p = base; p.adapt_c0 = c0; p.adapt_c1 = c1; p.adapt_pow = pw;
                double v = eval_p(cols, Z, p);
                if (v < b0 - 1.0) cout << "  " << c0 << "+" << c1 << "*n^" << pw << " -> " << v << " (delta " << (v - b0) << ")" << endl;
            }
        }
    }

    cout << "\n--- 3. Additive fine weights on tuned M1 ---" << endl;
    const char* anames[] = {"none", "c", "!k+c", "d+c", "!k+d+c"};
    for (int am = 1; am <= 4; am++) {
        for (double fm : {1.0, 1.5, 2.0, 3.0}) {
            Params p = base; p.add_mode = am; p.flr_mul = fm;
            double v = eval_p(cols, Z, p);
            cout << "  add=" << setw(6) << left << anames[am] << " flr=" << fm << "*lr -> " << v << " (delta " << (v - b0) << ")" << endl;
        }
    }

    cout << "\n--- 4. Formula constants (a0, eps) ---" << endl;
    for (double a0 : {0.1, 0.15, 0.2, 0.25, 0.3, 0.4}) {
        Params p = base; p.a0 = a0;
        cout << "  a0=" << a0 << " -> " << eval_p(cols, Z, p) << endl;
    }
    for (double eps : {0.06, 0.08, 0.10, 0.12, 0.15}) {
        Params p = base; p.eps = eps; p.lr = base.lr * (eps / 0.1);
        cout << "  eps=" << eps << " -> " << eval_p(cols, Z, p) << endl;
    }
    return 0;
}
