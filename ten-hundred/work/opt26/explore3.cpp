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
    string s;  // exact letters
    string u;  // V/C pattern (starts "2")
    string p;  // parent_u + last_char (A+a)
    string q;  // parent_s + last_vc ($ + +(l>6))
    string r;  // parent_p + last_vc (P + +(l>6))
    string z;  // parent_q + last_char (Q + a)
};

vector<Decision> gen_decisions(const string& ord, int m_mode = 0) {
    vector<Decision> decs;
    decs.reserve(22000);
    function<void(const string&, const string&, const string&, const string&, const string&, const string&)> dfs =
    [&](const string& s, const string& u, const string& p, const string& q, const string& r, const string& z) {
        for (int l = 0; l <= 26; l++) {
            int bit_l = (l == 0) ? (WSET.count(s) ? 1 : 0) : (PSET.count(s + ord[l - 1]) ? 1 : 0);
            decs.push_back({bit_l, l, l, s, u, p, q, r, z});
            if (!bit_l) continue;
            if (l > 0) {
                char ch = ord[l - 1];
                char cl = (l > 6 ? '1' : '0');
                dfs(s + ch, u + cl, u + ch, s + cl, p + cl, q + ch);
            }
            int has_more = 0;
            for (int k = l; k < 26; k++) if (PSET.count(s + ord[k])) { has_more = 1; break; }
            int mD = (~l) >> 3;
            if (m_mode == 1) mD = (~l) >> 2;
            else if (m_mode == 2) mD = (~l) >> 4;
            else if (m_mode == 3) mD = (l == 0 ? -9 : (~l) >> 3);
            else if (m_mode == 4) mD = -1 - (l / 5);
            else if (m_mode == 5) mD = -1 - (l / 6);
            else if (m_mode == 6) mD = -1 - (l > 0) - (l > 6) - (l > 14);
            decs.push_back({has_more, mD, l, s, u, p, q, r, z});
            if (!has_more) break;
        }
    };
    dfs("", "2", "", "", "", "");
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

vector<double> make_lin(int n, double lo, double hi) {
    vector<double> v(n);
    for (int i = 0; i < n; i++) v[i] = lo + (hi - lo) * i / (n - 1);
    return v;
}

// Stream bitmask: 1=s, 2=u, 4=p(A+a), 8=q($+vc), 16=r(P+vc), 32=z(Q+a)
Dataset build_multi(
    const vector<Decision>& decs,
    const vector<int>& orders,
    int mask,
    int wkey_mode, // 0: v<$, 1: vi(own), 2: {s,p} vs {u,q} (v_ends_digit), 3: vi no short, 4: v<$ with p starting '~'
    bool add_cand_cls = false,
    double p0 = 3.0, double p1 = 1.0, double inc = 6.0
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

        vector<pair<int, string>> vs;
        if (mask & 1) vs.push_back({0, d.s});
        if (mask & 2) vs.push_back({1, d.u});
        if (mask & 4) vs.push_back({2, d.p});
        if (mask & 8) vs.push_back({3, d.q});
        if (mask & 16) vs.push_back({4, d.r});
        if (mask & 32) vs.push_back({5, d.z});

        for (int j : orders) {
            for (int k = 0; k < (int)vs.size(); k++) {
                int sid = vs[k].first;
                const string& v = vs[k].second;
                string sl = slice_end(v, j);
                // Exact JS ckey: v.slice(-j)+j+D (no extra separator!)
                string ck = sl + to_string(j) + Ds;
                auto it = cnt.find(ck);
                if (it == cnt.end()) it = cnt.emplace(ck, make_pair(p0, p1)).first;
                bool not_vj = (j >= (int)v.size());
                string wk;
                if (wkey_mode == 0) {
                    bool v_lt_s = (v < d.s);
                    wk = dt + "_" + to_string(j) + "_" + to_string(v_lt_s) + "_" + to_string(not_vj);
                } else if (wkey_mode == 1) {
                    wk = dt + "_" + to_string(j) + "_" + to_string(sid) + "_" + to_string(not_vj);
                } else if (wkey_mode == 2) {
                    // group by whether last char is letter vs digit! (s,p,z -> 0; u,q,r -> 1)
                    bool is_dig = (!v.empty() && v.back() <= '2');
                    wk = dt + "_" + to_string(j) + "_" + to_string(is_dig) + "_" + to_string(not_vj);
                } else if (wkey_mode == 3) {
                    wk = dt + "_" + to_string(j) + "_" + to_string(sid);
                } else if (wkey_mode == 4) {
                    // v > $ or v < $ -> 3-way sign? No, {s, p} vs {u} by starting p with '~' or comparing v[0]
                    int grp = (sid == 0 || sid == 2) ? 0 : (sid == 1 ? 1 : 2);
                    wk = dt + "_" + to_string(j) + "_" + to_string(grp) + "_" + to_string(not_vj);
                } else if (wkey_mode == 5) {
                    // only !v[j] for s,u; NOT for p,q!
                    int sh = (sid <= 1) ? (not_vj ? 1 : 0) : 0;
                    wk = dt + "_" + to_string(j) + "_" + to_string(sid) + "_" + to_string(sh);
                }
                row.push_back({get_wid(wk), log(it->second.first / it->second.second)});
                upd.push_back(&it->second);
            }
        }
        if (add_cand_cls && d.D > 0) {
            string cc = (d.l > 6 ? "C" : "V");
            for (int j : {1, 2, 3}) {
                string sl = slice_end(d.s, j);
                string ck = sl + to_string(j) + cc;
                auto it = cnt.find(ck);
                if (it == cnt.end()) it = cnt.emplace(ck, make_pair(p0, p1)).first;
                bool not_vj = (j >= (int)d.s.size());
                string wk = "CC_" + to_string(j) + "_" + to_string(not_vj);
                row.push_back({get_wid(wk), log(it->second.first / it->second.second)});
                upd.push_back(&it->second);
            }
        }
        ds.rows.push_back(std::move(row));
        ds.bits.push_back(d.b);
        for (auto* p : upd) {
            if (d.b) p->second += inc;
            else p->first += inc;
        }
    }
    return ds;
}

int main() {
    load_words("/Users/senokay/Works/git/golfhorse/ten-hundred/ten-hundred.txt");
    string ord = "oeiauyrlhntspgwcmdkfbvzxqj";
    auto decs = gen_decisions(ord, 0);

    auto l8 = make_lin(8, -0.4, 0.6);
    auto l6 = make_lin(6, -0.35, 0.55);
    auto l5 = make_lin(5, -0.3, 0.5);
    auto l4 = make_lin(4, -0.2, 0.55);
    auto l4b = make_lin(4, -0.25, 0.50);

    auto run = [&](const string& name, const Dataset& ds) {
        auto w = fit_newton(ds);
        double lc = eval_loss(ds, w);
        double q8 = quantize_cd(ds, w, l8) + ds.nk * 3.0 / log2(142.0);
        double q6 = quantize_cd(ds, w, l6) + ds.nk * log2(6.0) / log2(142.0);
        double q5 = quantize_cd(ds, w, l5) + ds.nk * log2(5.0) / log2(142.0);
        double q4 = min(quantize_cd(ds, w, l4), quantize_cd(ds, w, l4b)) + ds.nk * 2.0 / log2(142.0);
        printf("%-40s | K=%2d | cont=%7.2f | q8+s=%7.2f | q6+s=%7.2f | q5+s=%7.2f | q4+s=%7.2f\n",
               name.c_str(), ds.nk, lc, q8, q6, q5, q4);
    };

    cout << "=== BASELINE & STREAM COMBINATIONS (orders=[3,1,2,5]) ===\n";
    run("Base [s,u] v<$",                   build_multi(decs, {3,1,2,5}, 1|2, 0));
    run("[s,u,p] v<$ (shared u,p)",         build_multi(decs, {3,1,2,5}, 1|2|4, 0));
    run("[s,u,p] end_dig (shared s,p)",     build_multi(decs, {3,1,2,5}, 1|2|4, 2));
    run("[s,u,p] own vi",                   build_multi(decs, {3,1,2,5}, 1|2|4, 1));
    run("[s,u,p] own vi (no sh for p)",     build_multi(decs, {3,1,2,5}, 1|2|4, 5));
    run("[s,u,q] v<$ (q=$+vc)",             build_multi(decs, {3,1,2,5}, 1|2|8, 0));
    run("[s,u,q] end_dig (shared u,q)",     build_multi(decs, {3,1,2,5}, 1|2|8, 2));
    run("[s,u,q] own vi",                   build_multi(decs, {3,1,2,5}, 1|2|8, 1));
    run("[s,u,p,q] v<$",                    build_multi(decs, {3,1,2,5}, 1|2|4|8, 0));
    run("[s,u,p,q] end_dig ({s,p}vs{u,q})", build_multi(decs, {3,1,2,5}, 1|2|4|8, 2));
    run("[s,u,p,q] own vi",                 build_multi(decs, {3,1,2,5}, 1|2|4|8, 1));
    run("[s,u,p,q] own (no sh for p,q)",    build_multi(decs, {3,1,2,5}, 1|2|4|8, 5));
    run("[s,u,p,q,r] end_dig",              build_multi(decs, {3,1,2,5}, 1|2|4|8|16, 2));
    run("[s,u,p,q,r,z] end_dig",            build_multi(decs, {3,1,2,5}, 1|2|4|8|16|32, 2));

    cout << "\n=== WITH DIFFERENT ORDERS ===\n";
    run("[s,u,p,q] [1,2,3] end_dig",        build_multi(decs, {1,2,3}, 1|2|4|8, 2));
    run("[s,u,p,q] [1,2,3] v<$",            build_multi(decs, {1,2,3}, 1|2|4|8, 0));
    run("[s,u,p,q] [1,2,4] end_dig",        build_multi(decs, {1,2,4}, 1|2|4|8, 2));
    run("[s,u,p,q] [1,2,5] end_dig",        build_multi(decs, {1,2,5}, 1|2|4|8, 2));
    run("[s,u,p,q] [2,3,5] end_dig",        build_multi(decs, {2,3,5}, 1|2|4|8, 2));
    run("[s,u,p,q] [1,3,5] end_dig",        build_multi(decs, {1,3,5}, 1|2|4|8, 2));
    run("[s,u,p,q] [3,1,2,4] end_dig",      build_multi(decs, {3,1,2,4}, 1|2|4|8, 2));
    run("[s,u,p,q] [3,1,2,6] end_dig",      build_multi(decs, {3,1,2,6}, 1|2|4|8, 2));
    run("[s,u,p,q] [3,1,2,5] +cand_cls",    build_multi(decs, {3,1,2,5}, 1|2|4|8, 2, true));
    run("[s,u,p,q] [3,1,2,5] p=[2,1]+4",    build_multi(decs, {3,1,2,5}, 1|2|4|8, 2, false, 2, 1, 4));
    run("[s,u,p,q] [3,1,2,5] p=[3,1]+8",    build_multi(decs, {3,1,2,5}, 1|2|4|8, 2, false, 3, 1, 8));
    run("[s,u,p,q] [3,1,2,5] p=[4,1]+8",    build_multi(decs, {3,1,2,5}, 1|2|4|8, 2, false, 4, 1, 8));
    run("[s,u,p,q] [3,1,2,5] p=[3,2]+9",    build_multi(decs, {3,1,2,5}, 1|2|4|8, 2, false, 3, 2, 9));

    cout << "\n=== M BUCKETS on [s,u,p,q] end_dig ===\n";
    const char* mnames[] = {"~l>>3", "~l>>2", "~l>>4", "l?~l>>3:-9", "-1-l/5", "-1-l/6", "4-bkt custom"};
    for (int mm = 0; mm <= 6; mm++) {
        auto dm = gen_decisions(ord, mm);
        run(string("M=") + mnames[mm], build_multi(dm, {3,1,2,5}, 1|2|4|8, 2));
    }
    return 0;
}
