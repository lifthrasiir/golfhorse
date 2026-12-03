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

struct Row { int wid[8]; double st[8]; uint8_t bit; };

pair<double,double> eval_p(const string& ord, double p0, double p1, double inc, int m_off = 1, double loff = -0.4, double ldiv = 7.0) {
    const int orders[4] = {1, 2, 3, 5};
    unordered_map<string, pair<double, double>> counts;
    counts.reserve(32768);
    int wmap[3][4][2][2];
    memset(wmap, -1, sizeof(wmap));
    int nk = 0;
    vector<Row> rows; rows.reserve(22000);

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
                string ckey = ks + (j >= vlen ? v : v.substr(vlen - j)) + to_string(j);
                auto it = counts.find(ckey);
                pair<double,double>* ptr = (it == counts.end()) ? &(counts[ckey] = {p0, p1}) : &it->second;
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
            if (l > 0) dfs(s + ord[l - 1], u + (l < 7 ? '1' : '0'));
            int has_more = 0;
            for (int k = l; k < 26; k++) if (PSET.count(s + ord[k])) { has_more = 1; break; }
            int mk = -(l + m_off) >> 3;
            if (mk == 0) mk = -1;
            decide(mk, s, u, has_more);
            if (!has_more) break;
        }
    };
    dfs("", "2");

    auto calc_bits = [&](const vector<double>& w) {
        double tot = 0;
        for (const auto& r : rows) {
            double dot = 0; for (int i = 0; i < 8; i++) dot += w[r.wid[i]] * r.st[i];
            if (r.bit) tot += (dot > 20 ? 0.0 : (dot < -20 ? -dot : log1p(exp(-dot))));
            else tot += (dot < -20 ? 0.0 : (dot > 20 ? dot : log1p(exp(dot))));
        }
        return tot / log(2.0);
    };

    vector<double> w(nk, 0.0), g(nk), H(nk * nk), step;
    for (int it = 0; it < 7; it++) {
        fill(g.begin(), g.end(), 0.0); fill(H.begin(), H.end(), 0.0);
        for (int k = 0; k < nk; k++) H[k * nk + k] = 1e-3;
        for (const auto& r : rows) {
            double dot = 0; for (int i = 0; i < 8; i++) dot += w[r.wid[i]] * r.st[i];
            double p = 1.0 / (1.0 + exp(-dot)), d = p - r.bit, ww = p * (1.0 - p);
            for (int i = 0; i < 8; i++) {
                int wi = r.wid[i]; double si = r.st[i], wsi = ww * si;
                g[wi] += d * si;
                for (int j = i; j < 8; j++) {
                    int wj = r.wid[j]; double val = wsi * r.st[j];
                    if (wi == wj) H[wi * nk + wi] += val;
                    else { H[wi * nk + wj] += val; H[wj * nk + wi] += val; }
                }
            }
        }
        if (!solve_spd(nk, H, g, step)) break;
        double maxs = 0; for (int k = 0; k < nk; k++) { w[k] -= step[k]; maxs = max(maxs, fabs(step[k])); }
        if (maxs < 1e-3) break;
    }

    double L[8]; for (int i = 0; i < 8; i++) L[i] = i / ldiv + loff;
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
    double lg142 = log2(142.0);
    return {calc_bits(w) / lg142, best / lg142 + (nk * 3.0) / lg142};
}

int main() {
    load_words("../golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1/ten-hundred/ten-hundred.txt");
    string ord = "oeiauyrlhntspgwcmdkfbvzxjq";

    printf("=== SINGLE-DIGIT (p0, p1, inc) SWEEP ===\n");
    vector<tuple<double,double,int,int,int>> res;
    for (int p0 = 2; p0 <= 9; p0++) {
        for (int p1 = 1; p1 <= min(4, p0 - 1); p1++) {
            if (__gcd(p0, p1) > 1 && p0 > 4) continue;
            for (int inc = 3; inc <= 9; inc++) {
                double ratio = (double)p0 / p1;
                if (ratio < 1.8 || ratio > 5.0) continue;
                double sc = (double)inc / p1;
                if (sc < 3.0 || sc > 9.0) continue;
                auto [c, q] = eval_p(ord, p0, p1, inc);
                res.push_back({q, c, p0, p1, inc});
            }
        }
    }
    sort(res.begin(), res.end());
    for (int i = 0; i < min(12, (int)res.size()); i++) {
        auto [q, c, p0, p1, inc] = res[i];
        printf("  [%d,%d] +=%d -> cont=%.2f quant+side=%.2f\n", p0, p1, inc, c, q);
    }

    printf("\n=== M-KEY OFFSET -(l+k)>>3 ===\n");
    for (int k = 1; k <= 7; k++) {
        auto [c, q] = eval_p(ord, 3, 1, 6, k);
        printf("  -(l+%d)>>3 -> cont=%.2f quant+side=%.2f\n", k, c, q);
    }
    return 0;
}
