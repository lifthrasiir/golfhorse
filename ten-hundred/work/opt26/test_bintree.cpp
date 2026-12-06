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

struct Dec {
    int b;
    string D;   // decision key
    string dt;  // weight type (E, L, R, M, etc.)
    string s, u, p;
};

// Binary partition tree over letters!
// split_mode:
// 0 = midpoint (len/2)
// 1 = phonetic root split (6 | 20), then midpoint
// 2 = biased split (len/3, at least 1)
// 3 = phonetic 4-way root (6 | 8 | 12), then midpoint
// 4 = 2-level group-skip: groups {vowels 6, cons 20}, unary inside!
// 5 = 2-level group-skip: groups {6, 6, 6, 8}, unary inside!
// 6 = 2-level group-skip: groups {6, 8, 12}, unary inside!
// 7 = Huffman-like split by letter freq in trie!
vector<Dec> gen_bintree(const string& ord, int split_mode, int r_key_mode = 0) {
    vector<Dec> decs;
    decs.reserve(25000);
    auto is_vowel = [&](char c) {
        return ord.find(c) < 6;
    };
    auto has_any_in = [&](const string& s, const string& sub) {
        for (char c : sub) if (PSET.count(s + c)) return 1;
        return 0;
    };

    function<void(string, string, string)> dfs;

    // Recursive binary partition over non-empty letter subset `sub`
    function<void(const string&, const string&, const string&, const string&, int)> rec_bin =
    [&](const string& s, const string& u, const string& p, const string& sub, int dep) {
        if (sub.size() == 1) {
            char c = sub[0];
            char cl = is_vowel(c) ? '0' : '1';
            dfs(s + c, u + cl, u + c);
            return;
        }
        int n = sub.size();
        int mid = n / 2;
        if (split_mode == 1 && dep == 0) mid = 6;
        else if (split_mode == 2) mid = max(1, n / 3);
        else if (split_mode == 3) {
            if (dep == 0) mid = 6;
            else if (dep == 1 && n == 20) mid = 8;
        } else if (split_mode == 7) {
            // Split roughly 40/60 (skewed toward high-freq left)
            mid = max(1, (int)(n * 0.35 + 0.5));
        }
        string L = sub.substr(0, mid);
        string R = sub.substr(mid);
        int hasL = has_any_in(s, L);
        int hasR = has_any_in(s, R);
        // Ask: does L have any child?
        decs.push_back({hasL, "L" + sub, "L", s, u, p});
        if (hasL) {
            rec_bin(s, u, p, L, dep + 1);
            // Ask: does R ALSO have a child?
            string rkey = (r_key_mode == 0) ? ("R" + sub) : ("R" + to_string(dep));
            string rdt  = (r_key_mode == 2) ? "L" : "R";
            decs.push_back({hasR, rkey, rdt, s, u, p});
            if (hasR) rec_bin(s, u, p, R, dep + 1);
        } else {
            // R MUST have a child (0 bits!)
            rec_bin(s, u, p, R, dep + 1);
        }
    };

    // 2-level group-skip + unary inside each group
    vector<string> groups;
    if (split_mode == 4) groups = {ord.substr(0, 6), ord.substr(6)};
    else if (split_mode == 5) groups = {ord.substr(0, 6), ord.substr(6, 6), ord.substr(12, 6), ord.substr(18)};
    else if (split_mode == 6) groups = {ord.substr(0, 6), ord.substr(6, 8), ord.substr(14)};

    auto run_groups = [&](const string& s, const string& u, const string& p) {
        // We KNOW at least one group is non-empty!
        int ng = groups.size();
        bool found_grp = false;
        for (int g = 0; g < ng; g++) {
            int hasG = has_any_in(s, groups[g]);
            // If last group and no earlier group found, MUST be 1 (0 bits!)
            if (g == ng - 1 && !found_grp) {
                hasG = 1;
            } else {
                decs.push_back({hasG, "G" + to_string(g), "G", s, u, p});
            }
            if (hasG) {
                found_grp = true;
                // Unary scan inside groups[g] (we KNOW >=1 child in groups[g]!)
                const string& G = groups[g];
                for (size_t i = 0; i < G.size(); i++) {
                    char c = G[i];
                    int hasC = PSET.count(s + c) ? 1 : 0;
                    decs.push_back({hasC, string("C") + c, "L", s, u, p});
                    if (hasC) {
                        char cl = is_vowel(c) ? '0' : '1';
                        dfs(s + c, u + cl, u + c);
                        int more_in_g = 0;
                        for (size_t k = i + 1; k < G.size(); k++) if (PSET.count(s + G[k])) { more_in_g = 1; break; }
                        if (i + 1 < G.size()) {
                            decs.push_back({more_in_g, "MG" + to_string(g) + "_" + to_string(i >> 2), "M", s, u, p});
                        }
                        if (!more_in_g) break;
                    }
                }
                // Ask if any LATER group has a child
                if (g + 1 < ng) {
                    int more_g = 0;
                    for (int g2 = g + 1; g2 < ng; g2++) if (has_any_in(s, groups[g2])) { more_g = 1; break; }
                    decs.push_back({more_g, "M" + to_string(g), "M", s, u, p});
                    if (!more_g) break;
                }
            }
        }
    };

    dfs = [&](string s, string u, string p) {
        int isw = WSET.count(s) ? 1 : 0;
        decs.push_back({isw, "E", "E", s, u, p});
        int has_any = has_any_in(s, ord);
        if (isw) {
            decs.push_back({has_any, "M0", "M", s, u, p});
            if (!has_any) return;
        }
        if (split_mode <= 3 || split_mode == 7) rec_bin(s, u, p, ord, 0);
        else run_groups(s, u, p);
    };

    dfs("", "2", "");
    return decs;
}

Dataset build_ds(const vector<Dec>& decs, bool use_p, bool own_w, double p0 = 3.0, double p1 = 1.0, double inc = 6.0) {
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
        vector<string> vs = {d.s, d.u};
        if (use_p) vs.push_back(d.p);
        for (int j : orders) {
            for (int k = 0; k < (int)vs.size(); k++) {
                const string& v = vs[k];
                string sl = slice_end(v, j);
                string ck = sl + "|" + to_string(j) + "|" + d.D;
                auto it = cnt.find(ck);
                if (it == cnt.end()) it = cnt.emplace(ck, make_pair(p0, p1)).first;
                bool not_vj = (j >= (int)v.size());
                string wk = d.dt + "_" + to_string(j) + "_" + to_string(own_w ? k : (int)(v < d.s)) + "_" + to_string(not_vj);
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

int main() {
    load_words("/Users/senokay/Works/git/golfhorse/ten-hundred/ten-hundred.txt");
    string ord = "oeiauyrlhntspgwcmdkfbvzxqj";
    string ord_abc = "abcdefghijklmnopqrstuvwxyz";
    auto l8 = make_lin(8, -0.4, 0.6);
    auto l8b = make_lin(8, -0.5, 0.7);

    auto test = [&](const string& name, const string& O, int sm, int rm, bool use_p, bool own_w, double p0 = 3.0, double p1 = 1.0, double inc = 6.0) {
        auto decs = gen_bintree(O, sm, rm);
        auto ds = build_ds(decs, use_p, own_w, p0, p1, inc);
        auto w = fit_newton(ds);
        double lc = eval_loss(ds, w);
        double q8 = min(quantize_cd(ds, w, l8), quantize_cd(ds, w, l8b));
        double s8 = ds.nk * 3.0 / log2(142.0);
        printf("%-36s | decs=%5zu | K=%2d | cont=%7.2f | q8=%7.2f | q8+s8=%7.2f\n",
               name.c_str(), decs.size(), ds.nk, lc, q8, q8 + s8);
    };

    cout << "=== BINARY PARTITION TREE & HIERARCHICAL GROUP-SKIP (Ref baseline: cont=1451.0, q8+s8=1474.0) ===\n";
    test("BinTree midpoint [s,u]",             ord, 0, 0, false, false);
    test("BinTree midpoint [s,u] R-dep",       ord, 0, 1, false, false);
    test("BinTree midpoint [s,u] R=L wt",      ord, 0, 2, false, false);
    test("BinTree phonetic(6|20) [s,u]",       ord, 1, 0, false, false);
    test("BinTree phonetic(6|20) [s,u] R=L",   ord, 1, 2, false, false);
    test("BinTree phonetic(6|20) [s,u] p=1,1", ord, 1, 2, false, false, 1.0, 1.0, 4.0);
    test("BinTree phonetic(6|20) [s,u] p=2,1", ord, 1, 2, false, false, 2.0, 1.0, 5.0);
    test("BinTree phonetic(6|20) [s,u,p]",     ord, 1, 2, true,  false);
    test("BinTree phonetic(6|20) [s,u,p] own", ord, 1, 2, true,  true);
    test("BinTree split n/3 [s,u]",            ord, 2, 2, false, false);
    test("BinTree split 6|8|12 [s,u]",         ord, 3, 2, false, false);
    test("BinTree split 0.35 [s,u]",           ord, 7, 2, false, false);
    test("BinTree abc midpoint [s,u]",         ord_abc, 0, 2, false, false);

    cout << "\n=== 2-LEVEL GROUP-SKIP + UNARY ===\n";
    test("2-Group {6, 20} [s,u]",              ord, 4, 0, false, false);
    test("2-Group {6, 20} [s,u,p] v<$",        ord, 4, 0, true,  false);
    test("3-Group {6, 8, 12} [s,u]",           ord, 6, 0, false, false);
    test("4-Group {6, 6, 6, 8} [s,u]",         ord, 5, 0, false, false);
    return 0;
}
