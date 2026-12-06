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
    int b;
    int D;       // 0=E, 1..26=L, <0=M (~l>>3)
    int l;       // 0..26
    int is_word; // E at this node
    int n_child; // children found before this decision at this node
    int prev_l;  // previous child's l (0 if none)
    string s;
    string u;
};

vector<Decision> gen_decisions(const string& ord, int u_mode = 0) {
    vector<Decision> decs;
    decs.reserve(22000);
    function<void(const string&, const string&)> dfs = [&](const string& s, const string& u) {
        int isw = WSET.count(s) ? 1 : 0;
        int nch = 0, prevl = 0;
        for (int l = 0; l <= 26; l++) {
            int bit_l = (l == 0) ? isw : (PSET.count(s + ord[l - 1]) ? 1 : 0);
            decs.push_back({bit_l, l, l, isw, nch, prevl, s, u});
            if (!bit_l) continue;
            if (l > 0) {
                string nu = u;
                if (u_mode == 0) nu += (l > 6 ? '1' : '0');
                else if (u_mode == 1) nu += (l < 7 ? '1' : '0');
                else if (u_mode == 2) nu += char('0' + (l / 7)); // 4 classes: 1..6, 7..13, 14..20, 21..26
                else if (u_mode == 3) nu += char('0' + (l > 6) + (l > 14)); // 3 classes: 1..6, 7..14, 15..26
                else if (u_mode == 4) nu += char('0' + (l > 6) + (l > 12)); // 3 classes: 1..6, 7..12, 13..26
                else if (u_mode == 5) nu += char('0' + (l > 6) + (l > 16)); // 3 classes
                else if (u_mode == 6) nu += (l < 6 ? '1' : '0'); // 5 vowels without y
                else if (u_mode == 7) nu += char('0' + (l / 6)); // 5 classes
                else if (u_mode == 8) nu += char('0' + (l > 6) + (l > 13) + (l > 19)); // 4 classes
                dfs(s + ord[l - 1], nu);
                nch++;
                prevl = l;
            }
            int has_more = 0;
            for (int k = l; k < 26; k++) if (PSET.count(s + ord[k])) { has_more = 1; break; }
            decs.push_back({has_more, (~l) >> 3, l, isw, nch, prevl, s, u});
            if (!has_more) break;
        }
    };
    dfs("", "2");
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
    vector<int> bits;
    vector<int> dtypes; // 0=E, 1=M, 2=L
    vector<int> depths;
};

double eval_loss(const Dataset& ds, const vector<double>& w) {
    double nats = 0.0;
    for (size_t i = 0; i < ds.rows.size(); i++) {
        double z = 0.0;
        for (auto& kv : ds.rows[i]) z += w[kv.first] * kv.second;
        // t = exp(z), P(1) = 1/(1+t), P(0) = t/(1+t)
        // -ln P(1) = ln(1 + exp(z)), -ln P(0) = ln(1 + exp(-z))
        if (ds.bits[i]) nats += (z > 0 ? z + log1p(exp(-z)) : log1p(exp(z)));
        else nats += (z < 0 ? -z + log1p(exp(z)) : log1p(exp(-z)));
    }
    return nats / log(142.0);
}

vector<double> fit_newton(const Dataset& ds, int iters = 12) {
    int W = ds.nk;
    vector<double> w(W, 0.0);
    for (int it = 0; it < iters; it++) {
        vector<double> g(W, 0.0), H(W * W, 0.0);
        for (int i = 0; i < W; i++) H[i * W + i] = 1e-4;
        for (size_t r = 0; r < ds.rows.size(); r++) {
            double z = 0.0;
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

double quantize_cd(const Dataset& ds, const vector<double>& wcont, const vector<double>& levels, vector<int>* out_q = nullptr) {
    int W = ds.nk;
    int L = levels.size();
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
    // Precompute row dot products
    int N = ds.rows.size();
    vector<double> z(N, 0.0);
    vector<vector<pair<int, double>>> w_to_rows(W);
    for (int r = 0; r < N; r++) {
        for (auto& kv : ds.rows[r]) {
            z[r] += w[kv.first] * kv.second;
            w_to_rows[kv.first].push_back({r, kv.second});
        }
    }
    auto row_loss = [&](int r, double zv) {
        if (ds.bits[r]) return zv > 0 ? zv + log1p(exp(-zv)) : log1p(exp(zv));
        else return zv < 0 ? -zv + log1p(exp(zv)) : log1p(exp(-zv));
    };
    for (int pass = 0; pass < 6; pass++) {
        bool changed = false;
        for (int wi = 0; wi < W; wi++) {
            int best_k = q[wi];
            double best_diff = 0.0;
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
                q[wi] = best_k;
                w[wi] = levels[best_k];
                changed = true;
            }
        }
        if (!changed) break;
    }
    if (out_q) *out_q = q;
    return eval_loss(ds, w);
}

static inline string slice_end(const string& v, int j) {
    if (j < 0) return "";
    if (j == 0) return v;
    if ((int)v.size() <= j) return v;
    return v.substr(v.size() - j);
}

struct FeatCfg {
    string name;
    vector<int> s_orders = {3, 1, 2, 5};
    vector<int> u_orders = {3, 1, 2, 5};
    bool key_sljd = true; // v.slice(-j)+j+D vs D+v.slice(-j)+j
    int wkey_mode = 0; // 0: full [dt,j,vi,short], 1: no short [dt,j,vi], 2: no E/L [D<0,j,vi,short], 3: no E/L no short [D<0,j,vi]
    bool add_cand_cls = false; // add pooled (l<7) + s/u contexts
    bool add_cand_cls_u = false;
    bool add_order0 = false; // single order-0 feature D
    bool add_depth = false; // D + depth
    bool add_nochild = false; // bias/count for (E==0 && n_child==0) in L
    bool add_prevl = false; // prev_l class in L/M
    bool add_nch_M = false; // n_child in M
    bool add_bias = false; // constant 1.0 input per dt
    bool add_u_plus_s1 = false; // u + s.back()
    double p0 = 3.0, p1 = 1.0, inc0 = 6.0, inc1 = 6.0;
    bool type_prior = false;
    bool asym_stretch = false;
    double decay = 1.0;
};

Dataset build_dataset(const vector<Decision>& decs, const FeatCfg& cfg) {
    Dataset ds;
    unordered_map<string, pair<double, double>> cnt;
    cnt.reserve(65536);
    unordered_map<string, int> wid;

    auto get_wid = [&](const string& wk) -> int {
        auto it = wid.find(wk);
        if (it != wid.end()) return it->second;
        int id = ds.nk++;
        wid[wk] = id;
        ds.wnames.push_back(wk);
        return id;
    };

    for (const auto& d : decs) {
        vector<pair<int, double>> row;
        vector<pair<double, double>*> upd;
        int dt = (d.D == 0 ? 0 : (d.D < 0 ? 1 : 2));
        string dt_s = (dt == 0 ? "E" : (dt == 1 ? "M" : "L"));
        string Ds = to_string(d.D);

        auto add_cnt = [&](const string& ck, const string& wk, double lp0, double lp1) {
            auto it = cnt.find(ck);
            if (it == cnt.end()) it = cnt.emplace(ck, make_pair(lp0, lp1)).first;
            double lq = log(it->second.first / it->second.second);
            row.push_back({get_wid(wk), lq});
            upd.push_back(&it->second);
        };

        double lp0 = cfg.p0, lp1 = cfg.p1;
        if (cfg.type_prior) {
            if (dt == 0) { lp0 = 4.0; lp1 = 1.0; }
            else if (dt == 1) { lp0 = 1.5; lp1 = 1.0; }
            else { lp0 = 4.0; lp1 = 1.0; }
        }

        auto make_wk = [&](int j, int vi, int sh) {
            string s_dt = (cfg.wkey_mode == 2 || cfg.wkey_mode == 3) ? (dt == 1 ? "M" : "EL") : dt_s;
            string s_sh = (cfg.wkey_mode == 1 || cfg.wkey_mode == 3) ? "" : ("_" + to_string(sh));
            return s_dt + "_" + to_string(j) + "_" + to_string(vi) + s_sh;
        };

        for (int j : cfg.s_orders) {
            string sl = slice_end(d.s, j);
            string ck = cfg.key_sljd ? (sl + to_string(j) + Ds) : (Ds + sl + to_string(j));
            int sh = (j > 0 && (int)d.s.size() <= j) ? 1 : 0;
            add_cnt(ck, make_wk(j, 0, sh), lp0, lp1);
        }
        for (int j : cfg.u_orders) {
            string sl = slice_end(d.u, j);
            string ck = cfg.key_sljd ? (sl + to_string(j) + Ds) : (Ds + sl + to_string(j));
            int sh = (j > 0 && (int)d.u.size() <= j) ? 1 : 0;
            add_cnt(ck, make_wk(j, 1, sh), lp0, lp1);
        }

        if (cfg.add_order0) {
            add_cnt("O0|" + Ds, "O0_" + dt_s, lp0, lp1);
        }
        if (cfg.add_depth) {
            add_cnt("DP|" + Ds + "|" + to_string(d.s.size()), "DP_" + dt_s, lp0, lp1);
        }
        if (cfg.add_cand_cls) {
            int cc = (d.D == 0 ? 0 : (d.D < 0 ? -1 : (d.l < 7 ? 1 : 2)));
            string ccs = to_string(cc);
            for (int j : {1, 2, 3}) {
                string sl = slice_end(d.s, j);
                int sh = ((int)d.s.size() <= j) ? 1 : 0;
                add_cnt("CCs|" + ccs + "|" + sl + "|" + to_string(j), "CCs_" + dt_s + "_" + to_string(j) + "_" + to_string(sh), lp0, lp1);
            }
            if (cfg.add_cand_cls_u) {
                for (int j : {1, 2, 3, 5}) {
                    string sl = slice_end(d.u, j);
                    int sh = ((int)d.u.size() <= j) ? 1 : 0;
                    add_cnt("CCu|" + ccs + "|" + sl + "|" + to_string(j), "CCu_" + dt_s + "_" + to_string(j) + "_" + to_string(sh), lp0, lp1);
                }
            }
        }
        if (cfg.add_nochild) {
            int need = (d.D > 0 && d.is_word == 0 && d.n_child == 0) ? 1 : 0;
            int hasc = (d.D > 0 && d.n_child > 0) ? 1 : 0;
            int state = (d.D > 0) ? (need ? 1 : (hasc ? 2 : 0)) : 0;
            add_cnt("NC|" + Ds + "|" + to_string(state), "NC_" + dt_s + "_" + to_string(state), lp0, lp1);
            if (d.D > 0) {
                add_cnt("NC2|" + to_string(d.l >> 2) + "|" + to_string(state), "NC2_" + to_string(state), lp0, lp1);
            }
        }
        if (cfg.add_prevl) {
            int pc = (d.prev_l == 0 ? 0 : (d.prev_l < 7 ? 1 : 2));
            add_cnt("PL|" + Ds + "|" + to_string(pc), "PL_" + dt_s, lp0, lp1);
        }
        if (cfg.add_nch_M && d.D < 0) {
            int nc = min(d.n_child, 3);
            add_cnt("NCM|" + Ds + "|" + to_string(nc), "NCM", lp0, lp1);
        }
        if (cfg.add_u_plus_s1) {
            string us1 = d.u + (d.s.empty() ? "" : d.s.substr(d.s.size() - 1));
            for (int j : {2, 3, 5}) {
                string sl = slice_end(us1, j);
                int sh = ((int)us1.size() <= j) ? 1 : 0;
                add_cnt("US|" + sl + "|" + to_string(j) + "|" + Ds, "US_" + dt_s + "_" + to_string(j) + "_" + to_string(sh), lp0, lp1);
            }
        }
        if (cfg.add_bias) {
            row.push_back({get_wid("BIAS_" + dt_s), 1.0});
        }

        ds.rows.push_back(move(row));
        ds.bits.push_back(d.b);
        ds.dtypes.push_back(dt);
        ds.depths.push_back((int)d.s.size());

        for (auto* p : upd) {
            if (cfg.decay < 1.0) { p->first *= cfg.decay; p->second *= cfg.decay; }
            if (d.b) p->second += cfg.inc1;
            else p->first += cfg.inc0;
        }
    }
    return ds;
}

vector<double> make_levels(int n, double lo, double hi) {
    vector<double> v(n);
    for (int i = 0; i < n; i++) v[i] = lo + (hi - lo) * i / (n - 1);
    return v;
}

int main() {
    load_words("/Users/senokay/Works/git/golfhorse/ten-hundred/ten-hundred.txt");
    string ord = "oeiauyrlhntspgwcmdkfbvzxqj";
    auto decs0 = gen_decisions(ord, 0); // l>6
    auto decs1 = gen_decisions(ord, 1); // l<7
    cout << "Total decisions: " << decs0.size() << "\n\n";

    auto lev8 = make_levels(8, -0.4, 0.6);
    auto lev9 = make_levels(9, -0.4, 0.6);
    auto lev11 = make_levels(11, -0.4, 0.6);
    auto lev16 = make_levels(16, -0.4, 0.6);
    auto lev4 = make_levels(4, -0.2, 0.55);
    auto lev6 = make_levels(6, -0.35, 0.6);

    auto run_cfg = [&](const vector<Decision>& decs, const FeatCfg& cfg, bool print_weights = false) {
        auto ds = build_dataset(decs, cfg);
        auto w = fit_newton(ds);
        double lc = eval_loss(ds, w);
        double l8 = quantize_cd(ds, w, lev8);
        double side8 = ds.nk * 3.0 / log2(142.0);
        printf("%-34s | K=%2d | cont=%7.2f | q8=%7.2f | q8+side8=%7.2f\n",
               cfg.name.c_str(), ds.nk, lc, l8, l8 + side8);
        if (print_weights) {
            double l4 = quantize_cd(ds, w, lev4);
            double l6 = quantize_cd(ds, w, lev6);
            double l9 = quantize_cd(ds, w, lev9);
            double l11 = quantize_cd(ds, w, lev11);
            double l16 = quantize_cd(ds, w, lev16);
            printf("   Quantization: q4=%.2f (side=%.2f, tot=%.2f) | q6=%.2f (side=%.2f, tot=%.2f) | q8=%.2f | q9=%.2f | q11=%.2f | q16=%.2f\n",
                   l4, ds.nk*2.0/log2(142.0), l4+ds.nk*2.0/log2(142.0),
                   l6, ds.nk*log2(6.0)/log2(142.0), l6+ds.nk*log2(6.0)/log2(142.0),
                   l8, l9, l11, l16);
            // Breakdown by E/M/L and depth
            double by_dt[3] = {}, by_dep[15] = {};
            int cnt_dt[3] = {}, cnt_dep[15] = {};
            double by_q[5] = {};
            int N = ds.rows.size();
            for (int i = 0; i < N; i++) {
                double z = 0;
                for (auto& kv : ds.rows[i]) z += w[kv.first] * kv.second;
                double nats = ds.bits[i] ? (z > 0 ? z + log1p(exp(-z)) : log1p(exp(z))) : (z < 0 ? -z + log1p(exp(z)) : log1p(exp(-z)));
                double b142 = nats / log(142.0);
                by_dt[ds.dtypes[i]] += b142; cnt_dt[ds.dtypes[i]]++;
                int dep = min(ds.depths[i], 14);
                by_dep[dep] += b142; cnt_dep[dep]++;
                by_q[i * 5 / N] += b142;
            }
            printf("   By type: E=%.2f (%d) | M=%.2f (%d) | L=%.2f (%d)\n",
                   by_dt[0], cnt_dt[0], by_dt[1], cnt_dt[1], by_dt[2], cnt_dt[2]);
            printf("   By quintile (cold->warm): %.2f, %.2f, %.2f, %.2f, %.2f\n",
                   by_q[0], by_q[1], by_q[2], by_q[3], by_q[4]);
            printf("   By depth: ");
            for (int d = 0; d <= 10; d++) printf("d%d=%.1f ", d, by_dep[d]);
            printf("\n   Weights:\n");
            vector<pair<string, double>> wn;
            for (int i = 0; i < ds.nk; i++) wn.push_back({ds.wnames[i], w[i]});
            sort(wn.begin(), wn.end());
            for (size_t i = 0; i < wn.size(); i++) {
                printf("     %-12s %+6.3f%s", wn[i].first.c_str(), wn[i].second, (i % 4 == 3 ? "\n" : ""));
            }
            if (wn.size() % 4 != 0) printf("\n");
        }
    };

    // 1. Baselines
    {
        FeatCfg c; c.name = "Old baseline (D+sl+j, l<7)"; c.key_sljd = false;
        run_cfg(decs1, c, false);
    }
    {
        FeatCfg c; c.name = "New baseline (sl+j+D, l>6)"; c.key_sljd = true;
        run_cfg(decs0, c, true);
    }

    // 2. Weight key ablations
    cout << "\n--- Weight key ablations ---\n";
    for (int m = 1; m <= 3; m++) {
        FeatCfg c; c.wkey_mode = m;
        c.name = (m == 1 ? "No !v[j] [dt,j,vi] (24w)" : m == 2 ? "No E/L [D<0,j,vi,sh] (32w)" : "No E/L, no !v[j] (16w)");
        run_cfg(decs0, c);
    }

    // 3. Different u_modes (letter classes)
    cout << "\n--- Letter classes (u_mode) ---\n";
    const char* um_names[] = {"l>6 (2cls)", "l<7 (2cls)", "l/7|0 (4cls)", "(l>6)+(l>14) (3cls)", "(l>6)+(l>12) (3cls)", "(l>6)+(l>16) (3cls)", "l<6 (5vow)", "l/6|0 (5cls)", "4cls custom"};
    for (int um = 2; um <= 8; um++) {
        auto du = gen_decisions(ord, um);
        FeatCfg c; c.name = string("u_mode: ") + um_names[um];
        run_cfg(du, c);
    }

    // 4. Orders
    cout << "\n--- Order sets ---\n";
    { FeatCfg c; c.name = "s:[1,2,3] u:[1,2,3,5]"; c.s_orders={1,2,3}; c.u_orders={1,2,3,5}; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "s:[1,2,3,4] u:[1,2,3,5]"; c.s_orders={1,2,3,4}; c.u_orders={1,2,3,5}; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "s:[0,1,2,3] u:[1,2,3,5] (s=full)"; c.s_orders={0,1,2,3}; c.u_orders={1,2,3,5}; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "s:[-1,1,2,3] u:[1,2,3,5] (s=o0)"; c.s_orders={-1,1,2,3}; c.u_orders={1,2,3,5}; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "s:[1,2,3,5] u:[2,3,4,6]"; c.s_orders={1,2,3,5}; c.u_orders={2,3,4,6}; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "s:[1,2,3,5] u:[1,2,4,6]"; c.s_orders={1,2,3,5}; c.u_orders={1,2,4,6}; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "both:[1,2,3,4,5]"; c.s_orders={1,2,3,4,5}; c.u_orders={1,2,3,4,5}; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "both:[-1,1,2,3,5] (+o0)"; c.s_orders={-1,1,2,3,5}; c.u_orders={-1,1,2,3,5}; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "both:[1,2,3,5,6]"; c.s_orders={1,2,3,5,6}; c.u_orders={1,2,3,5,6}; run_cfg(decs0, c); }

    // 5. New features!
    cout << "\n--- New features ---\n";
    { FeatCfg c; c.name = "+ order0 (single)"; c.add_order0 = true; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "+ depth (D+len)"; c.add_depth = true; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "+ cand_cls (s:1,2,3)"; c.add_cand_cls = true; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "+ cand_cls (s+u)"; c.add_cand_cls = true; c.add_cand_cls_u = true; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "+ nochild/need_child"; c.add_nochild = true; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "+ prev_l class"; c.add_prevl = true; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "+ n_child in M"; c.add_nch_M = true; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "+ u+s[-1] (2,3,5)"; c.add_u_plus_s1 = true; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "+ bias per dt"; c.add_bias = true; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "+ type_prior"; c.type_prior = true; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "+ asym inc (5, 7)"; c.inc0 = 5; c.inc1 = 7; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "+ asym inc (7, 5)"; c.inc0 = 7; c.inc1 = 5; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "+ asym inc (6, 8)"; c.inc0 = 6; c.inc1 = 8; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "+ asym inc (6, 4)"; c.inc0 = 6; c.inc1 = 4; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "+ decay 0.98"; c.decay = 0.98; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "+ decay 0.95"; c.decay = 0.95; run_cfg(decs0, c); }
    { FeatCfg c; c.name = "+ ALL big feats"; c.add_order0=true; c.add_cand_cls=true; c.add_cand_cls_u=true; c.add_nochild=true; c.add_bias=true; c.add_depth=true; run_cfg(decs0, c); }
    return 0;
}
