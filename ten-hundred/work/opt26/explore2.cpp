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
    string s, u, p; // p = prev_u + last_char (i.e. A + a)
};

vector<Decision> gen_decisions(const string& ord, bool lgt6 = true) {
    vector<Decision> decs;
    decs.reserve(22000);
    function<void(const string&, const string&, const string&)> dfs = [&](const string& s, const string& u, const string& p) {
        for (int l = 0; l <= 26; l++) {
            int bit_l = (l == 0) ? (WSET.count(s) ? 1 : 0) : (PSET.count(s + ord[l - 1]) ? 1 : 0);
            decs.push_back({bit_l, l, l, s, u, p});
            if (!bit_l) continue;
            if (l > 0) {
                char ch = ord[l - 1];
                char cl = lgt6 ? (l > 6 ? '1' : '0') : (l < 7 ? '1' : '0');
                dfs(s + ch, u + cl, u + ch);
            }
            int has_more = 0;
            for (int k = l; k < 26; k++) if (PSET.count(s + ord[k])) { has_more = 1; break; }
            decs.push_back({has_more, (~l) >> 3, l, s, u, p});
            if (!has_more) break;
        }
    };
    dfs("", "2", "2");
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

vector<double> fit_newton(const Dataset& ds, int iters = 14) {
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
    for (int pass = 0; pass < 8; pass++) {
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
    if (j < 0) return "";
    if (j == 0) return v;
    if ((int)v.size() <= j) return v;
    return v.substr(v.size() - j);
}

// Generic JS-faithful stream evaluator
Dataset build_streams(
    const vector<Decision>& decs,
    const vector<int>& orders,
    int stream_mode,
    int wkey_mode = 0, // 0: [D/0, j, v<$, !v[j]], 1: [D/0, j, vi, !v[j]], 2: [D/0, j, vi]
    bool sep_stream_in_ckey = false
) {
    Dataset ds;
    unordered_map<string, pair<double, double>> cnt;
    cnt.reserve(65536);
    unordered_map<string, int> wid;
    auto get_wid = [&](const string& wk) -> int {
        auto it = wid.find(wk);
        if (it != wid.end()) return it->second;
        int id = ds.nk++; wid[wk] = id; return id;
    };

    for (const auto& d : decs) {
        vector<pair<int, double>> row;
        vector<pair<double, double>*> upd;
        string dt = (d.D == 0 ? "E" : (d.D < 0 ? "M" : "L"));
        string Ds = to_string(d.D);
        string p_plus_0 = d.p + "0";
        string s2_p = (d.u.size() >= 2 ? d.u.substr(0, d.u.size() - 2) : "") + (d.s.size() >= 2 ? d.s.substr(d.s.size() - 2) : d.s);
        string cand_s = (d.D > 0 ? (d.l < 7 ? "V" : "C") : dt);

        vector<string> vs;
        if (stream_mode == 0) vs = {d.s, d.u}; // baseline
        else if (stream_mode == 1) vs = {d.s, d.u, d.p}; // [$, A, A+a]
        else if (stream_mode == 2) vs = {d.s, d.u, p_plus_0}; // [$, A, A+a+'0']
        else if (stream_mode == 3) vs = {d.s, d.p}; // replace A with A+a!
        else if (stream_mode == 4) vs = {d.s, p_plus_0}; // replace A with A+a+'0'
        else if (stream_mode == 5) vs = {d.s, d.u, d.p, s2_p}; // 4 streams
        else if (stream_mode == 6) vs = {d.s, d.u, d.u + (d.s.empty() ? "" : d.s.substr(d.s.size()-1))}; // [$, A, A+s[-1]]

        for (int j : orders) {
            for (int vi = 0; vi < (int)vs.size(); vi++) {
                const string& v = vs[vi];
                string sl = slice_end(v, j);
                string ck = sl + to_string(j) + Ds + (sep_stream_in_ckey ? ("|" + to_string(vi)) : "");
                auto it = cnt.find(ck);
                if (it == cnt.end()) it = cnt.emplace(ck, make_pair(3.0, 1.0)).first;
                bool v_lt_s = (v < d.s);
                bool not_vj = (j >= (int)v.size()); // JS !v[j]
                string wk;
                if (wkey_mode == 0) wk = dt + "_" + to_string(j) + "_" + to_string(v_lt_s) + "_" + to_string(not_vj);
                else if (wkey_mode == 1) wk = dt + "_" + to_string(j) + "_" + to_string(vi) + "_" + to_string(not_vj);
                else if (wkey_mode == 2) wk = dt + "_" + to_string(j) + "_" + to_string(vi);
                row.push_back({get_wid(wk), log(it->second.first / it->second.second)});
                upd.push_back(&it->second);
            }
        }
        // Special mode 10: baseline + cand_cls on s,u
        if (stream_mode == 10) {
            // already did nothing above; rebuild
        }
        ds.rows.push_back(std::move(row));
        ds.bits.push_back(d.b);
        for (auto* p : upd) {
            if (d.b) p->second += 6.0;
            else p->first += 6.0;
        }
    }
    return ds;
}

vector<double> make_lin(int n, double lo, double hi) {
    vector<double> v(n);
    for (int i = 0; i < n; i++) v[i] = lo + (hi - lo) * i / (n - 1);
    return v;
}

int main() {
    load_words("/Users/senokay/Works/git/golfhorse/ten-hundred/ten-hundred.txt");
    string ord = "oeiauyrlhntspgwcmdkfbvzxqj";
    auto decs = gen_decisions(ord, true); // l>6

    // 1. Test weight level ranges on baseline!
    cout << "=== 1. WEIGHT RANGE & QUANTIZATION ON BASELINE ([3,1,2,5], [$,A]) ===\n";
    auto ds_base = build_streams(decs, {3,1,2,5}, 0, 0);
    auto w_base = fit_newton(ds_base);
    double lc_base = eval_loss(ds_base, w_base);
    printf("Baseline K=%d, continuous = %.3f B\n", ds_base.nk, lc_base);
    struct RangeTest { string name; vector<double> lev; };
    vector<RangeTest> rts = {
        {"8L [-0.4, +0.6] (.6-m/7)", make_lin(8, -0.4, 0.6)},
        {"8L [-0.5, +0.9] (.9-m/5)", make_lin(8, -0.5, 0.9)},
        {"8L [-0.6, +0.8] (.8-m/5)", make_lin(8, -0.6, 0.8)},
        {"8L [-0.7, +0.7] (.7-m/5)", make_lin(8, -0.7, 0.7)},
        {"8L [-0.4, +1.0] (1-m/5)",  make_lin(8, -0.4, 1.0)},
        {"8L [-0.75,+1.0] (1-m/4)",  make_lin(8, -0.75, 1.0)},
        {"8L [-0.65,+1.1] (1.1-m/4)",make_lin(8, -0.65, 1.1)},
        {"8L [-0.55,+1.2] (1.2-m/4)",make_lin(8, -0.55, 1.2)},
        {"8L [-0.85,+0.9] (.9-m/4)", make_lin(8, -0.85, 0.9)},
        {"8L [-0.6, +1.15]",         make_lin(8, -0.6, 1.15)},
        {"8L [-0.5, +1.25]",         make_lin(8, -0.5, 1.25)},
        {"8L [-0.8, +1.3] (1.3-m*3/10)", make_lin(8, -0.8, 1.3)},
        {"8L [-0.7, +1.4] (1.4-m*.3)",   make_lin(8, -0.7, 1.4)},
        {"16L [-0.8, +1.4]",         make_lin(16, -0.8, 1.4)},
        {"11L [-0.8, +1.4]",         make_lin(11, -0.8, 1.4)},
    };
    // Also nonlinear 8L: e.g. (m-3)^3 / c or m*m
    {
        vector<double> v(8);
        for (int m = 0; m < 8; m++) v[m] = (m - 3.0) * (m - 3.0) * (m - 3.0) / 35.0 + 0.15;
        rts.push_back({"8L cubic (m-3)^3/35+.15", v});
    }
    {
        vector<double> v(8);
        for (int m = 0; m < 8; m++) v[m] = 1.6 - m * m / 20.0;
        rts.push_back({"8L quad 1.6-m*m/20", v});
    }
    for (auto& rt : rts) {
        double q = quantize_cd(ds_base, w_base, rt.lev);
        double side = ds_base.nk * log2((double)rt.lev.size()) / log2(142.0);
        printf("  %-30s | q=%7.3f | side=%5.2f | q+side=%7.3f\n", rt.name.c_str(), q, side, q + side);
    }

    // 2. Test 3rd stream P = A+a and variants!
    cout << "\n=== 2. STREAM & ORDER ARCHITECTURES ===\n";
    auto lev_best8 = make_lin(8, -0.75, 1.0);
    auto lev_old8  = make_lin(8, -0.4, 0.6);
    auto test_arch = [&](const string& name, vector<int> orders, int smode, int wmode, bool sep = false) {
        auto ds = build_streams(decs, orders, smode, wmode, sep);
        auto w = fit_newton(ds);
        double lc = eval_loss(ds, w);
        double q_old = quantize_cd(ds, w, lev_old8);
        double q_new = quantize_cd(ds, w, lev_best8);
        double side8 = ds.nk * 3.0 / log2(142.0);
        printf("%-40s | K=%2d | cont=%7.2f | old8+s=%7.2f | new8+s=%7.2f\n",
               name.c_str(), ds.nk, lc, q_old + side8, q_new + side8);
    };

    test_arch("Base [3,1,2,5] [$,A] v<$",         {3,1,2,5}, 0, 0);
    test_arch("Base [3,1,2,0] [$,A] v<$",         {3,1,2,0}, 0, 0);
    test_arch("Base [3,1,2,4] [$,A] v<$",         {3,1,2,4}, 0, 0);
    test_arch("Base [3,1,2,6] [$,A] v<$",         {3,1,2,6}, 0, 0);
    test_arch("Base [1,2,3] [$,A] v<$",           {1,2,3},   0, 0);
    test_arch("Base [1,2,4] [$,A] v<$",           {1,2,4},   0, 0);
    test_arch("Base [1,2,5] [$,A] v<$",           {1,2,5},   0, 0);
    test_arch("Base [1,2,3,4,5] [$,A] v<$",       {1,2,3,4,5}, 0, 0);
    test_arch("Base [1,2,3,5,0] [$,A] v<$",       {1,2,3,5,0}, 0, 0);

    cout << "\n--- Replacing A with P=A+a ---\n";
    test_arch("[3,1,2,5] [$,P] v<$",              {3,1,2,5}, 3, 0);
    test_arch("[3,1,2,5] [$,P] vi",               {3,1,2,5}, 3, 1, true);
    test_arch("[3,1,2,5] [$,P+'0'] v<$",          {3,1,2,5}, 4, 0);
    test_arch("[3,1,2,0] [$,P] v<$",              {3,1,2,0}, 3, 0);
    test_arch("[3,1,2,0] [$,P+'0'] v<$",          {3,1,2,0}, 4, 0);

    cout << "\n--- 3 Streams: [$, A, P=A+a] ---\n";
    test_arch("[3,1,2,5] [$,A,P] shared v<$",     {3,1,2,5}, 1, 0);
    test_arch("[3,1,2,5] [$,A,P] own vi",         {3,1,2,5}, 1, 1);
    test_arch("[3,1,2,5] [$,A,P] sep_ck+own",     {3,1,2,5}, 1, 1, true);
    test_arch("[3,1,2,5] [$,A,P+'0'] shared v<$", {3,1,2,5}, 2, 0);
    test_arch("[3,1,2,5] [$,A,P+'0'] own vi",     {3,1,2,5}, 2, 1);
    test_arch("[3,1,2,0] [$,A,P] shared v<$",     {3,1,2,0}, 1, 0);
    test_arch("[3,1,2,0] [$,A,P] own vi",         {3,1,2,0}, 1, 1);
    test_arch("[3,1,2,0] [$,A,P+'0'] shared v<$", {3,1,2,0}, 2, 0);
    test_arch("[3,1,2,0] [$,A,P+'0'] own vi",     {3,1,2,0}, 2, 1);
    test_arch("[1,2,3]   [$,A,P] shared v<$",     {1,2,3},   1, 0);
    test_arch("[1,2,3]   [$,A,P] own vi",         {1,2,3},   1, 1);
    test_arch("[1,2,3]   [$,A,P+'0'] shared v<$", {1,2,3},   2, 0);
    test_arch("[1,2,3]   [$,A,P+'0'] own vi",     {1,2,3},   2, 1);
    test_arch("[2,1,3,5] [$,A,u+s[-1]] shared",   {3,1,2,5}, 6, 0);
    test_arch("[2,1,3,5] [$,A,u+s[-1]] own vi",   {3,1,2,5}, 6, 1);
    test_arch("[1,2,4]   [$,A,P] shared v<$",     {1,2,4},   1, 0);
    test_arch("[1,2,4]   [$,A,P] own vi",         {1,2,4},   1, 1);
    test_arch("[1,2,4]   [$,A,P+'0'] own vi",     {1,2,4},   2, 1);
    test_arch("[1,2,5]   [$,A,P] own vi",         {1,2,5},   1, 1);
    test_arch("[1,2,3,5] 4-stream [$,A,P,s2p]",   {3,1,2,5}, 5, 1, true);
    test_arch("[1,2,3]   4-stream [$,A,P,s2p]",   {1,2,3},   5, 1, true);

    return 0;
}
