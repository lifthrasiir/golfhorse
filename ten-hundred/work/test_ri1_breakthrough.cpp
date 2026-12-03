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

// Exact integer prefix finder for B=142, R0=1, HEAD="/*" (digits 61, 56), TH=8e6 (or 4e6)
void check_ri1() {
    string ord = "oeiauyrlhntspgwcmdkfbvjxzq";
    int B = 142;
    int h0 = '/' + 14, h1 = '*' + 14; // 61, 56
    uint64_t hv = (uint64_t)h0 * B + h1; // 8718

    auto overlap = [&](uint64_t L, uint64_t R, int D) -> bool {
        if (D < 2) {
            uint64_t s = (D == 0) ? (uint64_t)B * B : (uint64_t)B;
            return (L + R) * s > hv && L * s < hv + 1;
        } else {
            uint64_t s = 1;
            for (int i = 2; i < D; i++) s *= B;
            return (L + R) > hv * s && L < (hv + 1) * s;
        }
    };

    // Test all 24 permutations of {1,2,3,5} x {m/7-.4, .6-m/7, m/7-.5, .5-m/7} x {TH=8e6 (2 RNs), TH=4e6 (1 RN at q2)}!
    array<int,4> base_p = {1,2,3,5};
    struct Fml { string name; double L[8]; };
    vector<Fml> fmls = {
        {"m/7-.4", {}}, {".6-m/7", {}}, {"m/7-.5", {}}, {".5-m/7", {}}
    };
    for (int i = 0; i < 8; i++) {
        fmls[0].L[i] = i / 7.0 - 0.4;
        fmls[1].L[i] = 0.6 - i / 7.0;
        fmls[2].L[i] = i / 7.0 - 0.5;
        fmls[3].L[i] = 0.5 - i / 7.0;
    }

    struct Result { double opt; string fname; array<int,4> perm; int th; vector<int> qs; };
    vector<Result> results;

    do {
        // Trace once for this perm with u starting as "1" and appending '2'/'3'!
        unordered_map<string, pair<double, double>> counts;
        counts.reserve(32768);
        int wmap[3][4][2][2]; memset(wmap, -1, sizeof(wmap));
        int nk = 0;
        vector<Row> rows; rows.reserve(22000);
        auto decide = [&](int K, const string& s, const string& u, int bit) {
            Row row; row.bit = bit; pair<double,double>* used[8];
            int idx = 0, kt = (K == 0 ? 0 : (K < 0 ? 1 : 2));
            string ks = to_string(K);
            for (int oi = 0; oi < 4; oi++) {
                int j = base_p[oi];
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0 ? s : u);
                    int vlen = (int)v.size();
                    bool v_lt_s = (vi == 1 && !s.empty());
                    bool not_vj = (j >= vlen);
                    string ckey = ks + (j >= vlen ? v : v.substr(vlen - j)) + to_string(j);
                    auto it = counts.find(ckey);
                    pair<double,double>* ptr = (it == counts.end()) ? &(counts[ckey] = {3.0, 1.0}) : &it->second;
                    int& wid = wmap[kt][oi][v_lt_s?1:0][not_vj?1:0];
                    if (wid < 0) wid = nk++;
                    row.wid[idx] = wid; row.st[idx] = -log(ptr->first / ptr->second);
                    used[idx] = ptr; idx++;
                }
            }
            for (int i = 0; i < 8; i++) { if (bit) used[i]->second += 6.0; else used[i]->first += 6.0; }
            rows.push_back(row);
        };
        function<void(const string&, const string&)> dfs = [&](const string& s, const string& u) {
            int l = -1;
            while (true) {
                ++l;
                int bit_l = (l == 0) ? (WSET.count(s) ? 1 : 0) : (PSET.count(s + ord[l - 1]) ? 1 : 0);
                decide(l, s, u, bit_l);
                if (!bit_l) continue;
                if (l > 0) dfs(s + ord[l - 1], u + (l < 7 ? '3' : '2'));
                int has_more = 0;
                for (int k = l; k < 26; k++) if (PSET.count(s + ord[k])) { has_more = 1; break; }
                decide((~l) >> 3, s, u, has_more);
                if (!has_more) break;
            }
        };
        dfs("", "1");

        // Newton fit once per perm
        vector<double> w(nk, 0.0), g(nk), H(nk * nk), step;
        for (int it = 0; it < 6; it++) {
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
            for (int k = 0; k < nk; k++) w[k] -= step[k];
        }

        for (const auto& fm : fmls) {
            auto calc_bits = [&](const vector<int>& q) {
                double tot = 0;
                for (const auto& r : rows) {
                    double dot = 0; for (int i = 0; i < 8; i++) dot += fm.L[q[r.wid[i]]] * r.st[i];
                    if (r.bit) tot += (dot > 20 ? 0.0 : (dot < -20 ? -dot : log1p(exp(-dot))));
                    else tot += (dot < -20 ? 0.0 : (dot > 20 ? dot : log1p(exp(dot))));
                }
                return tot / log(2.0);
            };
            vector<int> base_q(nk);
            for (int k = 0; k < nk; k++) {
                int bi = 0;
                for (int i = 1; i < 8; i++) if (fabs(fm.L[i] - w[k]) < fabs(fm.L[bi] - w[k])) bi = i;
                base_q[k] = bi;
            }
            // Find valid (q0, q1, q2, q3) for TH=4000000
            int TH = 4000000;
            auto rn = [&](uint64_t& R, uint64_t& L, int& D) { if ((int)R < TH) { R *= B; L *= B; D++; } };
            vector<int> qs;
            function<void(int, uint64_t, uint64_t, int)> dfsQ = [&](int idx, uint64_t R, uint64_t L, int D) {
                if (idx == 0) rn(R, L, D);
                else { rn(R, L, D); rn(R, L, D); }
                uint64_t nR = R >> 3; if (nR < 1) return;
                for (int q = 0; q < 8; q++) {
                    uint64_t nL = L + q * nR;
                    if (!overlap(nL, nR, D)) continue;
                    qs.push_back(q);
                    if (idx == 3) {
                        // Also check E0=0 overlap!
                        uint64_t R2 = nR, L2 = nL; int D2 = D;
                        rn(R2, L2, D2);
                        double sw = fm.L[qs[0]] + fm.L[qs[1]] + fm.L[qs[2]] + fm.L[qs[3]];
                        uint64_t y = (uint64_t)(R2 / (1.0 + pow(3.0, 2.0 * sw)));
                        if (y >= 1 && y < R2 && overlap(L2 + y, R2 - y, D2)) {
                            // Optimize remaining weights (k >= 4)!
                            vector<int> qv = base_q;
                            for (int i = 0; i < 4; i++) qv[i] = qs[i];
                            double bc = calc_bits(qv);
                            for (int pass = 0; pass < 3; pass++) {
                                bool imp = false;
                                for (int k = 4; k < nk; k++) {
                                    int oq = qv[k];
                                    for (int d : {-1, 1}) {
                                        int ni = oq + d; if (ni < 0 || ni >= 8) continue;
                                        qv[k] = ni; double c = calc_bits(qv);
                                        if (c < bc - 1e-9) { bc = c; oq = ni; imp = true; }
                                        else qv[k] = oq;
                                    }
                                }
                                if (!imp) break;
                            }
                            double opt_b = bc / log2(142.0);
                            if (opt_b < 1456.5) results.push_back({opt_b, fm.name, base_p, TH, qs});
                        }
                    } else dfsQ(idx + 1, nR, nL, D);
                    qs.pop_back();
                }
            };
            dfsQ(0, 1, 0, 0);
        }
    } while (next_permutation(base_p.begin(), base_p.end()));

    sort(results.begin(), results.end(), [](const Result& a, const Result& b){ return a.opt < b.opt; });
    printf("Top 15 R=i=1 (HEAD=\"/*\", -2B!) configs with u+(l<7|2):\n");
    for (int i = 0; i < min(15, (int)results.size()); i++) {
        auto& r = results[i];
        printf("  #%2d: %s [%d,%d,%d,%d] qs=[%d,%d,%d,%d] -> data=%.2f + side=18.88 - HEAD=2.00 = eff=%.2f (EST TOTAL=%.2f)\n",
               i+1, r.fname.c_str(), r.perm[0], r.perm[1], r.perm[2], r.perm[3],
               r.qs[0], r.qs[1], r.qs[2], r.qs[3], r.opt, r.opt + 18.88 - 2.0, 395 + r.opt + 18.88 - 2.0);
    }
}

int main() {
    load_words("../golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1/ten-hundred/ten-hundred.txt");
    check_ri1();
    return 0;
}
