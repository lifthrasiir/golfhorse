#include <bits/stdc++.h>
using namespace std;

vector<string> WORDS;

struct Trie {
    int ch[6000][26];
    bool end[6000];
    int sz;
    void init(const string& alpha) {
        int ord[26];
        for (int i = 0; i < 26; i++) ord[alpha[i] - 'a'] = i;
        memset(ch, 0, sizeof(ch));
        memset(end, 0, sizeof(end));
        sz = 1;
        for (const auto& w : WORDS) {
            int u = 0;
            for (char c : w) {
                int ci = ord[c - 'a'];
                if (!ch[u][ci]) ch[u][ci] = sz++;
                u = ch[u][ci];
            }
            end[u] = true;
        }
    }
};

static Trie T;

double eval_alpha(const string& alpha, int vcut, bool quant = false) {
    T.init(alpha);
    unordered_map<string, pair<int,int>> cnt;
    unordered_map<string, int> wid;
    cnt.reserve(32768);
    vector<vector<pair<int, double>>> rows;
    vector<int> bits;
    rows.reserve(22000);
    bits.reserve(22000);
    int js[4] = {3, 1, 2, 5};

    function<void(int, string, string)> dfs = [&](int node, string s, string u) {
        auto decide = [&](int K, int b) {
            vector<pair<int, double>> row;
            row.reserve(8);
            pair<int,int>* upd[8];
            int ui = 0;
            string ks = to_string(K);
            string k0 = (K == 0) ? "N" : (K > 0 ? "P" : "M");
            for (int j : js) {
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0) ? s : u;
                    string sl = ((int)v.size() <= j) ? v : v.substr(v.size() - j);
                    string ckey = ks + sl + to_string(j);
                    auto it = cnt.find(ckey);
                    if (it == cnt.end()) it = cnt.emplace(ckey, make_pair(3, 1)).first;
                    bool v_lt_s = (vi == 1) && (u < s);
                    bool not_vj = ((int)v.size() <= j);
                    string wkey = k0 + to_string(j) + to_string(v_lt_s) + to_string(not_vj);
                    auto wit = wid.find(wkey);
                    if (wit == wid.end()) {
                        int id = (int)wid.size();
                        wit = wid.emplace(wkey, id).first;
                    }
                    double lq = log((double)it->second.first / it->second.second);
                    row.push_back({wit->second, lq});
                    upd[ui++] = &it->second;
                }
            }
            rows.push_back(move(row));
            bits.push_back(b);
            for (int i = 0; i < 8; i++) {
                if (b) upd[i]->second += 6;
                else upd[i]->first += 6;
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
                dfs(T.ch[node][l-1], s + alpha[l-1], u + (l < vcut ? '1' : '0'));
                int more = 0;
                for (int j = l; j < 26; j++) if (T.ch[node][j]) { more = 1; break; }
                decide((~l) >> 3, more);
                if (!more) return;
            }
        }
    };
    dfs(0, "", "2");
    int W = wid.size();
    vector<double> w(W, 0.0);
    for (int it = 0; it < 12; it++) {
        vector<double> g(W, 0.0);
        vector<vector<double>> H(W, vector<double>(W, 0.0));
        for (int j = 0; j < W; j++) H[j][j] = 1e-3;
        for (size_t i = 0; i < rows.size(); i++) {
            double dot = 0;
            for (auto& kv : rows[i]) dot += w[kv.first] * kv.second;
            double p = 1.0 / (1.0 + exp(dot));
            double err = bits[i] - p;
            double pq = p * (1.0 - p);
            const auto& r = rows[i];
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
    if (!quant) {
        double cost = 0;
        for (size_t i = 0; i < rows.size(); i++) {
            double dot = 0;
            for (auto& kv : rows[i]) dot += w[kv.first] * kv.second;
            cost += (bits[i] ? (dot > 0 ? dot + log1p(exp(-dot)) : log1p(exp(dot)))
                             : (dot < 0 ? -dot + log1p(exp(dot)) : log1p(exp(-dot))));
        }
        return cost / log(142.0);
    }
    // Quantized .6 - m/7 with locked (1,4,6)
    double levs[8];
    for (int m = 0; m < 8; m++) levs[m] = 0.6 - m / 7.0;
    for (int j = 0; j < W; j++) {
        double best = levs[0], bd = 1e9;
        for (double lv : levs) if (fabs(lv - w[j]) < bd) { bd = fabs(lv - w[j]); best = lv; }
        w[j] = best;
    }
    w[0] = levs[1]; w[1] = levs[4]; w[2] = levs[6];
    int N = rows.size();
    vector<double> dots(N, 0.0);
    for (int i = 0; i < N; i++) for (auto& kv : rows[i]) dots[i] += w[kv.first] * kv.second;
    vector<vector<pair<int, double>>> occ(W);
    for (int i = 0; i < N; i++) for (auto& kv : rows[i]) occ[kv.first].push_back({i, kv.second});
    for (int pass = 0; pass < 4; pass++) {
        bool ch = false;
        for (int j = 3; j < W; j++) {
            double ow = w[j], bw = ow, bc = 1e18;
            for (double lv : levs) {
                double dw = lv - ow, c = 0;
                for (auto& iv : occ[j]) {
                    double dot = dots[iv.first] + dw * iv.second;
                    c += (bits[iv.first] ? (dot > 0 ? dot + log1p(exp(-dot)) : log1p(exp(dot)))
                                         : (dot < 0 ? -dot + log1p(exp(dot)) : log1p(exp(-dot))));
                }
                if (c < bc) { bc = c; bw = lv; }
            }
            if (bw != ow) {
                double dw = bw - ow;
                for (auto& iv : occ[j]) dots[iv.first] += dw * iv.second;
                w[j] = bw; ch = true;
            }
        }
        if (!ch) break;
    }
    double cost = 0;
    for (int i = 0; i < N; i++) {
        double dot = dots[i];
        cost += (bits[i] ? (dot > 0 ? dot + log1p(exp(-dot)) : log1p(exp(dot)))
                         : (dot < 0 ? -dot + log1p(exp(dot)) : log1p(exp(-dot))));
    }
    return cost / log(142.0);
}

int main() {
    string repo = "/working_dir/c_7154b2c5e39c6fad/artifacts/file_generation/ttl=63d/intermediate/golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1";
    ifstream f(repo + "/ten-hundred/ten-hundred.txt");
    string w;
    while (f >> w) WORDS.push_back(w);

    string base = "oeiauyrlhntspgwcmdkfbvjxzq";
    for (int vcut : {5, 6, 7, 8, 9}) {
        double c = eval_alpha(base, vcut, false);
        double q = eval_alpha(base, vcut, true);
        printf("vcut=%d (l<%d): cont=%.3f quant(locked)=%.3f\n", vcut, vcut, c, q);
    }
    // Check swapping 'y' out of vowels (l<6 with y moved to consonant)
    for (int pos : {5, 6, 7, 8, 9, 10, 11, 12, 15, 20}) {
        string a = "oeiaurlhntspgwcmdkfbvjxzq";
        a.insert(a.begin() + pos, 'y');
        double c = eval_alpha(a, 6, false);
        double q = eval_alpha(a, 6, true);
        printf("l<6, y at %2d (%s): cont=%.3f quant(locked)=%.3f\n", pos, a.c_str(), c, q);
    }
    // Also check swapping vowels with h, r, n, l for l<7 and l<8
    string cands[] = {
        "oeiauhyrlntspgwcmdkfbvjxzq",
        "oeiaurylhntspgwcmdkfbvjxzq",
        "oeiaunylrhtspgwcmdkfbvjxzq",
        "oeiaulryhntspgwcmdkfbvjxzq",
        "oeiauyhrlntspgwcmdkfbvjxzq",
    };
    for (auto& a : cands) {
        printf("l<8 %s: cont=%.3f quant=%.3f\n", a.c_str(), eval_alpha(a, 8, false), eval_alpha(a, 8, true));
    }
}
