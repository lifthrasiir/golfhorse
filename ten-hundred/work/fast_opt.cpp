#include <bits/stdc++.h>
using namespace std;

vector<string> WORDS;
unordered_set<string> WSET, PSET;
void load_words(const string& path) {
    ifstream fin(path); string w;
    while (fin >> w) {
        WORDS.push_back(w); WSET.insert(w);
        for (size_t i = 0; i <= w.size(); i++) PSET.insert(w.substr(0, i));
    }
}

// Fast Cholesky solver for SPD matrix A (n x n) + ridge
bool solve_spd(int n, vector<double>& A, vector<double>& b, vector<double>& x) {
    vector<double> L(n * n, 0.0);
    for (int i = 0; i < n; i++) {
        for (int j = 0; j <= i; j++) {
            double s = A[i * n + j];
            for (int k = 0; k < j; k++) s -= L[i * n + k] * L[j * n + k];
            if (i == j) {
                if (s <= 1e-12) return false;
                L[i * n + j] = sqrt(s);
            } else {
                L[i * n + j] = s / L[j * n + j];
            }
        }
    }
    vector<double> y(n);
    for (int i = 0; i < n; i++) {
        double s = b[i];
        for (int k = 0; k < i; k++) s -= L[i * n + k] * y[k];
        y[i] = s / L[i * n + i];
    }
    x.assign(n, 0.0);
    for (int i = n - 1; i >= 0; i--) {
        double s = y[i];
        for (int k = i + 1; k < n; k++) s -= L[k * n + i] * x[k];
        x[i] = s / L[i * n + i];
    }
    return true;
}

struct Row { int wid[8]; double st[8]; uint8_t bit; };

struct FastModel {
    int orders[4] = {1, 2, 3, 5};
    double p0 = 3.0, p1 = 1.0, inc = 6.0;
    int vthresh = 7;
    int mshift = 3;
    double lev_div = 7.0, lev_off = -0.4;

    vector<Row> rows;
    int nk = 0;

    void trace(const string& ord) {
        // Fast string-keyed count map
        unordered_map<string, pair<double, double>> counts;
        counts.reserve(32768);
        int wmap[3][6][2][2];
        memset(wmap, -1, sizeof(wmap));
        nk = 0;
        rows.clear();
        rows.reserve(22000);

        auto decide = [&](int K, const string& s, const string& u, int bit) {
            Row row; row.bit = bit;
            pair<double,double>* used[8];
            int idx = 0;
            int kt = (K == 0 ? 0 : (K < 0 ? 1 : 2));
            string ks = to_string(K);
            for (int oi = 0; oi < 4; oi++) {
                int j = orders[oi];
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0 ? s : u);
                    int vlen = (int)v.size();
                    bool v_lt_s = (vi == 1 && !s.empty());
                    bool not_vj = (j >= vlen);
                    string ckey;
                    ckey.reserve(ks.size() + j + 2);
                    ckey += ks;
                    if (j >= vlen) ckey += v;
                    else ckey.append(v, vlen - j, j);
                    ckey += char('0' + j);

                    auto it = counts.find(ckey);
                    pair<double,double>* ptr;
                    if (it == counts.end()) ptr = &(counts[ckey] = {p0, p1});
                    else ptr = &it->second;

                    int& wid = wmap[kt][oi][v_lt_s?1:0][not_vj?1:0];
                    if (wid < 0) wid = nk++;
                    row.wid[idx] = wid;
                    row.st[idx] = -log(ptr->first / ptr->second);
                    used[idx] = ptr;
                    idx++;
                }
            }
            for (int i = 0; i < 8; i++) {
                if (bit) used[i]->second += inc;
                else used[i]->first += inc;
            }
            rows.push_back(row);
        };

        function<void(const string&, const string&)> dfs = [&](const string& s, const string& u) {
            int l = -1;
            while (true) {
                ++l;
                int bit_l = (l == 0) ? (WSET.count(s) ? 1 : 0) : (PSET.count(s + ord[l - 1]) ? 1 : 0);
                decide(l, s, u, bit_l);
                if (!bit_l) continue;
                if (l > 0) dfs(s + ord[l - 1], u + (l < vthresh ? '1' : '0'));
                int has_more = 0;
                for (int k = l; k < 26; k++) if (PSET.count(s + ord[k])) { has_more = 1; break; }
                decide((~l) >> mshift, s, u, has_more);
                if (!has_more) break;
            }
        };
        dfs("", "3");
    }

    double calc_bits(const vector<double>& w) const {
        double tot = 0;
        for (const auto& r : rows) {
            double dot = 0;
            for (int i = 0; i < 8; i++) dot += w[r.wid[i]] * r.st[i];
            if (r.bit) tot += (dot > 20 ? 0.0 : (dot < -20 ? -dot : log1p(exp(-dot))));
            else tot += (dot < -20 ? 0.0 : (dot > 20 ? dot : log1p(exp(dot))));
        }
        return tot / log(2.0);
    }

    // Exact Newton-Raphson (IRLS) in 6 iterations (~5ms!) + quantized CD
    pair<double, double> fit_newton(bool do_quant = true, bool do_pair = false) {
        vector<double> w(nk, 0.0), g(nk), H(nk * nk), step;
        for (int it = 0; it < 7; it++) {
            fill(g.begin(), g.end(), 0.0);
            fill(H.begin(), H.end(), 0.0);
            for (int k = 0; k < nk; k++) H[k * nk + k] = 1e-3;
            for (const auto& r : rows) {
                double dot = 0;
                for (int i = 0; i < 8; i++) dot += w[r.wid[i]] * r.st[i];
                double p = 1.0 / (1.0 + exp(-dot));
                double d = p - r.bit;
                double ww = p * (1.0 - p);
                for (int i = 0; i < 8; i++) {
                    int wi = r.wid[i];
                    double si = r.st[i];
                    g[wi] += d * si;
                    double wsi = ww * si;
                    for (int j = i; j < 8; j++) {
                        int wj = r.wid[j];
                        double val = wsi * r.st[j];
                        if (wi == wj) H[wi * nk + wi] += val;
                        else { H[wi * nk + wj] += val; H[wj * nk + wi] += val; }
                    }
                }
            }
            if (!solve_spd(nk, H, g, step)) break;
            double maxs = 0;
            for (int k = 0; k < nk; k++) { w[k] -= step[k]; maxs = max(maxs, fabs(step[k])); }
            if (maxs < 1e-4) break;
        }
        double lg142 = log2(142.0);
        double cont = calc_bits(w) / lg142;
        if (!do_quant) return {cont, cont + (nk * 3.0) / lg142};

        double L[8]; for (int i = 0; i < 8; i++) L[i] = i / lev_div + lev_off;
        vector<int> q(nk); vector<double> wq(nk);
        for (int k = 0; k < nk; k++) {
            int bi = 0;
            for (int i = 1; i < 8; i++) if (fabs(L[i] - w[k]) < fabs(L[bi] - w[k])) bi = i;
            q[k] = bi; wq[k] = L[bi];
        }
        double best = calc_bits(wq);
        for (int pass = 0; pass < 4; pass++) {
            bool imp = false;
            for (int k = 0; k < nk; k++) {
                int oq = q[k];
                for (int d : {-2,-1,1,2}) {
                    int ni = oq + d; if (ni < 0 || ni >= 8) continue;
                    wq[k] = L[ni]; double c = calc_bits(wq);
                    if (c < best - 1e-9) { best = c; q[k] = ni; oq = ni; imp = true; }
                    else wq[k] = L[oq];
                }
            }
            if (!imp) break;
        }
        if (do_pair) {
            for (int pass = 0; pass < 2; pass++) {
                bool imp = false;
                for (int a = 0; a < nk; a++) for (int b = a + 1; b < nk; b++) {
                    for (int da : {-1, 1}) for (int db : {-1, 1}) {
                        int xa = q[a] + da, xb = q[b] + db;
                        if (xa < 0 || xa >= 8 || xb < 0 || xb >= 8) continue;
                        wq[a] = L[xa]; wq[b] = L[xb];
                        double c = calc_bits(wq);
                        if (c < best - 1e-9) { best = c; q[a] = xa; q[b] = xb; imp = true; }
                        else { wq[a] = L[q[a]]; wq[b] = L[q[b]]; }
                    }
                }
                if (!imp) break;
            }
        }
        return {cont, best / lg142 + (nk * 3.0) / lg142};
    }
};

int main() {
    load_words("../golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1/ten-hundred/ten-hundred.txt");
    string start_ord = "oeiauyrlhntspgwcmdkfbvzxjq";

    auto t0 = chrono::steady_clock::now();
    FastModel fm;
    fm.trace(start_ord);
    auto [c0, q0] = fm.fit_newton(true, true);
    auto t1 = chrono::steady_clock::now();
    printf("Newton speed check: cont=%.2f quant+side=%.2f (time=%ldms)\n",
           c0, q0, chrono::duration_cast<chrono::milliseconds>(t1-t0).count());

    // 1. Fine sweep of level formula (lev_div, lev_off) and (p0, p1, inc)
    printf("\n=== FINE LEVEL & PRIOR SWEEP ===\n");
    double best_q = q0;
    for (double p0 : {2.0, 2.5, 3.0, 3.5, 4.0}) {
        for (double inc : {5.0, 6.0, 7.0, 8.0}) {
            FastModel m; m.p0 = p0; m.p1 = 1.0; m.inc = inc;
            m.trace(start_ord);
            auto [cc, qq] = m.fit_newton(true, false);
            if (qq < q0 + 0.5) printf("  p=[%.1f,1] inc=%.0f -> cont=%.2f tot142=%.2f\n", p0, inc, cc, qq);
        }
    }
    for (double ld : {5.0, 6.0, 7.0, 8.0, 9.0}) {
        for (double lo : {-0.3, -0.35, -0.4, -0.45, -0.5, -0.55}) {
            bool has_zero = false;
            for (int i = 0; i < 8; i++) if (fabs(i/ld + lo) < 1e-6) has_zero = true;
            if (has_zero) continue;
            FastModel m; m.lev_div = ld; m.lev_off = lo;
            m.trace(start_ord);
            auto [cc, qq] = m.fit_newton(true, false);
            if (qq < q0 + 0.3) printf("  m/%.0f%+.2f -> tot142=%.2f\n", ld, lo, qq);
        }
    }

    // 2. Simulated Annealing on alphabet order with EXACT Newton refit every step!
    printf("\n=== SIMULATED ANNEALING ON ALPHABET (EXACT NEWTON) ===\n");
    mt19937 rng(42);
    for (int vt : {7, 6, 8}) {
        string cur = start_ord, best_ord = start_ord;
        FastModel m; m.vthresh = vt;
        m.trace(cur);
        double cur_s = m.fit_newton(false).second; // optimize continuous first (smoother!), check quant at end
        double best_s = cur_s;
        printf("SA start vt=%d: cont+side=%.2f\n", vt, best_s);
        int NSTEPS = 600;
        for (int step = 0; step < NSTEPS; step++) {
            double T = 1.5 * pow(0.02, (double)step / NSTEPS);
            string nxt = cur;
            int mv = rng() % 3;
            if (mv == 0) { // swap two
                int i = rng() % 26, j = rng() % 26;
                if (i == j) continue;
                swap(nxt[i], nxt[j]);
            } else if (mv == 1) { // move one
                int i = rng() % 26, j = rng() % 26;
                if (i == j) continue;
                char ch = nxt[i]; nxt.erase(i, 1); nxt.insert(j, 1, ch);
            } else { // reverse small segment
                int i = rng() % 25, len = 2 + rng() % 4;
                int j = min(26, i + len);
                reverse(nxt.begin() + i, nxt.begin() + j);
            }
            m.trace(nxt);
            double ns = m.fit_newton(false).second;
            double delta = ns - cur_s;
            if (delta < 0 || uniform_real_distribution<>(0,1)(rng) < exp(-delta / T)) {
                cur = nxt; cur_s = ns;
                if (cur_s < best_s - 1e-4) {
                    best_s = cur_s; best_ord = cur;
                    auto [cc, qq] = m.fit_newton(true, false);
                    printf("  vt=%d step=%3d NEW BEST: %s cont+side=%.2f quant+side=%.2f\n",
                           vt, step, best_ord.c_str(), best_s, qq);
                    fflush(stdout);
                }
            }
        }
        m.trace(best_ord);
        auto [cc, qq] = m.fit_newton(true, true);
        printf("SA DONE vt=%d: %s cont=%.2f quant+side=%.2f (EST total=%.2f)\n",
               vt, best_ord.c_str(), cc, qq, 395 + qq);
    }
    return 0;
}
