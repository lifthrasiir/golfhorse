#include <bits/stdc++.h>
using namespace std;

// Exact JS-faithful trace builder (matching enc142_fused.cpp!)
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

struct Model {
    int n_weights;
    vector<vector<pair<int, double>>> rows;
    vector<int> bits;
};

Model build_exact(int u_mode, double p0, double p1, double inc) {
    Model M;
    unordered_map<string, pair<double,double>> cnt;
    unordered_map<string, int> wid;
    cnt.reserve(65536);
    int js[4] = {3, 2, 1, 5};

    function<void(int, string, string)> dfs = [&](int node, string s, string u) {
        auto decide = [&](int K, int b) {
            vector<pair<int, double>> row;
            vector<pair<double,double>*> upd;
            string ks = to_string(K);
            string k0 = (K == 0) ? "NaN" : (K > 0 ? "Inf" : "-Inf");
            for (int j : js) {
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0) ? s : u;
                    string sl = ((int)v.size() <= j) ? v : v.substr(v.size() - j);
                    string ckey = ks + sl + to_string(j);
                    auto it = cnt.find(ckey);
                    if (it == cnt.end()) it = cnt.emplace(ckey, make_pair(p0, p1)).first;
                    bool v_lt_s = (vi == 1) && (u < s);
                    bool not_vj = ((int)v.size() <= j);
                    string wkey = k0 + "," + to_string(j) + "," + to_string(v_lt_s) + "," + to_string(not_vj);
                    auto wit = wid.find(wkey);
                    if (wit == wid.end()) {
                        int id = (int)wid.size();
                        wit = wid.emplace(wkey, id).first;
                    }
                    double lq = log(it->second.first / it->second.second);
                    row.push_back({wit->second, lq});
                    upd.push_back(&it->second);
                }
            }
            M.rows.push_back(move(row));
            M.bits.push_back(b);
            for (auto* p : upd) {
                if (b) p->second += inc;
                else p->first += inc;
            }
        };

        int isw = T.end[node] ? 1 : 0;
        int has_any = 0;
        for (int i = 0; i < 26; i++) if (T.ch[node][i]) has_any = 1;
        decide(0, isw);
        if (isw) {
            decide(-1, has_any);
            if (!has_any) return;
        }
        for (int l = 1; l <= 26; l++) {
            int has = T.ch[node][l-1] ? 1 : 0;
            decide(l, has);
            if (has) {
                string nu = u;
                if (u_mode == 0) nu += (l < 7 ? '1' : '0');
                else if (u_mode == 1) nu += to_string(l >> 3);
                else if (u_mode == 2) nu += to_string(l >> 4);
                else if (u_mode == 3) nu += to_string(l % 2);
                else if (u_mode == 4) nu += to_string(l % 3);
                else if (u_mode == 5) nu += to_string(l >> 2);
                dfs(T.ch[node][l-1], s + ALPHA[l-1], nu);
                int more = 0;
                for (int j = l; j < 26; j++) if (T.ch[node][j]) { more = 1; break; }
                decide((~l) >> 3, more);
                if (!more) return;
            }
        }
    };
    dfs(0, "", "2");
    M.n_weights = (int)wid.size();
    return M;
}

double eval_cost(const Model& M, const vector<double>& w) {
    double bits = 0;
    for (size_t i = 0; i < M.rows.size(); i++) {
        double dot = 0;
        for (auto& kv : M.rows[i]) dot += w[kv.first] * kv.second;
        bits += (M.bits[i] ? (dot > 0 ? dot + log1p(exp(-dot)) : log1p(exp(dot)))
                           : (dot < 0 ? -dot + log1p(exp(dot)) : log1p(exp(-dot))));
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

double fit_quant(const Model& M) {
    vector<double> levels;
    for (int m = 0; m < 8; m++) levels.push_back(0.6 - m / 7.0);
    vector<double> w_cont = fit_newton(M);
    int W = M.n_weights;
    vector<double> w(W);
    for (int j = 0; j < W; j++) {
        double best = levels[0], bd = 1e9;
        for (double lv : levels) if (fabs(lv - w_cont[j]) < bd) { bd = fabs(lv - w_cont[j]); best = lv; }
        w[j] = best;
    }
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
                double dw = lv - old_w, c = 0;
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

    const char* unames[] = {"0: u+ +(l<7) [0B]", "1: u+(l>>3) [-1B]", "2: u+(l>>4) [-1B]", "3: u+l%2 [-3B]", "4: u+l%3 [-3B]", "5: u+(l>>2) [-1B]"};
    int dcode[] = {0, -1, -1, -3, -3, -1};
    for (int um = 0; um < 6; um++) {
        Model M = build_exact(um, 3, 1, 6);
        double cc = eval_cost(M, fit_newton(M));
        double cq = fit_quant(M);
        double side = M.n_weights * log(8.0) / log(142.0);
        printf("  %-20s W=%2d cont=%.3f quant=%.3f side=%.3f net(code+eff)=%.3f\n",
               unames[um], M.n_weights, cc, cq, side, 394 + dcode[um] + cq + side - 1.0);
    }

    cout << "\n=== Priors [a, b], inc (same-length or shorter) ===\n";
    vector<tuple<string,double,double,double,int>> priors = {
        {"[3,1],+=6 (base)", 3, 1, 6, 0},
        {"[1,.1],++ (0B)", 1, 0.1, 1, 0},
        {"[1,.2],++ (0B)", 1, 0.2, 1, 0},
        {"[1,.3],++ (0B)", 1, 0.3, 1, 0},
        {"[1,.4],++ (0B)", 1, 0.4, 1, 0},
        {"[1,.5],++ (0B)", 1, 0.5, 1, 0},
        {"[.5,.2],++ (+1B)", 0.5, 0.2, 1, 1},
        {"[.5,.1],++ (+1B)", 0.5, 0.1, 1, 1},
        {"[.6,.2],++ (+1B)", 0.6, 0.2, 1, 1},
        {"[.4,.1],++ (+1B)", 0.4, 0.1, 1, 1},
        {"[1,1],++ (-1B)", 1, 1, 1, -1},
        {"[2,1],++ (-1B)", 2, 1, 1, -1},
        {"[3,1],++ (-1B)", 3, 1, 1, -1},
        {"[4,1],++ (-1B)", 4, 1, 1, -1},
        {"[5,1],++ (-1B)", 5, 1, 1, -1},
        {"[3,1],+=10 (+1B)", 3, 1, 10, 1},
        {"[4,1],+=8 (0B)", 4, 1, 8, 0},
        {"[4,1],+=9 (0B)", 4, 1, 9, 0},
        {"[5,2],+=9 (0B)", 5, 2, 9, 0},
        {"[5,2],+=8 (0B)", 5, 2, 8, 0},
    };
    for (auto& [nm, p0, p1, inc, dc] : priors) {
        Model M = build_exact(0, p0, p1, inc);
        double cc = eval_cost(M, fit_newton(M));
        double cq = fit_quant(M);
        double side = M.n_weights * log(8.0) / log(142.0);
        printf("  %-18s W=%2d cont=%.3f quant=%.3f net(code+eff)=%.3f\n",
               nm.c_str(), M.n_weights, cc, cq, 394 + dc + cq + side - 1.0);
    }
}
