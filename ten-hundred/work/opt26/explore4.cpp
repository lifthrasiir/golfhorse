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
    string s, u;
    string p;    // parent_u + a
    string vsk;  // vowel skeleton (l<7?a:'1')
    string csk;  // consonant skeleton (l>6?a:'0')
    string top9; // l<10?a:'1'
    string top12;// l<13?a:'1'
    string vonly;// vowels only
    string conly;// consonants only
    string skip1;// parent_s (s[:-1])
    string q;    // parent_s + vc
};

vector<Decision> gen_decisions(const string& ord) {
    vector<Decision> decs;
    decs.reserve(22000);
    function<void(string,string,string,string,string,string,string,string,string,string,string)> dfs =
    [&](string s, string u, string p, string vsk, string csk, string top9, string top12, string vonly, string conly, string skip1, string q) {
        for (int l = 0; l <= 26; l++) {
            int bit_l = (l == 0) ? (WSET.count(s) ? 1 : 0) : (PSET.count(s + ord[l - 1]) ? 1 : 0);
            decs.push_back({bit_l, l, l, s, u, p, vsk, csk, top9, top12, vonly, conly, skip1, q});
            if (!bit_l) continue;
            if (l > 0) {
                char ch = ord[l - 1];
                char cl = (l > 6 ? '1' : '0');
                dfs(s + ch,
                    u + cl,
                    u + ch,
                    vsk + (l < 7 ? ch : '1'),
                    csk + (l > 6 ? ch : '0'),
                    top9 + (l < 10 ? ch : '1'),
                    top12 + (l < 13 ? ch : '1'),
                    vonly + (l < 7 ? string(1, ch) : ""),
                    conly + (l > 6 ? string(1, ch) : ""),
                    s,
                    s + cl);
            }
            int has_more = 0;
            for (int k = l; k < 26; k++) if (PSET.count(s + ord[k])) { has_more = 1; break; }
            decs.push_back({has_more, (~l) >> 3, l, s, u, p, vsk, csk, top9, top12, vonly, conly, skip1, q});
            if (!has_more) break;
        }
    };
    dfs("", "2", "", "2", "2", "2", "2", "2", "2", "", "");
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
    // Aggregated per row: unique wid -> summed x!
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

vector<double> fit_newton(const Dataset& ds, int iters = 15) {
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

// FIXED quantize_cd: rows already aggregate duplicate wids!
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

const string& get_stream(const Decision& d, int sid) {
    switch (sid) {
        case 0: return d.s;
        case 1: return d.u;
        case 2: return d.p;
        case 3: return d.vsk;
        case 4: return d.csk;
        case 5: return d.top9;
        case 6: return d.top12;
        case 7: return d.vonly;
        case 8: return d.conly;
        case 9: return d.skip1;
        case 10: return d.q;
    }
    return d.s;
}

Dataset build_ds(const vector<Decision>& decs, const vector<int>& orders, const vector<int>& sids, int wmode, bool sep_ck = false) {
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
                if (it == cnt.end()) it = cnt.emplace(ck, make_pair(3.0, 1.0)).first;
                bool not_vj = (j >= (int)v.size());
                string wk;
                if (wmode == 0) { // v < $
                    bool v_lt_s = (v < d.s);
                    wk = dt + "_" + to_string(j) + "_" + to_string(v_lt_s) + "_" + to_string(not_vj);
                } else if (wmode == 1) { // own k
                    wk = dt + "_" + to_string(j) + "_" + to_string(k) + "_" + to_string(not_vj);
                } else if (wmode == 2) { // own k, no !v[j]
                    wk = dt + "_" + to_string(j) + "_" + to_string(k);
                }
                raw.push_back({get_wid(wk), log(it->second.first / it->second.second)});
                upd.push_back(&it->second);
            }
        }
        // Aggregate duplicate wids in raw!
        sort(raw.begin(), raw.end());
        vector<pair<int, double>> agg;
        for (auto& kv : raw) {
            if (!agg.empty() && agg.back().first == kv.first) agg.back().second += kv.second;
            else agg.push_back(kv);
        }
        ds.rows.push_back(std::move(agg));
        ds.bits.push_back(d.b);
        for (auto* p : upd) {
            if (d.b) p->second += 6.0;
            else p->first += 6.0;
        }
    }
    return ds;
}

int main() {
    load_words("/Users/senokay/Works/git/golfhorse/ten-hundred/ten-hundred.txt");
    string ord = "oeiauyrlhntspgwcmdkfbvzxqj";
    auto decs = gen_decisions(ord);

    auto l8 = make_lin(8, -0.4, 0.6);
    auto l5 = make_lin(5, -0.35, 0.55);
    auto l4 = make_lin(4, -0.25, 0.55);
    auto l11 = make_lin(11, -0.45, 0.65);

    auto run = [&](const string& name, const vector<int>& ords, const vector<int>& sids, int wmode, bool sep = false) {
        auto ds = build_ds(decs, ords, sids, wmode, sep);
        auto w = fit_newton(ds);
        double lc = eval_loss(ds, w);
        double q8 = quantize_cd(ds, w, l8);
        double q5 = quantize_cd(ds, w, l5);
        double q4 = quantize_cd(ds, w, l4);
        double q11 = quantize_cd(ds, w, l11);
        double s8 = ds.nk * 3.0 / log2(142.0);
        double s5 = ds.nk * log2(5.0) / log2(142.0);
        double s4 = ds.nk * 2.0 / log2(142.0);
        printf("%-36s | K=%2d | cont=%7.2f | q11=%7.2f | q8+s=%7.2f | q5+s=%7.2f | q4+s=%7.2f\n",
               name.c_str(), ds.nk, lc, q11, q8 + s8, q5 + s5, q4 + s4);
    };

    cout << "=== 1. TWO STREAMS (replacing A! ~+2 B code, 0 extra weights!) ===\n";
    run("Base [s, u] v<$",         {3,1,2,5}, {0,1}, 0);
    run("[s, vsk(l<7?a:1)] v<$",   {3,1,2,5}, {0,3}, 0);
    run("[s, csk(l>6?a:0)] v<$",   {3,1,2,5}, {0,4}, 0);
    run("[s, top9(l<10?a:1)] v<$", {3,1,2,5}, {0,5}, 0);
    run("[s, top12(l<13?a:1)] v<$",{3,1,2,5}, {0,6}, 0);
    run("[s, vonly] v<$",          {3,1,2,5}, {0,7}, 0);
    run("[s, conly] v<$",          {3,1,2,5}, {0,8}, 0);
    run("[s, p(A+a)] v<$",         {3,1,2,5}, {0,2}, 0);
    run("[s, q($+vc)] v<$",        {3,1,2,5}, {0,10}, 0);

    cout << "\n=== 2. THREE STREAMS [s, u, X] (shared v<$, K=45!) ===\n";
    run("[s, u, p(A+a)] v<$",      {3,1,2,5}, {0,1,2}, 0);
    run("[s, u, vsk] v<$",         {3,1,2,5}, {0,1,3}, 0);
    run("[s, u, csk] v<$",         {3,1,2,5}, {0,1,4}, 0);
    run("[s, u, top9] v<$",        {3,1,2,5}, {0,1,5}, 0);
    run("[s, u, top12] v<$",       {3,1,2,5}, {0,1,6}, 0);
    run("[s, u, vonly] v<$",       {3,1,2,5}, {0,1,7}, 0);
    run("[s, u, conly] v<$",       {3,1,2,5}, {0,1,8}, 0);
    run("[s, u, skip1] v<$",       {3,1,2,5}, {0,1,9}, 0);
    run("[s, u, q($+vc)] v<$",     {3,1,2,5}, {0,1,10}, 0);

    cout << "\n=== 3. THREE STREAMS [s, u, X] (own vi, K=72!) ===\n";
    run("[s, u, p(A+a)] own",      {3,1,2,5}, {0,1,2}, 1);
    run("[s, u, vsk] own",         {3,1,2,5}, {0,1,3}, 1);
    run("[s, u, csk] own",         {3,1,2,5}, {0,1,4}, 1);
    run("[s, u, top9] own",        {3,1,2,5}, {0,1,5}, 1);
    run("[s, u, top12] own",       {3,1,2,5}, {0,1,6}, 1);
    run("[s, u, vonly] own",       {3,1,2,5}, {0,1,7}, 1);
    run("[s, u, conly] own",       {3,1,2,5}, {0,1,8}, 1);
    run("[s, u, skip1] own",       {3,1,2,5}, {0,1,9}, 1);
    run("[s, u, q($+vc)] own",     {3,1,2,5}, {0,1,10}, 1);

    cout << "\n=== 4. TWO-STREAM COMBOS (e.g. [s, vsk], [vsk, csk], [s, vsk, csk]) ===\n";
    run("[s, vsk, csk] v<$",       {3,1,2,5}, {0,3,4}, 0);
    run("[s, vsk, csk] own",       {3,1,2,5}, {0,3,4}, 1);
    run("[s, vsk, p] v<$",         {3,1,2,5}, {0,3,2}, 0);
    run("[s, vsk, p] own",         {3,1,2,5}, {0,3,2}, 1);
    run("[s, csk, p] v<$",         {3,1,2,5}, {0,4,2}, 0);
    run("[s, csk, p] own",         {3,1,2,5}, {0,4,2}, 1);
    run("[s, u, vsk, p] v<$",      {3,1,2,5}, {0,1,3,2}, 0);
    run("[s, u, vsk, p] own",      {3,1,2,5}, {0,1,3,2}, 1);
    run("[s, u, csk, p] v<$",      {3,1,2,5}, {0,1,4,2}, 0);
    run("[s, u, csk, p] own",      {3,1,2,5}, {0,1,4,2}, 1);
    run("[s, u, vsk, csk] v<$",    {3,1,2,5}, {0,1,3,4}, 0);
    run("[s, u, vsk, csk] own",    {3,1,2,5}, {0,1,3,4}, 1);
    run("[s, u, p, q] v<$ FIXED",  {3,1,2,5}, {0,1,2,10}, 0);
    run("[s, u, p, q] own FIXED",  {3,1,2,5}, {0,1,2,10}, 1);
    return 0;
}
