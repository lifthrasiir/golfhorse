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

vector<Decision> gen_decisions(const string& ord) {
    vector<Decision> decs;
    decs.reserve(22000);
    function<void(string,string,string)> dfs = [&](string s, string u, string p) {
        for (int l = 0; l <= 26; l++) {
            int bit_l = (l == 0) ? (WSET.count(s) ? 1 : 0) : (PSET.count(s + ord[l - 1]) ? 1 : 0);
            decs.push_back({bit_l, l, l, s, u, p});
            if (!bit_l) continue;
            if (l > 0) {
                char ch = ord[l - 1];
                char cl = (l > 6 ? '1' : '0');
                dfs(s + ch, u + cl, u + ch);
            }
            int has_more = 0;
            for (int k = l; k < 26; k++) if (PSET.count(s + ord[k])) { has_more = 1; break; }
            decs.push_back({has_more, (~l) >> 3, l, s, u, p});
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
    vector<string> wnames;
    vector<vector<pair<int, double>>> rows;
    vector<double> bias;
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

vector<double> fit_newton(const Dataset& ds, int iters = 15) {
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

struct UCfg {
    string name;
    int unseen_mode = 0;
    // 0: baseline (normal [p0,p1])
    // 1: skip unseen (n==0 -> contribute 0)
    // 2: separate unseen flag in wkey (n==0 vs n>0)
    // 3: separate seen-bucket (n==0, n==1, n>=2)
    // 4: scale x by n/(n+k)
    // 5: symmetric prior [1,1] for unseen, [p0,p1] after? (same as skip unseen with [p0,p1] after 1st obs!)
    // 6: skip unseen ONLY for s (not u)
    // 7: skip unseen ONLY for j>=3
    double scale_k = 1.0;
    double p0 = 3.0, p1 = 1.0, inc = 6.0;
    bool add_o0 = false;
    bool add_bias = false;
    double fixed_t0 = 1.0;
    bool drop_short = false;
    bool use_p = false;
    bool own_w = false;
    vector<int> orders = {3, 1, 2, 5};
    bool print_w = false;
};

struct Cell { double c0, c1; int n; };

Dataset build_u(const vector<Decision>& decs, const UCfg& cfg) {
    Dataset ds;
    unordered_map<string, Cell> cnt;
    cnt.reserve(65536);
    unordered_map<string, int> wid;
    auto get_wid = [&](const string& wk) -> int {
        auto it = wid.find(wk);
        if (it != wid.end()) return it->second;
        int id = ds.nk++; wid[wk] = id; ds.wnames.push_back(wk); return id;
    };

    for (const auto& d : decs) {
        vector<pair<int, double>> raw;
        vector<Cell*> upd;
        string dt = (d.D == 0 ? "E" : (d.D < 0 ? "M" : "L"));
        string Ds = to_string(d.D);
        vector<string> vs = {d.s, d.u};
        if (cfg.use_p) vs.push_back(d.p);

        for (int j : cfg.orders) {
            for (int k = 0; k < (int)vs.size(); k++) {
                const string& v = vs[k];
                string sl = slice_end(v, j);
                string ck = sl + to_string(j) + Ds;
                auto it = cnt.find(ck);
                if (it == cnt.end()) it = cnt.emplace(ck, Cell{cfg.p0, cfg.p1, 0}).first;
                Cell& cell = it->second;
                bool not_vj = (j >= (int)v.size());
                int wk_vi = cfg.own_w ? k : (int)(v < d.s);
                string wk = dt + "_" + to_string(j) + "_" + to_string(wk_vi) + (cfg.drop_short ? "" : ("_" + to_string(not_vj)));

                double x = log(cell.c0 / cell.c1);
                bool emit = true;
                if (cfg.unseen_mode == 1) {
                    if (cell.n == 0) emit = false;
                } else if (cfg.unseen_mode == 2) {
                    wk += (cell.n == 0 ? "_U" : "_S");
                } else if (cfg.unseen_mode == 3) {
                    wk += (cell.n == 0 ? "_0" : (cell.n == 1 ? "_1" : "_2"));
                } else if (cfg.unseen_mode == 4) {
                    x *= (double)cell.n / (cell.n + cfg.scale_k);
                } else if (cfg.unseen_mode == 6) {
                    if (k == 0 && cell.n == 0) emit = false;
                } else if (cfg.unseen_mode == 7) {
                    if (j >= 3 && cell.n == 0) emit = false;
                }
                if (emit) raw.push_back({get_wid(wk), x});
                upd.push_back(&cell);
            }
        }
        if (cfg.add_o0) {
            string ck = "O0|" + Ds;
            auto it = cnt.find(ck);
            if (it == cnt.end()) it = cnt.emplace(ck, Cell{cfg.p0, cfg.p1, 0}).first;
            raw.push_back({get_wid("O0_" + dt), log(it->second.c0 / it->second.c1)});
            upd.push_back(&it->second);
        }
        if (cfg.add_bias) {
            raw.push_back({get_wid("BIAS_" + dt), 1.0});
        }
        sort(raw.begin(), raw.end());
        vector<pair<int, double>> agg;
        for (auto& kv : raw) {
            if (!agg.empty() && agg.back().first == kv.first) agg.back().second += kv.second;
            else agg.push_back(kv);
        }
        ds.rows.push_back(std::move(agg));
        ds.bias.push_back(log(cfg.fixed_t0));
        ds.bits.push_back(d.b);
        for (auto* p : upd) {
            if (d.b) p->c1 += cfg.inc;
            else p->c0 += cfg.inc;
            p->n++;
        }
    }
    return ds;
}

int main() {
    load_words("/Users/senokay/Works/git/golfhorse/ten-hundred/ten-hundred.txt");
    string ord = "oeiauyrlhntspgwcmdkfbvzxqj";
    auto decs = gen_decisions(ord);

    auto l8a = make_lin(8, -0.4, 0.6);
    auto l8b = make_lin(8, -0.2, 0.8);
    auto l8c = make_lin(8,  0.0, 0.7);
    auto l8d = make_lin(8, -0.3, 1.1);

    auto run = [&](const UCfg& cfg) {
        auto ds = build_u(decs, cfg);
        auto w = fit_newton(ds);
        double lc = eval_loss(ds, w);
        double q8 = min({quantize_cd(ds, w, l8a), quantize_cd(ds, w, l8b), quantize_cd(ds, w, l8c), quantize_cd(ds, w, l8d)});
        double s8 = ds.nk * 3.0 / log2(142.0);
        printf("%-38s | K=%2d | cont=%7.2f | q8=%7.2f | q8+s8=%7.2f\n",
               cfg.name.c_str(), ds.nk, lc, q8, q8 + s8);
        if (cfg.print_w) {
            vector<pair<string,double>> wn;
            for (int i = 0; i < ds.nk; i++) wn.push_back({ds.wnames[i], w[i]});
            sort(wn.begin(), wn.end());
            for (size_t i = 0; i < wn.size(); i++)
                printf("  %-12s %+6.3f%s", wn[i].first.c_str(), wn[i].second, (i%4==3?"\n":""));
            if (wn.size()%4) printf("\n");
        }
    };

    cout << "=== UNSEEN CELL / CELL CONFIDENCE EXPERIMENTS ===\n";
    run(UCfg{"0. Baseline [3,1]+6"});
    { UCfg c{"1. Skip unseen [3,1]+6"}; c.unseen_mode=1; run(c); }
    { UCfg c{"1b. Skip unseen [1,1]+6"}; c.unseen_mode=1; c.p0=1; c.p1=1; run(c); }
    { UCfg c{"1c. Skip unseen [2,1]+6"}; c.unseen_mode=1; c.p0=2; c.p1=1; run(c); }
    { UCfg c{"1d. Skip unseen [3,1]+6 + bias"}; c.unseen_mode=1; c.add_bias=true; run(c); }
    { UCfg c{"1e. Skip unseen [1,1]+6 + bias"}; c.unseen_mode=1; c.p0=1; c.p1=1; c.add_bias=true; run(c); }
    { UCfg c{"1f. Skip unseen [3,1]+6 + O0"}; c.unseen_mode=1; c.add_o0=true; c.print_w=true; run(c); }
    { UCfg c{"1g. Skip unseen [1,1]+4 + O0"}; c.unseen_mode=1; c.p0=1; c.p1=1; c.inc=4; c.add_o0=true; run(c); }
    { UCfg c{"1h. Skip unseen [2,1]+4 + O0"}; c.unseen_mode=1; c.p0=2; c.p1=1; c.inc=4; c.add_o0=true; run(c); }
    { UCfg c{"1i. Skip unseen [1,1]+4 + O0 NO_SH"}; c.unseen_mode=1; c.p0=1; c.p1=1; c.inc=4; c.add_o0=true; c.drop_short=true; run(c); }
    { UCfg c{"1j. Skip unseen [3,1]+6 NO_SH"}; c.unseen_mode=1; c.drop_short=true; run(c); }
    { UCfg c{"1k. Skip unseen [3,1]+6 NO_SH+O0"}; c.unseen_mode=1; c.drop_short=true; c.add_o0=true; run(c); }
    { UCfg c{"1l. Skip unseen [3,1]+6 + t0=3"}; c.unseen_mode=1; c.fixed_t0=3; run(c); }
    { UCfg c{"1m. Skip unseen [3,1]+6 + t0=5"}; c.unseen_mode=1; c.fixed_t0=5; run(c); }
    { UCfg c{"1n. Skip unseen s-only [3,1]+6"}; c.unseen_mode=6; run(c); }
    { UCfg c{"1o. Skip unseen j>=3 [3,1]+6"}; c.unseen_mode=7; run(c); }
    { UCfg c{"2. Sep unseen/seen wkey (ceil)"}; c.unseen_mode=2; run(c); }
    { UCfg c{"2b. Sep unseen/seen NO_SH (K~45!)"}; c.unseen_mode=2; c.drop_short=true; run(c); }
    { UCfg c{"3. Sep 0/1/2+ wkey (ceil)"}; c.unseen_mode=3; run(c); }
    { UCfg c{"4a. Scale n/(n+1) [3,1]+6"}; c.unseen_mode=4; c.scale_k=1; run(c); }
    { UCfg c{"4b. Scale n/(n+1) [3,1]+6 + O0"}; c.unseen_mode=4; c.scale_k=1; c.add_o0=true; run(c); }
    { UCfg c{"4c. Scale n/(n+0.5) [2,1]+4 + O0"}; c.unseen_mode=4; c.scale_k=0.5; c.p0=2; c.p1=1; c.inc=4; c.add_o0=true; run(c); }
    { UCfg c{"4d. Scale n/(n+2) [1,1]+4 + O0"}; c.unseen_mode=4; c.scale_k=2; c.p0=1; c.p1=1; c.inc=4; c.add_o0=true; run(c); }
    { UCfg c{"5. Skip unseen [s,u,p] v<$ + O0"}; c.unseen_mode=1; c.use_p=true; c.add_o0=true; run(c); }
    { UCfg c{"5b. Skip unseen [s,u,p] NO_SH+O0"}; c.unseen_mode=1; c.use_p=true; c.own_w=true; c.drop_short=true; c.add_o0=true; run(c); }
    { UCfg c{"5c. Sep U/S [s,u,p] v<$ NO_SH"}; c.unseen_mode=2; c.use_p=true; c.drop_short=true; run(c); }
    { UCfg c{"5d. Skip unseen [1,2,3,4,5]+O0"}; c.unseen_mode=1; c.orders={1,2,3,4,5}; c.add_o0=true; c.drop_short=true; run(c); }
    return 0;
}
