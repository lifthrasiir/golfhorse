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
    string s, u, p, vsk, csk;
};

vector<Decision> gen_decisions(const string& ord) {
    vector<Decision> decs;
    decs.reserve(22000);
    function<void(string,string,string,string,string)> dfs =
    [&](string s, string u, string p, string vsk, string csk) {
        for (int l = 0; l <= 26; l++) {
            int bit_l = (l == 0) ? (WSET.count(s) ? 1 : 0) : (PSET.count(s + ord[l - 1]) ? 1 : 0);
            decs.push_back({bit_l, l, l, s, u, p, vsk, csk});
            if (!bit_l) continue;
            if (l > 0) {
                char ch = ord[l - 1];
                char cl = (l > 6 ? '1' : '0');
                dfs(s + ch, u + cl, u + ch, vsk + (l < 7 ? ch : '1'), csk + (l > 6 ? ch : '0'));
            }
            int has_more = 0;
            for (int k = l; k < 26; k++) if (PSET.count(s + ord[k])) { has_more = 1; break; }
            decs.push_back({has_more, (~l) >> 3, l, s, u, p, vsk, csk});
            if (!has_more) break;
        }
    };
    dfs("", "2", "", "2", "2");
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
};

double eval_loss(const Dataset& ds, const vector<double>& w) {
    double nats = 0.0;
    for (size_t i = 0; i < ds.rows.size(); i++) {
        double z = 0.0;
        for (auto& kv : ds.rows[i]) z += w[kv.first] * kv.second;
        if (ds.bits[i]) nats += (z > 0 ? z + log1p(exp(-z)) : log1p(exp(z)));
        else nats += (z < 0 ? -z + log1p(exp(z)) : log1p(exp(-z)));
    }
    return nats / log(142.0);
}

vector<double> fit_newton(const Dataset& ds, int iters = 16) {
    int W = ds.nk;
    vector<double> w(W, 0.0);
    for (int it = 0; it < iters; it++) {
        vector<double> g(W, 0.0), H(W * W, 0.0);
        for (int i = 0; i < W; i++) H[i * W + i] = 1e-2;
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

double quantize_cd(const Dataset& ds, const vector<double>& wcont, const vector<double>& levels, bool pairwise = false) {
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
    for (int pass = 0; pass < 12; pass++) {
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

const string& get_stream(const Decision& d, int sid) {
    switch (sid) {
        case 0: return d.s;
        case 1: return d.u;
        case 2: return d.p;
        case 3: return d.vsk;
        case 4: return d.csk;
    }
    return d.s;
}

Dataset build_ds(const vector<Decision>& decs, const vector<int>& orders, const vector<int>& sids, int wmode,
                 bool sep_ck = false, double p0 = 3.0, double p1 = 1.0, double inc = 6.0) {
    Dataset ds;
    unordered_map<string, pair<double, double>> cnt;
    cnt.reserve(65536);
    unordered_map<string, int> wid;
    auto get_wid = [&](const string& wk) -> int {
        auto it = wid.find(wk);
        if (it != wid.end()) return it->second;
        int id = ds.nk++; wid[wk] = id; ds.wnames.push_back(wk); return id;
    };

    for (const auto& d : decs) {
        vector<pair<int, double>> raw;
        vector<pair<double, double>*> upd;
        string dt = (d.D == 0 ? "E" : (d.D < 0 ? "M" : "L"));
        string Ds = to_string(d.D);

        for (int j : orders) {
            for (int k = 0; k < (int)sids.size(); k++) {
                const string& v = get_stream(d, sids[k]);
                string sl = slice_end(v, j);
                string ck = sl + to_string(j) + Ds + (sep_ck ? ("|" + to_string(k)) : "");
                auto it = cnt.find(ck);
                if (it == cnt.end()) it = cnt.emplace(ck, make_pair(p0, p1)).first;
                bool not_vj = (j >= (int)v.size());
                string wk;
                if (wmode == 0) { // v < $
                    bool v_lt_s = (v < d.s);
                    wk = dt + "_" + to_string(j) + "_" + to_string(v_lt_s) + "_" + to_string(not_vj);
                } else if (wmode == 1) { // own k
                    wk = dt + "_" + to_string(j) + "_" + to_string(k) + "_" + to_string(not_vj);
                } else if (wmode == 2) { // own k, no !v[j] for k>=2
                    int sh = (k <= 1) ? (not_vj ? 1 : 0) : 0;
                    wk = dt + "_" + to_string(j) + "_" + to_string(k) + "_" + to_string(sh);
                } else if (wmode == 3) { // v < $, no !v[j]
                    bool v_lt_s = (v < d.s);
                    wk = dt + "_" + to_string(j) + "_" + to_string(v_lt_s);
                } else if (wmode == 4) { // own k, only !v[j] when j==5 or j==3
                    int sh = (j >= 3) ? (not_vj ? 1 : 0) : 0;
                    wk = dt + "_" + to_string(j) + "_" + to_string(k) + "_" + to_string(sh);
                } else if (wmode == 5) { // own k, merge E and L for k>=2
                    string ldt = (k <= 1) ? dt : (d.D < 0 ? "M" : "EL");
                    wk = ldt + "_" + to_string(j) + "_" + to_string(k) + "_" + to_string(not_vj);
                }
                raw.push_back({get_wid(wk), log(it->second.first / it->second.second)});
                upd.push_back(&it->second);
            }
        }
        sort(raw.begin(), raw.end());
        vector<pair<int, double>> agg;
        for (auto& kv : raw) {
            if (!agg.empty() && agg.back().first == kv.first) agg.back().second += kv.second;
            else agg.push_back(kv);
        }
        ds.rows.push_back(std::move(agg));
        ds.bits.push_back(d.b);
        for (auto* p : upd) {
            if (d.b) p->second += inc;
            else p->first += inc;
        }
    }
    return ds;
}

pair<double, pair<double,double>> best_range(const Dataset& ds, const vector<double>& w, int nlev) {
    double best = 1e9;
    double blo = 0, bhi = 0;
    for (double lo = -0.7; lo <= -0.15; lo += 0.1) {
        for (double hi = 0.4; hi <= 1.25; hi += 0.1) {
            if (hi - lo < 0.5) continue;
            double v = quantize_cd(ds, w, make_lin(nlev, lo, hi));
            if (v < best) { best = v; blo = lo; bhi = hi; }
        }
    }
    return {best, {blo, bhi}};
}

int main() {
    load_words("/Users/senokay/Works/git/golfhorse/ten-hundred/ten-hundred.txt");
    string ord = "oeiauyrlhntspgwcmdkfbvzxqj";
    auto decs = gen_decisions(ord);

    // 1. Inspect [s, u, p] own weights & best ranges for 4, 5, 6, 8, 9, 11 levels!
    cout << "=== 1. [s, u, p] own (K=72) WEIGHTS & OPTIMAL QUANTIZATION ===\n";
    auto ds_sup = build_ds(decs, {3,1,2,5}, {0,1,2}, 1);
    auto w_sup = fit_newton(ds_sup);
    printf("[s,u,p] own: K=%d, cont = %.3f B\n", ds_sup.nk, eval_loss(ds_sup, w_sup));
    vector<pair<string,double>> wn;
    for (int i = 0; i < ds_sup.nk; i++) wn.push_back({ds_sup.wnames[i], w_sup[i]});
    sort(wn.begin(), wn.end());
    for (size_t i = 0; i < wn.size(); i++) {
        printf("  %-10s %+6.3f%s", wn[i].first.c_str(), wn[i].second, (i % 6 == 5 ? "\n" : ""));
    }
    if (wn.size() % 6) printf("\n");

    for (int nl : {4, 5, 6, 8, 9, 11}) {
        auto [q, rg] = best_range(ds_sup, w_sup, nl);
        double side = ds_sup.nk * log2((double)nl) / log2(142.0);
        printf("  [s,u,p] own %2dL: best=[%+.2f,%+.2f] -> q=%7.2f | side=%5.2f | q+side=%7.2f\n",
               nl, rg.first, rg.second, q, side, q + side);
    }

    // 2. Same for [s, u, p] shared v<$ (K=45)!
    cout << "\n=== 2. [s, u, p] shared v<$ (K=45) OPTIMAL QUANTIZATION ===\n";
    auto ds_sup_sh = build_ds(decs, {3,1,2,5}, {0,1,2}, 0);
    auto w_sup_sh = fit_newton(ds_sup_sh);
    printf("[s,u,p] v<$: K=%d, cont = %.3f B\n", ds_sup_sh.nk, eval_loss(ds_sup_sh, w_sup_sh));
    for (int nl : {4, 5, 6, 8, 9, 11}) {
        auto [q, rg] = best_range(ds_sup_sh, w_sup_sh, nl);
        double side = ds_sup_sh.nk * log2((double)nl) / log2(142.0);
        printf("  [s,u,p] v<$ %2dL: best=[%+.2f,%+.2f] -> q=%7.2f | side=%5.2f | q+side=%7.2f\n",
               nl, rg.first, rg.second, q, side, q + side);
    }

    // 3. Same for Baseline [s, u] (K=45)!
    cout << "\n=== 3. Baseline [s, u] (K=45) OPTIMAL QUANTIZATION ===\n";
    auto ds_base = build_ds(decs, {3,1,2,5}, {0,1}, 0);
    auto w_base = fit_newton(ds_base);
    printf("Base [s,u]: K=%d, cont = %.3f B\n", ds_base.nk, eval_loss(ds_base, w_base));
    for (int nl : {4, 5, 6, 8, 9, 11}) {
        auto [q, rg] = best_range(ds_base, w_base, nl);
        double side = ds_base.nk * log2((double)nl) / log2(142.0);
        printf("  Base [s,u]  %2dL: best=[%+.2f,%+.2f] -> q=%7.2f | side=%5.2f | q+side=%7.2f\n",
               nl, rg.first, rg.second, q, side, q + side);
    }

    // 4. Test [s, u, p] priors, increments, and orders!
    cout << "\n=== 4. [s, u, p] OWN: PRIORS, INCREMENTS, ORDERS, WMODES ===\n";
    auto l8 = make_lin(8, -0.5, 0.7);
    auto l5 = make_lin(5, -0.4, 0.7);
    auto l11 = make_lin(11, -0.6, 0.9);
    auto test = [&](const string& name, vector<int> ords, vector<int> sids, int wm, bool sep, double p0, double p1, double inc) {
        auto ds = build_ds(decs, ords, sids, wm, sep, p0, p1, inc);
        auto w = fit_newton(ds);
        double lc = eval_loss(ds, w);
        double q11 = quantize_cd(ds, w, l11);
        double q8 = quantize_cd(ds, w, l8);
        double q5 = quantize_cd(ds, w, l5);
        double s8 = ds.nk * 3.0 / log2(142.0);
        double s5 = ds.nk * log2(5.0) / log2(142.0);
        printf("%-34s | K=%2d | cont=%7.2f | q11=%7.2f | q8=%7.2f (+s=%7.2f) | q5=%7.2f (+s=%7.2f)\n",
               name.c_str(), ds.nk, lc, q11, q8, q8+s8, q5, q5+s5);
    };
    test("sup [3,1,2,5] [3,1]+6",      {3,1,2,5}, {0,1,2}, 1, false, 3, 1, 6);
    test("sup [3,1,2,5] [2,1]+6",      {3,1,2,5}, {0,1,2}, 1, false, 2, 1, 6);
    test("sup [3,1,2,5] [4,1]+6",      {3,1,2,5}, {0,1,2}, 1, false, 4, 1, 6);
    test("sup [3,1,2,5] [3,1]+9",      {3,1,2,5}, {0,1,2}, 1, false, 3, 1, 9);
    test("sup [3,1,2,5] [3,1]+4",      {3,1,2,5}, {0,1,2}, 1, false, 3, 1, 4);
    test("sup [3,1,2,5] [2,1]+4",      {3,1,2,5}, {0,1,2}, 1, false, 2, 1, 4);
    test("sup [3,1,2,5] [5,1]+9",      {3,1,2,5}, {0,1,2}, 1, false, 5, 1, 9);
    test("sup [3,1,2,5] sep_ck",       {3,1,2,5}, {0,1,2}, 1, true,  3, 1, 6);
    test("sup [3,1,2,4] [3,1]+6",      {3,1,2,4}, {0,1,2}, 1, false, 3, 1, 6);
    test("sup [3,1,2,6] [3,1]+6",      {3,1,2,6}, {0,1,2}, 1, false, 3, 1, 6);
    test("sup [3,1,2,0] [3,1]+6",      {3,1,2,0}, {0,1,2}, 1, false, 3, 1, 6);
    test("sup [1,2,3,4,5] [3,1]+6",    {1,2,3,4,5},{0,1,2},1, false, 3, 1, 6);
    test("sup [3,1,2,5] wm2(nosh P)",  {3,1,2,5}, {0,1,2}, 2, false, 3, 1, 6);
    test("sup [3,1,2,5] wm4(sh j>=3)", {3,1,2,5}, {0,1,2}, 4, false, 3, 1, 6);
    test("sup [3,1,2,5] wm5(EL for P)",{3,1,2,5}, {0,1,2}, 5, false, 3, 1, 6);
    test("supv [3,1,2,5] own (K=96)",  {3,1,2,5}, {0,1,2,3}, 1, false, 3, 1, 6);
    test("supc [3,1,2,5] own (K=96)",  {3,1,2,5}, {0,1,2,4}, 1, false, 3, 1, 6);
    return 0;
}
