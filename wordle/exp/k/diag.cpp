#include <iostream>
#include <fstream>
#include <iomanip>
#include <vector>
#include <string>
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
static const double INV_LOG2_144 = 1.0 / log2(144.0);
static const double INV_LN2 = 1.0 / log(2.0);
static const int NTHREADS = 3;
static const int LUT_N = 1024;

struct Dec { uint8_t el_ex[9], el_vc[9], depth, k0, ci, b; };
static vector<string> words;
static unordered_set<string> pre[6];
static int yidx[128];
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
            Dec dec{}; dec.depth = d; dec.k0 = (k == 0); dec.ci = ci; dec.b = b;
            dec.el_ex[0] = ci; dec.el_vc[0] = (ci < 6);
            for (int p = 0; p < 4; p++) {
                int sp_idx = p - (4 - d);
                if (sp_idx < 0) { dec.el_ex[1+p] = 26; dec.el_vc[1+p] = 1; }
                else { int ch = (unsigned char)s[sp_idx]; dec.el_ex[1+p] = yidx[ch]; dec.el_vc[1+p] = (yidx[ch] < 6); }
            }
            dec.el_ex[5] = (q < 0 ? 26 : yidx[q]);
            dec.el_vc[5] = (q < 0 ? 1 : (yidx[q] < 6));
            dec.el_ex[6] = (d == 4) ? (4 + ci) : d;
            dec.el_vc[6] = (d == 4) ? (ci < 6) : 1;
            dec.el_ex[7] = k; dec.el_vc[7] = 1;
            int dbl = 0; for (int u = 0; u + 1 < (int)sc.size(); u++) if (sc[u] == sc[u+1]) { dbl = 1; break; }
            dec.el_ex[8] = dbl; dec.el_vc[8] = 1;
            D.push_back(dec);
            if (b) { if (d < 4) rec(sc); k++; q = c; }
        }
    };
    rec(""); N_DEC = (int)D.size();
}

struct Col { vector<int> id; int n = 0; };
Col build_col(int code) {
    int dig[9], tmp = code;
    for (int i = 0; i < 9; i++) { dig[i] = tmp % 3; tmp /= 3; }
    Col col; col.id.resize(N_DEC);
    unordered_map<uint64_t, int> mp; mp.reserve(16384);
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; uint64_t k = 0;
        for (int j = 0; j < 9; j++) {
            uint64_t v = (dig[j] == 1) ? d.el_ex[j] : (dig[j] == 2 ? d.el_vc[j] : 0);
            k = (k << 5) | v;
        }
        auto it = mp.find(k);
        int id = (it == mp.end()) ? (mp[k] = (int)mp.size()) : it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size(); return col;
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
string parse_str(const string& s, const string& key) {
    auto p = s.find("\"" + key + "\""); p = s.find(':', p) + 1; p = s.find('"', p) + 1;
    return s.substr(p, s.find('"', p) - p);
}
void run_par(int njobs, function<void(int)> fn) {
    atomic<int> nxt(0); vector<thread> ts;
    for (int t = 0; t < NTHREADS; t++) ts.emplace_back([&]{ while (true) { int i = nxt.fetch_add(1); if (i >= njobs) break; fn(i); } });
    for (auto& t : ts) t.join();
}

struct Opt {
    double eps = 0.03;
    bool pos_pow = false;
    double a = 7.0, b_j = 1.0; // denom = a + b_j * j
    double d_add = 0.0;        // + d_add * (depth-4)
    double i_add = 0.0;        // + i_add * progress (0..7400, simulating payload char idx i!)
    double i_pow = 1.0;        // i**i_pow
    double ne_add = 0.0;       // + ne_add * count_of_E
    double ne_pow = 1.0;       // count_of_E**ne_pow
    double inv_ne_k = 0.0;     // adaptive: lr_mult = 1 + inv_ne_k / (inv_ne_c + nE)
    double inv_ne_c = 100.0;
    int shared_mode = 0;       // 0: std 10 sets, 1: global+local, 2: depth+k0 additive, 3: merge d<=1, 4: merge d<=2, 5: inherit from prev
    double g_lr_mult = 0.5;
    double w0d = 240.0;
    int apm_mode = 0;          // 0: none, 1: APM(d, p_bkt), 2: APM(E, p_bkt), 3: APM(c, p_bkt)
    double apm_w = 0.5;
    bool diag_print = false;
};

static vector<double> prog_i; // simulated payload char index i (0..7400) proportional to cumulative bits!

double eval_opt(const vector<const Col*>& cols, const vector<int>& Z, const Opt& o) {
    int n = (int)cols.size();
    vector<double> I(n), a1(n);
    vector<double> ln0(n * LUT_N), pn0(n * LUT_N), ln1(n * LUT_N), pn1(n * LUT_N);
    double sgn = o.pos_pow ? 1.0 : -1.0;
    for (int j = 0; j < n; j++) {
        I[j] = pow(2.0, 1.0 - Z[j] % 8);
        a1[j] = pow(0.9, Z[j]) * 225.0;
        int off = j * LUT_N;
        for (int k = 0; k < LUT_N; k++) {
            double vn = k * I[j] + 0.2;
            ln0[off + k] = log(vn); pn0[off + k] = pow(vn, sgn * o.eps);
            double vd = k + a1[j];
            ln1[off + k] = log(vd); pn1[off + k] = pow(vd, -sgn * o.eps);
        }
    }
    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j]->n, 0);

    double wts[10][64] = {}, wg[64] = {}, wd[5][64] = {}, wk[2][64] = {};
    bool init[10] = {};
    int ne[10] = {};
    for (int j = 0; j < n; j++) wg[j] = j / o.w0d;
    double lg[64]; int ix[64];

    // APM state (if enabled)
    vector<double> apm_n0(26 * 32, 0.5), apm_n1(26 * 32, 0.5);

    double nats = 0.0;
    double by_d[5] = {}, by_dk[10] = {}, by_q[4] = {};
    int cnt_dk[10] = {};
    double cum_bits = 0.0;

    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i];
        int sk = d.depth * 2 + d.k0;
        if (o.shared_mode == 3 && d.depth <= 1) sk = 2 + d.k0;
        if (o.shared_mode == 4 && d.depth <= 2) sk = 4 + d.k0;
        if (!init[sk]) {
            init[sk] = true;
            for (int j = 0; j < n; j++) {
                if (o.shared_mode == 1 || o.shared_mode == 2) wts[sk][j] = 0.0;
                else wts[sk][j] = j / o.w0d;
            }
        }
        double* w = wts[sk]; double logt = 0.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j]->id[i]; ix[j] = k;
            int n0 = cnt[j][k], n1 = cnt[j][k + 1], off = j * LUT_N;
            double ly, pn, pd;
            if (n0 < LUT_N) { ly = ln0[off + n0]; pn = pn0[off + n0]; }
            else { double v = n0 * I[j] + 0.2; ly = log(v); pn = pow(v, sgn * o.eps); }
            if (n1 < LUT_N) { ly -= ln1[off + n1]; pd = pn1[off + n1]; }
            else { double v = n1 + a1[j]; ly -= log(v); pd = pow(v, -sgn * o.eps); }
            lg[j] = o.pos_pow ? (pn * pd - 1.0) : (1.0 - pn * pd);
            double wj = (o.shared_mode == 1) ? (wg[j] + w[j]) :
                        (o.shared_mode == 2) ? (wg[j] + wd[d.depth][j] + wk[d.k0][j]) : w[j];
            logt += wj * ly;
        }
        double p = 1.0 / (1.0 + exp(logt));
        double p_use = p;
        int apm_idx = 0;
        if (o.apm_mode) {
            int pb = min(31, max(0, (int)((logt + 8.0) * 2.0)));
            int ctx = (o.apm_mode == 1) ? d.depth : (o.apm_mode == 2 ? sk : d.ci);
            apm_idx = ctx * 32 + pb;
            double pa = apm_n1[apm_idx] / (apm_n0[apm_idx] + apm_n1[apm_idx]);
            p_use = (1.0 - o.apm_w) * p + o.apm_w * pa;
        }
        int b = d.b;
        double loss = -log(b ? p_use : 1.0 - p_use);
        nats += loss;
        cum_bits += loss * INV_LN2;
        if (o.diag_print) {
            by_d[d.depth] += loss;
            by_dk[d.depth * 2 + d.k0] += loss;
            cnt_dk[d.depth * 2 + d.k0]++;
            by_q[min(3, i * 4 / N_DEC)] += loss;
        }
        if (o.apm_mode) {
            if (b) apm_n1[apm_idx] += 1.0; else apm_n0[apm_idx] += 1.0;
        }

        double er = (b - p);
        double cur_i = cum_bits / 9.0; // ~0..7400 UTF-16 chars!
        double extra_den = o.d_add * (d.depth - 4)
                         + (o.i_add != 0.0 ? o.i_add * pow(cur_i + 1.0, o.i_pow) : 0.0)
                         + (o.ne_add != 0.0 ? o.ne_add * pow(ne[sk] + 1.0, o.ne_pow) : 0.0);
        double mult_lr = (o.inv_ne_k != 0.0) ? (1.0 + o.inv_ne_k / (o.inv_ne_c + ne[sk])) : 1.0;
        ne[sk]++;
        for (int j = 0; j < n; j++) {
            double den = o.a + o.b_j * j + extra_den;
            if (den < 0.5) den = 0.5;
            double step = er * lg[j] * mult_lr / den;
            if (o.shared_mode == 1) { wg[j] -= step * o.g_lr_mult; w[j] -= step; }
            else if (o.shared_mode == 2) { wg[j] -= step * 0.4; wd[d.depth][j] -= step * 0.6; wk[d.k0][j] -= step * 0.4; }
            else w[j] -= step;
            cnt[j][ix[j] + b]++;
        }
    }
    if (o.diag_print) {
        cout << "\n--- ENTROPY BREAKDOWN (bytes = nats / ln(144)) ---" << endl;
        for (int dd = 0; dd < 5; dd++) {
            double b0 = by_dk[dd*2] * INV_LN2 * INV_LOG2_144;
            double b1 = by_dk[dd*2+1] * INV_LN2 * INV_LOG2_144;
            cout << "  depth " << dd << ": total=" << setw(8) << (b0+b1)
                 << " | k>0: " << setw(8) << b0 << " (n=" << setw(6) << cnt_dk[dd*2] << ")"
                 << " | k=0: " << setw(8) << b1 << " (n=" << setw(6) << cnt_dk[dd*2+1] << ")" << endl;
        }
        cout << "  by quarter of trie:";
        for (int q = 0; q < 4; q++) cout << " Q" << q << "=" << (by_q[q] * INV_LN2 * INV_LOG2_144);
        cout << endl;
    }
    return nats * INV_LN2 * INV_LOG2_144;
}

int main() {
    ifstream wf("/Users/senokay/Works/git/golfhorse/wordle/wordle.txt");
    string w;
    while (wf >> w) { words.push_back(w); for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l)); }

    ifstream sf("/Users/senokay/Works/git/golfhorse/wordle/exp/k/base_9907.json");
    string js((istreambuf_iterator<char>(sf)), istreambuf_iterator<char>());
    string Y = parse_str(js, "Y");
    vector<int> codes = parse_arr(js, "codes");
    vector<int> Z = parse_arr(js, "Z");
    int n = (int)codes.size();
    build_decisions(Y);
    vector<Col> cols_obj(n); vector<const Col*> cols(n);
    for (int j = 0; j < n; j++) { cols_obj[j] = build_col(codes[j]); cols[j] = &cols_obj[j]; }

    Opt base_o; base_o.diag_print = true;
    double base = eval_opt(cols, Z, base_o);
    cout << fixed << setprecision(4) << "BASE: " << base << " B" << endl;

    cout << "\n=== A. GLOBAL PROGRESS `i`-DECAYING LR (NO EXTRA STATE! ONLY +4..6B CODE!) ===" << endl;
    // Test denom = a + b_j*j + i_add * i^p  with eps in {.02, .03, .04, .05} and pos_pow=true (-1B code!)
    for (bool pos : {true, false}) {
        for (double eps : {0.02, 0.03, 0.04, 0.05, 0.06}) {
            double best = 1e18, ba=0, bi=0, bp=1;
            vector<tuple<double,double,double>> grid;
            for (double a : {1.0, 2.0, 3.0, 4.0, 5.0, 7.0})
                for (double p : {0.5, 1.0})
                    for (double ia : {0.0, 0.0005, 0.001, 0.002, 0.004, 0.008, 0.015, 0.05, 0.1, 0.2, 0.4})
                        if ((p == 1.0 && ia <= 0.02) || (p == 0.5 && (ia == 0.0 || ia >= 0.05)))
                            grid.push_back({a, ia, p});
            vector<double> sc(grid.size());
            run_par((int)grid.size(), [&](int idx) {
                Opt o; o.pos_pow = pos; o.eps = eps;
                o.a = get<0>(grid[idx]); o.i_add = get<1>(grid[idx]); o.i_pow = get<2>(grid[idx]);
                sc[idx] = eval_opt(cols, Z, o);
            });
            int k = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            cout << (pos ? "  r^(+eps)-1 " : "  1-r^(-eps) ") << "eps=" << setw(4) << eps
                 << " best: " << sc[k] << " (" << showpos << sc[k]-base << noshowpos
                 << " B) at a=" << get<0>(grid[k]) << " i_add=" << get<1>(grid[k]) << " p=" << get<2>(grid[k]) << endl;
        }
    }

    cout << "\n=== B. PER-WEIGHT-SET ADAPTIVE LR (n_E) ===" << endl;
    {
        vector<tuple<double,double,double,double>> grid;
        for (double eps : {0.02, 0.03, 0.05})
            for (double a : {1.0, 2.0, 4.0})
                for (double ne : {0.0001, 0.0003, 0.001, 0.003, 0.02, 0.05, 0.1})
                    for (double p : {0.5, 1.0})
                        if ((p==1.0 && ne<=0.005) || (p==0.5 && ne>=0.01))
                            grid.push_back({eps, a, ne, p});
        vector<double> sc(grid.size());
        run_par((int)grid.size(), [&](int idx) {
            Opt o; o.pos_pow = true; o.eps = get<0>(grid[idx]); o.a = get<1>(grid[idx]);
            o.ne_add = get<2>(grid[idx]); o.ne_pow = get<3>(grid[idx]);
            sc[idx] = eval_opt(cols, Z, o);
        });
        int k = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
        cout << "  denom a+j+c*nE^p best: " << sc[k] << " (" << showpos << sc[k]-base << noshowpos
             << " B) at eps=" << get<0>(grid[k]) << " a=" << get<1>(grid[k]) << " c=" << get<2>(grid[k]) << " p=" << get<3>(grid[k]) << endl;
    }
    {
        vector<tuple<double,double,double,double>> grid;
        for (double eps : {0.02, 0.03})
            for (double a : {3.0, 5.0, 7.0})
                for (double K : {100.0, 300.0, 800.0, 2000.0})
                    for (double C : {30.0, 100.0, 300.0})
                        grid.push_back({eps, a, K, C});
        vector<double> sc(grid.size());
        run_par((int)grid.size(), [&](int idx) {
            Opt o; o.pos_pow = true; o.eps = get<0>(grid[idx]); o.a = get<1>(grid[idx]);
            o.inv_ne_k = get<2>(grid[idx]); o.inv_ne_c = get<3>(grid[idx]);
            sc[idx] = eval_opt(cols, Z, o);
        });
        int k = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
        cout << "  mult (1 + K/(C+nE)) best: " << sc[k] << " (" << showpos << sc[k]-base << noshowpos
             << " B) at eps=" << get<0>(grid[k]) << " a=" << get<1>(grid[k]) << " K=" << get<2>(grid[k]) << " C=" << get<3>(grid[k]) << endl;
    }

    cout << "\n=== C. WEIGHT-SET SHARING / HIERARCHICAL WEIGHTS ===" << endl;
    for (int sm : {1, 2, 3, 4}) {
        double best = 1e18, bg = 0;
        for (double gm : {0.2, 0.4, 0.6, 1.0}) {
            Opt o; o.shared_mode = sm; o.g_lr_mult = gm;
            double v = eval_opt(cols, Z, o);
            if (v < best) { best = v; bg = gm; }
            if (sm >= 2) break;
        }
        const char* snm[5] = {"", "global+local", "global+d+k0", "merge d<=1", "merge d<=2"};
        cout << "  " << setw(15) << snm[sm] << " (g=" << bg << "): " << best << " (" << showpos << best-base << noshowpos << " B)" << endl;
    }

    cout << "\n=== D. SECONDARY SYMBOL ESTIMATION (APM) ON TOP OF 9907 ===" << endl;
    for (int am : {1, 2, 3}) {
        double best = 1e18, bw = 0;
        for (double aw : {0.05, 0.1, 0.2, 0.3, 0.5, 0.7}) {
            Opt o; o.apm_mode = am; o.apm_w = aw;
            double v = eval_opt(cols, Z, o);
            if (v < best) { best = v; bw = aw; }
        }
        const char* anm[4] = {"", "APM(d, p)", "APM(E, p)", "APM(c, p)"};
        cout << "  " << setw(12) << anm[am] << " (w=" << bw << "): " << best << " (" << showpos << best-base << noshowpos << " B)" << endl;
    }

    cout << "\n=== E. 1-PASS ORDERING ON /++j (-3B CODE) & /(2+j) (-1B CODE) & /(3+j) (-1B CODE) ===" << endl;
    for (auto [eps, a, cd] : vector<tuple<double,double,int>>{{0.015, 1.0, -2}, {0.02, 1.0, -3}, {0.02, 2.0, -1}, {0.02, 3.0, -1}}) {
        auto c_ord = cols; auto z_ord = Z;
        Opt o; o.pos_pow = true; o.eps = eps; o.a = a;
        double cur = eval_opt(c_ord, z_ord, o);
        double init_v = cur;
        for (int step = 0; step < 6; step++) {
            vector<pair<int,int>> pairs;
            for (int x = 0; x < n; x++) for (int y = x+1; y < n; y++) pairs.push_back({x,y});
            vector<double> sc(pairs.size());
            run_par((int)pairs.size(), [&](int idx) {
                auto cc = c_ord; auto zz = z_ord;
                swap(cc[pairs[idx].first], cc[pairs[idx].second]);
                swap(zz[pairs[idx].first], zz[pairs[idx].second]);
                sc[idx] = eval_opt(cc, zz, o);
            });
            int bi = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[bi] < cur - 0.02) {
                swap(c_ord[pairs[bi].first], c_ord[pairs[bi].second]);
                swap(z_ord[pairs[bi].first], z_ord[pairs[bi].second]);
                cur = sc[bi];
            } else break;
        }
        cout << "  r^(+" << eps << ")-1 / (" << (int)a << "+j) (code" << showpos << cd << noshowpos
             << "): init=" << showpos << init_v-base << " ord=" << cur-base
             << " NET=" << (cur-base+cd) << noshowpos << " B" << endl;
    }

    return 0;
}
