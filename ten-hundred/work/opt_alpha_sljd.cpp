#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

vector<string> WORDS;

double eval_alpha(const string& alpha, bool flip_u) {
    int ord[26];
    for (int i = 0; i < 26; i++) ord[alpha[i] - 'a'] = i;
    static int ch[6000][26];
    static bool endf[6000];
    // Thread-local trie!
    vector<array<int,26>> tch(1); tch[0].fill(0);
    vector<uint8_t> tend(1, 0);
    for (const auto& w : WORDS) {
        int u = 0;
        for (char c : w) {
            int ci = ord[c - 'a'];
            if (!tch[u][ci]) { tch[u][ci] = tch.size(); tch.emplace_back(); tch.back().fill(0); tend.push_back(0); }
            u = tch[u][ci];
        }
        tend[u] = 1;
    }

    unordered_map<string, pair<int,int>> cnt;
    unordered_map<string, int> wid;
    cnt.reserve(32768);
    vector<array<int,8>> rwids;
    vector<array<double,8>> rlqs;
    vector<uint8_t> bits;
    rwids.reserve(22000); rlqs.reserve(22000); bits.reserve(22000);
    int js[4] = {3, 1, 2, 5};

    function<void(int, string, string)> dfs = [&](int node, string s, string u) {
        auto decide = [&](int K, int b) {
            array<int,8> wi; array<double,8> lq;
            pair<int,int>* upd[8]; int ui = 0;
            string ks = to_string(K);
            string k0 = (K == 0) ? "N" : (K > 0 ? "P" : "M");
            for (int j : js) {
                string jstr = to_string(j);
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0) ? s : u;
                    string sl = ((int)v.size() <= j) ? v : v.substr(v.size() - j);
                    string ckey = sl + jstr + ks;
                    auto it = cnt.find(ckey);
                    if (it == cnt.end()) it = cnt.emplace(ckey, make_pair(3, 1)).first;
                    bool v_lt_s = (vi == 1) && !s.empty();
                    bool not_vj = ((int)v.size() <= j);
                    string wkey = k0 + jstr + to_string(v_lt_s) + to_string(not_vj);
                    auto wit = wid.find(wkey);
                    if (wit == wid.end()) { int id = (int)wid.size(); wit = wid.emplace(wkey, id).first; }
                    wi[ui] = wit->second;
                    lq[ui] = log((double)it->second.first / it->second.second);
                    upd[ui++] = &it->second;
                }
            }
            rwids.push_back(wi); rlqs.push_back(lq); bits.push_back(b);
            for (int i = 0; i < 8; i++) {
                if (b) upd[i]->second += 6;
                else upd[i]->first += 6;
            }
        };
        int isw = tend[node] ? 1 : 0;
        int has_any = 0;
        for (int i = 0; i < 26; i++) if (tch[node][i]) has_any = 1;
        decide(0, isw);
        if (isw) { decide(-1, has_any); if (!has_any) return; }
        for (int l = 1; l <= 26; l++) {
            int has = tch[node][l-1] ? 1 : 0;
            decide(l, has);
            if (has) {
                char uc = flip_u ? (l > 6 ? '1' : '0') : (l < 7 ? '1' : '0');
                dfs(tch[node][l-1], s + alpha[l-1], u + uc);
                int more = 0;
                for (int j = l; j < 26; j++) if (tch[node][j]) { more = 1; break; }
                decide((~l) >> 3, more);
                if (!more) return;
            }
        }
    };
    dfs(0, "", "2");
    int W = wid.size(), N = bits.size();
    vector<double> w(W, 0.0);
    for (int it = 0; it < 10; it++) {
        vector<double> g(W, 0.0);
        vector<vector<double>> H(W, vector<double>(W, 0.0));
        for (int j = 0; j < W; j++) H[j][j] = 1e-3;
        for (int i = 0; i < N; i++) {
            double dot = 0;
            for (int a = 0; a < 8; a++) dot += w[rwids[i][a]] * rlqs[i][a];
            double p = 1.0 / (1.0 + exp(dot)), err = bits[i] - p, pq = p * (1.0 - p);
            for (int a = 0; a < 8; a++) {
                int wa = rwids[i][a]; double la = rlqs[i][a];
                g[wa] += err * la;
                for (int b = a; b < 8; b++) {
                    double v = pq * la * rlqs[i][b];
                    H[wa][rwids[i][b]] += v;
                    if (a != b) H[rwids[i][b]][wa] += v;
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
    // Quantized locked (1,4,6)
    double levs[8];
    for (int m = 0; m < 8; m++) levs[m] = 0.6 - m / 7.0;
    for (int j = 0; j < W; j++) {
        double best = levs[0], bd = 1e9;
        for (double lv : levs) if (fabs(lv - w[j]) < bd) { bd = fabs(lv - w[j]); best = lv; }
        w[j] = best;
    }
    w[0] = levs[1]; w[1] = levs[4]; w[2] = levs[6];
    vector<double> dots(N, 0.0);
    for (int i = 0; i < N; i++) for (int a = 0; a < 8; a++) dots[i] += w[rwids[i][a]] * rlqs[i][a];
    vector<vector<pair<int, double>>> occ(W);
    for (int i = 0; i < N; i++) for (int a = 0; a < 8; a++) occ[rwids[i][a]].push_back({i, rlqs[i][a]});
    for (int pass = 0; pass < 3; pass++) {
        bool chg = false;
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
                w[j] = bw; chg = true;
            }
        }
        if (!chg) break;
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
    string w; while (f >> w) WORDS.push_back(w);

    string cur = "oeiauyrlhntspgwcmdkfbvjxzq";
    double best = eval_alpha(cur, true);
    printf("Start (l>6): %s -> %.3f B\n", cur.c_str(), best);

    for (int round = 0; round < 5; round++) {
        vector<pair<int,int>> swaps;
        for (int i = 0; i < 6; i++) for (int j = i + 1; j < 6; j++) swaps.push_back({i, j});
        for (int i = 6; i < 26; i++) for (int j = i + 1; j < 26; j++) swaps.push_back({i, j});
        vector<double> scores(swaps.size());
        #pragma omp parallel for schedule(dynamic)
        for (size_t si = 0; si < swaps.size(); si++) {
            string cand = cur;
            swap(cand[swaps[si].first], cand[swaps[si].second]);
            scores[si] = eval_alpha(cand, true);
        }
        int bi = -1; double bv = best - 1e-4;
        for (size_t si = 0; si < swaps.size(); si++) {
            if (scores[si] < bv) { bv = scores[si]; bi = si; }
        }
        if (bi < 0) { printf("Local optimum reached!\n"); break; }
        swap(cur[swaps[bi].first], cur[swaps[bi].second]);
        best = bv;
        printf("Round %d: %s -> %.3f B\n", round + 1, cur.c_str(), best);
        fflush(stdout);
    }
}
