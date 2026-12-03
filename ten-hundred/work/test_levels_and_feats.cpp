#include <bits/stdc++.h>
using namespace std;

struct Trie {
    int ch[6000][26];
    bool end[6000];
    int sz = 1;
    void add(const string& w, const int* ord) {
        int u = 0;
        for (char c : w) {
            int ci = ord[c - 'a'];
            if (!ch[u][ci]) ch[u][ci] = sz++;
            u = ch[u][ci];
        }
        end[u] = true;
    }
};

static const string ALPHA = "oeiauyrlhntspgwcmdkfbvjxzq";
static int ORD[26];
static Trie T;

struct Dec {
    int b, K, l;
    string s, u;
    int k_so_far, is_word;
};
vector<Dec> decs;

void gen_decs(int node, string s, string u) {
    int k = 0;
    int isw = T.end[node] ? 1 : 0;
    int has_any = 0;
    for (int i = 0; i < 26; i++) if (T.ch[node][i]) has_any = 1;
    decs.push_back({isw, 0, 0, s, u, k, isw});
    if (isw) {
        k++;
        decs.push_back({has_any, -1, 0, s, u, k, isw});
        if (!has_any) return;
    }
    for (int l = 1; l <= 26; l++) {
        int has = T.ch[node][l-1] ? 1 : 0;
        decs.push_back({has, l, l, s, u, k, isw});
        if (has) {
            gen_decs(T.ch[node][l-1], s + ALPHA[l-1], u + (l < 7 ? '1' : '0'));
            k++;
            int more = 0;
            for (int j = l; j < 26; j++) if (T.ch[node][j]) { more = 1; break; }
            decs.push_back({more, (~l)>>3, l, s, u, k, isw});
            if (!more) return;
        }
    }
}

string slice_end(const string& v, int j) {
    if ((int)v.size() <= j) return v;
    return v.substr(v.size() - j);
}

struct Model {
    int n_weights;
    vector<vector<pair<int, double>>> rows;
    vector<int> bits;
};

Model build_model(int feat_mode) {
    Model M;
    unordered_map<string, pair<int,int>> cnt;
    unordered_map<string, int> wid;
    cnt.reserve(65536);

    int js[4] = {3, 2, 1, 5};
    for (auto& d : decs) {
        vector<pair<int, double>> row;
        vector<pair<int,int>*> upd;
        int K = d.K;
        string ks = to_string(K);
        string k0 = (K == 0) ? "N" : (K > 0 ? "P" : "M");
        string a = d.s.empty() ? "" : d.s.substr(d.s.size()-1);

        auto add = [&](const string& ckey, const string& wkey) {
            auto it = cnt.find(ckey);
            if (it == cnt.end()) it = cnt.emplace(ckey, make_pair(3, 1)).first;
            auto wit = wid.find(wkey);
            if (wit == wid.end()) {
                int id = (int)wid.size();
                wit = wid.emplace(wkey, id).first;
            }
            double lq = log((double)it->second.first / it->second.second);
            row.push_back({wit->second, lq});
            upd.push_back(&it->second);
        };

        if (feat_mode == 0) {
            // Baseline: [3,2,1,5] x [s, u]
            for (int j : js) {
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0) ? d.s : d.u;
                    string ckey = ks + "|" + slice_end(v, j) + "|" + to_string(j);
                    int sh = ((int)v.size() <= j) ? 1 : 0;
                    string wkey = k0 + to_string(j) + to_string(vi) + to_string(sh);
                    add(ckey, wkey);
                }
            }
        } else if (feat_mode == 1) {
            // Baseline + k_so_far in ckey for u (e.g., (k>0) + u)
            for (int j : js) {
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0) ? d.s : d.u;
                    string ckey = ks + "|" + slice_end(v, j) + "|" + to_string(j) + (vi==1 && j==5 ? ("|" + to_string(d.k_so_far>0)) : "");
                    int sh = ((int)v.size() <= j) ? 1 : 0;
                    string wkey = k0 + to_string(j) + to_string(vi) + to_string(sh);
                    add(ckey, wkey);
                }
            }
        } else if (feat_mode == 2) {
            // Baseline + k_so_far in ALL M decisions (K<0): K becomes K + (k>1 ? 10 : 0)
            string ks2 = (K < 0) ? (ks + "|" + to_string(min(d.k_so_far, 2))) : ks;
            for (int j : js) {
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0) ? d.s : d.u;
                    string ckey = ks2 + "|" + slice_end(v, j) + "|" + to_string(j);
                    int sh = ((int)v.size() <= j) ? 1 : 0;
                    string wkey = k0 + to_string(j) + to_string(vi) + to_string(sh);
                    add(ckey, wkey);
                }
            }
        } else if (feat_mode == 3) {
            // Baseline + k>0 in ALL decisions (K + (k>0?100:0))
            string ks2 = ks + "|" + to_string(d.k_so_far > 0);
            for (int j : js) {
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0) ? d.s : d.u;
                    string ckey = ks2 + "|" + slice_end(v, j) + "|" + to_string(j);
                    int sh = ((int)v.size() <= j) ? 1 : 0;
                    string wkey = k0 + to_string(j) + to_string(vi) + to_string(sh);
                    add(ckey, wkey);
                }
            }
        } else if (feat_mode == 4) {
            // Baseline + is_word in K>0 and K<0
            string ks2 = (K != 0) ? (ks + "|" + to_string(d.is_word)) : ks;
            for (int j : js) {
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0) ? d.s : d.u;
                    string ckey = ks2 + "|" + slice_end(v, j) + "|" + to_string(j);
                    int sh = ((int)v.size() <= j) ? 1 : 0;
                    string wkey = k0 + to_string(j) + to_string(vi) + to_string(sh);
                    add(ckey, wkey);
                }
            }
        } else if (feat_mode == 5) {
            // [3,2,1,5] x [s, u] where for j=2, v=u uses u[-3]+a! (test baseline)
            for (int j : js) {
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0) ? d.s : d.u;
                    string sv = (vi == 1 && j == 2) ? (slice_end(d.u, 3) + a) : slice_end(v, j);
                    string ckey = ks + "|" + sv + "|" + to_string(j) + "|" + to_string(vi);
                    int sh = ((int)v.size() <= j) ? 1 : 0;
                    string wkey = k0 + to_string(j) + to_string(vi) + to_string(sh);
                    add(ckey, wkey);
                }
            }
        } else if (feat_mode == 6) {
            // What if v is [s, u] and we do v.slice(-j) + (j==3 ? a : "") for BOTH s and u?
            // Note: for s, s.slice(-j)+a is equivalent to s.slice(-j) since s ends in a!
            // So j==3 adds a to u[-3] ONLY, costing just +(j==3?a:'') or similar!
            for (int j : js) {
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0) ? d.s : d.u;
                    string sv = slice_end(v, j) + (j == 3 ? a : "");
                    string ckey = ks + "|" + sv + "|" + to_string(j);
                    int sh = ((int)v.size() <= j) ? 1 : 0;
                    string wkey = k0 + to_string(j) + to_string(vi) + to_string(sh);
                    add(ckey, wkey);
                }
            }
        } else if (feat_mode == 7) {
            // Same as mode 6 but j==2 adds a: v.slice(-j) + (j==2 ? a : "")
            for (int j : js) {
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0) ? d.s : d.u;
                    string sv = slice_end(v, j) + (j == 2 ? a : "");
                    string ckey = ks + "|" + sv + "|" + to_string(j);
                    int sh = ((int)v.size() <= j) ? 1 : 0;
                    string wkey = k0 + to_string(j) + to_string(vi) + to_string(sh);
                    add(ckey, wkey);
                }
            }
        } else if (feat_mode == 8) {
            // Same as mode 6 but j&2 (both j=2 and j=3!) adds a! Wait: j&2 is ONLY 3 chars!
            for (int j : js) {
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0) ? d.s : d.u;
                    string sv = slice_end(v, j) + ((j & 2) ? a : "");
                    string ckey = ks + "|" + sv + "|" + to_string(j);
                    int sh = ((int)v.size() <= j) ? 1 : 0;
                    string wkey = k0 + to_string(j) + to_string(vi) + to_string(sh);
                    add(ckey, wkey);
                }
            }
        } else if (feat_mode == 9) {
            // j%2 (j=1,3,5) adds a! Wait: for j=1, u[-1]+a is just a (same as s[-1]!)
            // For j=3, u[-3]+a! For j=5, u[-5]+a!
            for (int j : js) {
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0) ? d.s : d.u;
                    string sv = slice_end(v, j) + ((j % 2) ? a : "");
                    string ckey = ks + "|" + sv + "|" + to_string(j);
                    int sh = ((int)v.size() <= j) ? 1 : 0;
                    string wkey = k0 + to_string(j) + to_string(vi) + to_string(sh);
                    add(ckey, wkey);
                }
            }
        } else if (feat_mode == 10) {
            // j==5 adds a: u[-5]+a
            for (int j : js) {
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0) ? d.s : d.u;
                    string sv = slice_end(v, j) + (j == 5 ? a : "");
                    string ckey = ks + "|" + sv + "|" + to_string(j);
                    int sh = ((int)v.size() <= j) ? 1 : 0;
                    string wkey = k0 + to_string(j) + to_string(vi) + to_string(sh);
                    add(ckey, wkey);
                }
            }
        } else if (feat_mode == 11) {
            // [1,2,3,5] with v.slice(-j) + (j==3 ? s.slice(-1) : '') AND keep u[-3] by using [1,2,3,4,5]?
            // Wait: what about [3,2,1,5] where for j=2: u[-2]+s[-1], j=3: u[-3], j=5: u[-5]? (that's mode 7)
            // What about [3,2,1,4,5] with j==4 adding a? (5 orders = 10 features!)
            for (int j : {3, 2, 1, 4, 5}) {
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0) ? d.s : d.u;
                    string sv = slice_end(v, j) + (j == 4 ? a : "");
                    string ckey = ks + "|" + sv + "|" + to_string(j);
                    int sh = ((int)v.size() <= j) ? 1 : 0;
                    string wkey = k0 + to_string(j) + to_string(vi) + to_string(sh);
                    add(ckey, wkey);
                }
            }
        }

        M.rows.push_back(move(row));
        M.bits.push_back(d.b);
        for (auto* p : upd) {
            if (d.b) p->second += 6;
            else p->first += 6;
        }
    }
    M.n_weights = (int)wid.size();
    return M;
}

double eval_cost(const Model& M, const vector<double>& w) {
    double bits = 0;
    for (size_t i = 0; i < M.rows.size(); i++) {
        double dot = 0;
        for (auto& kv : M.rows[i]) dot += w[kv.first] * kv.second;
        // t = exp(dot), p = 1/(1+t) = 1/(1+exp(dot))
        double l = (M.bits[i] ? (dot > 0 ? dot + log1p(exp(-dot)) : log1p(exp(dot)))
                              : (dot < 0 ? -dot + log1p(exp(dot)) : log1p(exp(-dot))));
        bits += l;
    }
    return bits / log(142.0);
}

vector<double> fit_newton(const Model& M) {
    int W = M.n_weights;
    vector<double> w(W, 0.0);
    for (int it = 0; it < 15; it++) {
        vector<double> g(W, 0.0);
        vector<vector<double>> H(W, vector<double>(W, 0.0));
        for (int j = 0; j < W; j++) H[j][j] = 1e-3;
        for (size_t i = 0; i < M.rows.size(); i++) {
            double dot = 0;
            for (auto& kv : M.rows[i]) dot += w[kv.first] * kv.second;
            double p = 1.0 / (1.0 + exp(dot));
            double err = M.bits[i] - p;
            double pq = p * (1.0 - p);
            const auto& r = M.rows[i];
            for (size_t a = 0; a < r.size(); a++) {
                g[r[a].first] += err * r[a].second;
                for (size_t b = a; b < r.size(); b++) {
                    double v = pq * r[a].second * r[b].second;
                    H[r[a].first][r[b].first] += v;
                    if (a != b) H[r[b].first][r[a].first] += v;
                }
            }
        }
        // Solve H * dx = g via Gaussian elimination
        for (int i = 0; i < W; i++) {
            int piv = i;
            for (int j = i + 1; j < W; j++) if (fabs(H[j][i]) > fabs(H[piv][i])) piv = j;
            swap(H[i], H[piv]); swap(g[i], g[piv]);
            double d = H[i][i];
            for (int j = i; j < W; j++) H[i][j] /= d;
            g[i] /= d;
            for (int j = 0; j < W; j++) if (j != i) {
                double f = H[j][i];
                for (int k = i; k < W; k++) H[j][k] -= f * H[i][k];
                g[j] -= f * g[i];
            }
        }
        for (int j = 0; j < W; j++) w[j] -= g[j];
    }
    return w;
}

double fit_quant(const Model& M, const vector<double>& levels) {
    vector<double> w_cont = fit_newton(M);
    int W = M.n_weights;
    vector<double> w(W);
    for (int j = 0; j < W; j++) {
        double best = levels[0], bd = 1e9;
        for (double lv : levels) if (fabs(lv - w_cont[j]) < bd) { bd = fabs(lv - w_cont[j]); best = lv; }
        w[j] = best;
    }
    // 3 passes of coordinate descent
    int N = M.rows.size();
    vector<double> dots(N, 0.0);
    for (int i = 0; i < N; i++)
        for (auto& kv : M.rows[i]) dots[i] += w[kv.first] * kv.second;
    vector<vector<pair<int, double>>> occ(W);
    for (int i = 0; i < N; i++)
        for (auto& kv : M.rows[i]) occ[kv.first].push_back({i, kv.second});

    for (int pass = 0; pass < 4; pass++) {
        bool changed = false;
        for (int j = 0; j < W; j++) {
            double old_w = w[j], best_w = old_w, best_c = 1e18;
            for (double lv : levels) {
                double dw = lv - old_w;
                double c = 0;
                for (auto& iv : occ[j]) {
                    double dot = dots[iv.first] + dw * iv.second;
                    c += (M.bits[iv.first] ? (dot > 0 ? dot + log1p(exp(-dot)) : log1p(exp(dot)))
                                           : (dot < 0 ? -dot + log1p(exp(dot)) : log1p(exp(-dot))));
                }
                if (c < best_c) { best_c = c; best_w = lv; }
            }
            if (best_w != old_w) {
                double dw = best_w - old_w;
                for (auto& iv : occ[j]) dots[iv.first] += dw * iv.second;
                w[j] = best_w;
                changed = true;
            }
        }
        if (!changed) break;
    }
    return eval_cost(M, w);
}

int main() {
    string repo = "/working_dir/c_7154b2c5e39c6fad/artifacts/file_generation/ttl=63d/intermediate/golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1";
    ifstream f(repo + "/ten-hundred/ten-hundred.txt");
    for (int i = 0; i < 26; i++) ORD[ALPHA[i] - 'a'] = i;
    string w;
    while (f >> w) T.add(w, ORD);
    gen_decs(0, "", "1");

    cout << "=== 1. Level count & formula sweep on Baseline (45 weights) ===\n";
    Model M0 = build_model(0);
    double c_cont = eval_cost(M0, fit_newton(M0));
    printf("Continuous optimal: %.3f B (side=0)\n", c_cont);
    for (int nlev : {5, 6, 7, 8, 9}) {
        double side = M0.n_weights * log(nlev) / log(142.0);
        double best_tot = 1e9;
        string best_desc;
        for (int denom = nlev - 2; denom <= nlev + 2; denom++) {
            if (denom <= 0) continue;
            for (int hi10 = 4; hi10 <= 8; hi10++) {
                double hi = hi10 * 0.1;
                vector<double> levs;
                for (int m = 0; m < nlev; m++) levs.push_back(hi - (double)m / denom);
                double q = fit_quant(M0, levs);
                if (q + side < best_tot) {
                    best_tot = q + side;
                    char buf[64];
                    sprintf(buf, "%.1f - m/%d (data=%.3f, side=%.3f)", hi, denom, q, side);
                    best_desc = buf;
                }
            }
        }
        printf("  nlev=%d: best data+side = %.3f B  [%s]\n", nlev, best_tot, best_desc.c_str());
    }

    cout << "\n=== 2. Feature experiments (8-level .6-m/7 AND continuous) ===\n";
    vector<double> lev8;
    for (int m = 0; m < 8; m++) lev8.push_back(0.6 - m / 7.0);
    const char* names[] = {
        "0: Baseline [3,2,1,5]x[s,u]",
        "1: u[-5] + (k>0)",
        "2: M + min(k,2)",
        "3: ALL + (k>0)",
        "4: L&M + is_word",
        "5: replace u[-2] with u[-3]+a",
        "6: j==3 adds a (u[-3]+a)",
        "7: j==2 adds a (u[-2]+a)",
        "8: j&2 adds a (u[-2]+a, u[-3]+a)",
        "9: j%2 adds a (u[-1,3,5]+a)",
        "10: j==5 adds a (u[-5]+a)",
        "11: [3,2,1,4,5] with j==4 adds a"
    };
    for (int fm = 0; fm <= 11; fm++) {
        Model M = build_model(fm);
        double cc = eval_cost(M, fit_newton(M));
        double cq = fit_quant(M, lev8);
        double side = M.n_weights * log(8.0) / log(142.0);
        printf("  %-34s W=%2d cont=%.3f quant=%.3f side=%.3f tot=%.3f\n",
               names[fm], M.n_weights, cc, cq, side, cq + side);
    }
}
