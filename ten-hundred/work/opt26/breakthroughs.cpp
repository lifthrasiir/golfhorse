#include <iostream>
#include <vector>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <cstdio>
#include <functional>
using namespace std;

vector<string> WORDS;
unordered_set<string> WSET, PSET;

void load_words(const string& path) {
    ifstream fin(path);
    string w;
    while (fin >> w) {
        WORDS.push_back(w);
        WSET.insert(w);
        for (size_t i = 0; i <= w.size(); i++) PSET.insert(w.substr(0, i));
    }
}

struct Decision {
    int b, D, l;
    string s, u, p;
};

vector<Decision> gen_decisions(const string& ord, int m_mode = 0, int l_thresh = 6) {
    vector<Decision> decs;
    decs.reserve(22000);
    function<void(string,string,string)> dfs = [&](string s, string u, string p) {
        for (int l = 0; l <= 26; l++) {
            int bit_l = (l == 0) ? (WSET.count(s) ? 1 : 0) : (PSET.count(s + ord[l - 1]) ? 1 : 0);
            decs.push_back({bit_l, l, l, s, u, p});
            if (!bit_l) continue;
            if (l > 0) {
                char ch = ord[l - 1];
                char cl = (l > l_thresh ? '1' : '0');
                dfs(s + ch, u + cl, u + ch);
            }
            int has_more = 0;
            for (int k = l; k < 26; k++) if (PSET.count(s + ord[k])) { has_more = 1; break; }
            int mD = (~l) >> 3;
            if (m_mode == 1) mD = (~l) >> 2;
            else if (m_mode == 2) mD = (~l) >> 4;
            else if (m_mode == 3) mD = -1 - (l / 5);
            else if (m_mode == 4) mD = -1 - (l / 6);
            else if (m_mode == 5) mD = -1 - (l / 7);
            else if (m_mode == 6) mD = -1 - (l / 9);
            else if (m_mode == 7) mD = -1 - (l / 10);
            else if (m_mode == 8) mD = (l == 0 ? -9 : (~l) >> 3);
            else if (m_mode == 9) mD = -1 - (l > 0) - (l > 6) - (l > 14);
            else if (m_mode == 10) mD = -1 - l; // exact l!
            decs.push_back({has_more, mD, l, s, u, p});
            if (!has_more) break;
        }
    };
    dfs("", "2", "");
    return decs;
}

bool solve_spd(int n, vector<double>& A, vector<double>& b, vector<double>& x) {
    vector<double> L(n * n, 0.0);
    for (int i = 0; i < n; i++) {
        for (int j = 0; j <= i; j++) {
            double s = A[i * n + j];
            for (int k = 0; k < j; k++) s -= L[i * n + k] * L[j * n + k];
            if (i == j) { if (s <= 1e-12) return false; L[i * n + j] = sqrt(s); }
            else L[i * n + j] = s / L[j * n + j];
        }
    }
    vector<double> y(n);
    for (int i = 0; i < n; i++) {
        double s = b[i]; for (int k = 0; k < i; k++) s -= L[i * n + k] * y[k];
        y[i] = s / L[i * n + i];
    }
    x.assign(n, 0.0);
    for (int i = n - 1; i >= 0; i--) {
        double s = y[i]; for (int k = i + 1; k < n; k++) s -= L[k * n + i] * x[k];
        x[i] = s / L[i * n + i];
    }
    return true;
}

struct Dataset {
    int nk = 0;
    vector<vector<pair<int, double>>> rows;
    vector<double> bias; // fixed per-row bias ln(t0)
    vector<int> bits;
};

double eval_loss(const Dataset& ds, const vector<double>& w) {
    double nats = 0.0;
    for (size_t i = 0; i < ds.rows.size(); i++) {
        double z = ds.bias[i];
        for (auto& kv : ds.rows[i]) z += w[kv.first] * kv.second;
        if (ds.bits[i]) nats += (z > 0 ? z + log1p(exp(-z)) : log1p(exp(z)));
        else nats += (z < 0 ? -z + log1p(exp(z)) : log1p(exp(-z)));
    }
    return nats / log(142.0);
}

vector<double> fit_newton(const Dataset& ds, int iters = 14) {
    int W = ds.nk;
    vector<double> w(W, 0.0);
    for (int it = 0; it < iters; it++) {
        vector<double> g(W, 0.0), H(W * W, 0.0);
        for (int i = 0; i < W; i++) H[i * W + i] = 1e-2;
        for (size_t r = 0; r < ds.rows.size(); r++) {
            double z = ds.bias[r];
            for (auto& kv : ds.rows[r]) z += w[kv.first] * kv.second;
            double p1 = 1.0 / (1.0 + exp(max(-30.0, min(30.0, z))));
            double e = ds.bits[r] ? (1.0 - p1) : -p1;
            double pq = p1 * (1.0 - p1);
            const auto& row = ds.rows[r];
            for (size_t a = 0; a < row.size(); a++) {
                int ia = row[a].first; double xa = row[a].second;
                g[ia] += e * xa;
                for (size_t b = 0; b < row.size(); b++) {
                    int ib = row[b].first; double xb = row[b].second;
                    H[ia * W + ib] += pq * xa * xb;
                }
            }
        }
        vector<double> step;
        if (!solve_spd(W, H, g, step)) break;
        for (int i = 0; i < W; i++) w[i] -= max(-0.5, min(0.5, step[i]));
    }
    return w;
}

double quantize_cd(const Dataset& ds, const vector<double>& wcont, const vector<double>& levels) {
    int W = ds.nk, L = levels.size(), N = ds.rows.size();
    vector<int> q(W, 0);
    for (int i = 0; i < W; i++) {
        int best = 0; double bd = 1e9;
        for (int k = 0; k < L; k++) {
            double d = fabs(levels[k] - wcont[i]);
            if (d < bd) { bd = d; best = k; }
        }
        q[i] = best;
    }
    vector<double> w(W);
    for (int i = 0; i < W; i++) w[i] = levels[q[i]];
    vector<double> z(N);
    vector<vector<pair<int, double>>> w_to_rows(W);
    for (int r = 0; r < N; r++) {
        z[r] = ds.bias[r];
        for (auto& kv : ds.rows[r]) {
            z[r] += w[kv.first] * kv.second;
            w_to_rows[kv.first].push_back({r, kv.second});
        }
    }
    auto row_loss = [&](int r, double zv) {
        if (ds.bits[r]) return zv > 0 ? zv + log1p(exp(-zv)) : log1p(exp(zv));
        else return zv < 0 ? -zv + log1p(exp(zv)) : log1p(exp(-zv));
    };
    for (int pass = 0; pass < 10; pass++) {
        bool changed = false;
        for (int wi = 0; wi < W; wi++) {
            int best_k = q[wi]; double best_diff = 0.0;
            for (int k = 0; k < L; k++) {
                if (k == q[wi]) continue;
                double dw = levels[k] - levels[q[wi]];
                double diff = 0.0;
                for (auto& rx : w_to_rows[wi]) {
                    int r = rx.first;
                    diff += row_loss(r, z[r] + dw * rx.second) - row_loss(r, z[r]);
                }
                if (diff < best_diff - 1e-12) { best_diff = diff; best_k = k; }
            }
            if (best_k != q[wi]) {
                double dw = levels[best_k] - levels[q[wi]];
                for (auto& rx : w_to_rows[wi]) z[rx.first] += dw * rx.second;
                q[wi] = best_k; w[wi] = levels[best_k]; changed = true;
            }
        }
        if (!changed) break;
    }
    return eval_loss(ds, w);
}

static inline string slice_end(const string& v, int j) {
    if (j <= 0) return j == 0 ? v : "";
    if ((int)v.size() <= j) return v;
    return v.substr(v.size() - j);
}

vector<double> make_lin(int n, double lo, double hi) {
    vector<double> v(n);
    for (int i = 0; i < n; i++) v[i] = lo + (hi - lo) * i / (n - 1);
    return v;
}

struct Cfg {
    string name;
    bool anchor_ck = false;     // add !v[j] to count key!
    bool s_caret = false;       // prepend '^' to s!
    double t0 = 1.0;            // initial t (1, 2, 3, 5)
    double t0_E = -1, t0_M = -1, t0_L = -1;
    int prior_mode = 0;         // 0:[3,1], 1:[j,1], 2:[j+1,1], 3:[6-j,1], 4:[j+2,1]
    int inc_mode = 0;           // 0:+=6, 1:+=j*2, 2:+=j+3, 3:cap/halve, 4:leak 0.1, 5:leak 0.25, 6:sqrt-like, 7:sublinear
    bool use_p = false;
    bool add_cand_cls_in_D = false; // [D, +(D>6)] loop!
    bool use_own_w = false;
    bool drop_short_w = false;
    double leak = 0.0;
    double cap = 1e9;
};

Dataset build(const vector<Decision>& decs, const Cfg& cfg) {
    Dataset ds;
    unordered_map<string, pair<double, double>> cnt;
    cnt.reserve(65536);
    unordered_map<string, int> wid;
    auto get_wid = [&](const string& wk) -> int {
        auto it = wid.find(wk);
        if (it != wid.end()) return it->second;
        int id = ds.nk++; wid[wk] = id; return id;
    };
    int orders[4] = {3, 1, 2, 5};
    for (const auto& d : decs) {
        vector<pair<int, double>> raw;
        vector<pair<double, double>*> upd;
        vector<int> upd_j;
        string dt = (d.D == 0 ? "E" : (d.D < 0 ? "M" : "L"));
        double t0 = cfg.t0;
        if (cfg.t0_E > 0 && d.D == 0) t0 = cfg.t0_E;
        if (cfg.t0_M > 0 && d.D < 0) t0 = cfg.t0_M;
        if (cfg.t0_L > 0 && d.D > 0) t0 = cfg.t0_L;

        string s_use = cfg.s_caret ? ("^" + d.s) : d.s;
        vector<string> vs = {s_use, d.u};
        if (cfg.use_p) vs.push_back(d.p);

        vector<string> Ds_list = {to_string(d.D)};
        if (cfg.add_cand_cls_in_D) Ds_list.push_back(d.D > 0 ? (d.l > 6 ? "C" : "V") : ("X" + dt));

        for (size_t di = 0; di < Ds_list.size(); di++) {
            const string& Ds = Ds_list[di];
            for (int j : orders) {
                for (int k = 0; k < (int)vs.size(); k++) {
                    const string& v = vs[k];
                    string sl = slice_end(v, j);
                    bool not_vj = (j >= (int)v.size());
                    string ck = sl + to_string(j) + Ds + (cfg.anchor_ck ? (not_vj ? "!" : "") : "");
                    auto it = cnt.find(ck);
                    if (it == cnt.end()) {
                        double p0 = 3.0, p1 = 1.0;
                        if (cfg.prior_mode == 1) p0 = j;
                        else if (cfg.prior_mode == 2) p0 = j + 1;
                        else if (cfg.prior_mode == 3) p0 = 6 - j;
                        else if (cfg.prior_mode == 4) p0 = j + 2;
                        it = cnt.emplace(ck, make_pair(p0, p1)).first;
                    }
                    bool v_lt_s = (v < s_use);
                    string wk = dt + "_" + to_string(j) + "_" + to_string(cfg.use_own_w ? k : (int)v_lt_s)
                                + (cfg.drop_short_w ? "" : ("_" + to_string(not_vj)))
                                + (di > 0 ? "_C" : "");
                    raw.push_back({get_wid(wk), log(it->second.first / it->second.second)});
                    upd.push_back(&it->second);
                    upd_j.push_back(j);
                }
            }
        }
        sort(raw.begin(), raw.end());
        vector<pair<int, double>> agg;
        for (auto& kv : raw) {
            if (!agg.empty() && agg.back().first == kv.first) agg.back().second += kv.second;
            else agg.push_back(kv);
        }
        ds.rows.push_back(std::move(agg));
        ds.bias.push_back(log(t0));
        ds.bits.push_back(d.b);
        for (size_t i = 0; i < upd.size(); i++) {
            auto* p = upd[i];
            int j = upd_j[i];
            double inc = 6.0;
            if (cfg.inc_mode == 1) inc = j * 2.0;
            else if (cfg.inc_mode == 2) inc = j + 3.0;
            if (cfg.inc_mode == 7) { // sublinear: inc / sqrt(1 + (c0+c1)/30)
                inc = 6.0 / sqrt(1.0 + (p->first + p->second) / 50.0);
            }
            if (d.b) p->second += inc;
            else p->first += inc;
            if (cfg.leak > 0) { p->first += cfg.leak; p->second += cfg.leak; }
            if (p->first + p->second > cfg.cap) { p->first *= 0.5; p->second *= 0.5; }
        }
    }
    return ds;
}

int main() {
    load_words("/Users/senokay/Works/git/golfhorse/ten-hundred/ten-hundred.txt");
    string ord = "oeiauyrlhntspgwcmdkfbvzxqj";
    auto decs = gen_decisions(ord);
    auto l8 = make_lin(8, -0.4, 0.6);

    auto run = [&](const vector<Decision>& d, const Cfg& cfg) {
        auto ds = build(d, cfg);
        auto w = fit_newton(ds);
        double lc = eval_loss(ds, w);
        double q8 = quantize_cd(ds, w, l8);
        double s8 = ds.nk * 3.0 / log2(142.0);
        printf("%-36s | K=%2d | cont=%7.2f | q8=%7.2f | q8+s8=%7.2f\n",
               cfg.name.c_str(), ds.nk, lc, q8, q8 + s8);
    };

    cout << "=== 1. ANCHORING, T0 BIAS, PRIORS, COUNT CAPPING/LEAK ===\n";
    run(decs, Cfg{"Baseline"});
    { Cfg c{"anchor !v[j] in ckey (+4B)"}; c.anchor_ck = true; run(decs, c); }
    { Cfg c{"s starts with '^'"}; c.s_caret = true; run(decs, c); }
    { Cfg c{"s starts with '^' + no !v[j] w"}; c.s_caret = true; c.drop_short_w = true; run(decs, c); }
    { Cfg c{"t0 = 2 (0B: [3,1,t=2,5])"}; c.t0 = 2.0; run(decs, c); }
    { Cfg c{"t0 = 3 (0B: [t=3,1,2,5])"}; c.t0 = 3.0; run(decs, c); }
    { Cfg c{"t0 = 5 (0B: [3,1,2,t=5])"}; c.t0 = 5.0; run(decs, c); }
    { Cfg c{"t0 = 0.5"}; c.t0 = 0.5; run(decs, c); }
    { Cfg c{"t0 = (E:3, M:1, L:5)"}; c.t0_E=3; c.t0_M=1; c.t0_L=5; run(decs, c); }
    { Cfg c{"t0 = (E:2, M:1, L:3)"}; c.t0_E=2; c.t0_M=1; c.t0_L=3; run(decs, c); }
    { Cfg c{"prior [j, 1] (0B!)"}; c.prior_mode = 1; run(decs, c); }
    { Cfg c{"prior [j+1, 1]"}; c.prior_mode = 2; run(decs, c); }
    { Cfg c{"prior [6-j, 1]"}; c.prior_mode = 3; run(decs, c); }
    { Cfg c{"prior [j+2, 1]"}; c.prior_mode = 4; run(decs, c); }
    { Cfg c{"inc += j*2"}; c.inc_mode = 1; run(decs, c); }
    { Cfg c{"inc += j+3"}; c.inc_mode = 2; run(decs, c); }
    { Cfg c{"leak 0.1"}; c.leak = 0.1; run(decs, c); }
    { Cfg c{"leak 0.25"}; c.leak = 0.25; run(decs, c); }
    { Cfg c{"leak 0.5"}; c.leak = 0.5; run(decs, c); }
    { Cfg c{"cap 100 (halve)"}; c.cap = 100; run(decs, c); }
    { Cfg c{"cap 200 (halve)"}; c.cap = 200; run(decs, c); }
    { Cfg c{"cap 500 (halve)"}; c.cap = 500; run(decs, c); }
    { Cfg c{"sublinear inc"}; c.inc_mode = 7; run(decs, c); }
    { Cfg c{"[D, D>6] cand_cls loop (own)"}; c.add_cand_cls_in_D = true; run(decs, c); }
    { Cfg c{"[s,u,p] + anchor !v[j] + v<$"}; c.use_p = true; c.anchor_ck = true; run(decs, c); }
    { Cfg c{"[s,u,p] + s_caret + v<$"}; c.use_p = true; c.s_caret = true; run(decs, c); }
    { Cfg c{"[s,u,p] + t0=3 + v<$"}; c.use_p = true; c.t0 = 3.0; run(decs, c); }

    cout << "\n=== 2. M BUCKETS ON BASELINE [s, u] ===\n";
    const char* mn[] = {"~l>>3", "~l>>2", "~l>>4", "-1-l/5", "-1-l/6", "-1-l/7", "-1-l/9", "-1-l/10", "l?~l>>3:-9", "4bkt", "-1-l"};
    for (int mm = 0; mm <= 10; mm++) {
        auto dm = gen_decisions(ord, mm, 6);
        run(dm, Cfg{string("M = ") + mn[mm]});
    }

    cout << "\n=== 3. VOWEL THRESHOLD l > k ON BASELINE [s, u] ===\n";
    for (int lt : {4, 5, 6, 7, 8, 9, 10, 12}) {
        auto dl = gen_decisions(ord, 0, lt);
        run(dl, Cfg{"l > " + to_string(lt)});
    }
    return 0;
}
