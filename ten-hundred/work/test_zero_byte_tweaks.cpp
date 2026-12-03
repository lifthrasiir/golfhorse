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

struct Res { double cont, quant_free, quant_lock; int W; };

Res eval_cfg(const string& alpha, array<int,4> js, int kmode, bool flip_u, bool flip_lev) {
    T.init(alpha);
    unordered_map<string, pair<int,int>> cnt;
    unordered_map<string, int> wid;
    cnt.reserve(32768);
    vector<vector<pair<int, double>>> rows;
    vector<int> bits;
    rows.reserve(22000); bits.reserve(22000);

    function<void(int, string, string)> dfs = [&](int node, string s, string u) {
        auto decide = [&](int K, int b) {
            vector<pair<int, double>> row; row.reserve(8);
            pair<int,int>* upd[8]; int ui = 0;
            string ks = to_string(K);
            string k0 = (K == 0) ? "N" : (K > 0 ? "P" : "M");
            for (int j : js) {
                string jstr = to_string(j);
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0) ? s : u;
                    string sl = ((int)v.size() <= j) ? v : v.substr(v.size() - j);
                    string ckey;
                    if (kmode == 0) ckey = ks + sl + jstr;        // D+v.slice(-j)+j
                    else if (kmode == 1) ckey = jstr + sl + ks;   // j+v.slice(-j)+D
                    else if (kmode == 2) ckey = sl + ks + jstr;   // v.slice(-j)+D+j
                    else if (kmode == 3) ckey = ks + jstr + sl;   // D+j+v.slice(-j)
                    else if (kmode == 4) ckey = jstr + ks + sl;   // j+D+v.slice(-j)
                    else ckey = sl + jstr + ks;                   // v.slice(-j)+j+D
                    auto it = cnt.find(ckey);
                    if (it == cnt.end()) it = cnt.emplace(ckey, make_pair(3, 1)).first;
                    bool v_lt_s = (vi == 1) && (u < s);
                    bool not_vj = ((int)v.size() <= j);
                    string wkey = k0 + jstr + to_string(v_lt_s) + to_string(not_vj);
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
                char uc = flip_u ? (l > 6 ? '1' : '0') : (l < 7 ? '1' : '0');
                dfs(T.ch[node][l-1], s + alpha[l-1], u + uc);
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
            double err = bits[i] - p, pq = p * (1.0 - p);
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
    double cont = 0;
    for (size_t i = 0; i < rows.size(); i++) {
        double dot = 0; for (auto& kv : rows[i]) dot += w[kv.first] * kv.second;
        cont += (bits[i] ? (dot > 0 ? dot + log1p(exp(-dot)) : log1p(exp(dot)))
                         : (dot < 0 ? -dot + log1p(exp(dot)) : log1p(exp(-dot))));
    }
    cont /= log(142.0);

    auto run_cd = [&](bool locked) {
        double levs[8];
        for (int m = 0; m < 8; m++) levs[m] = flip_lev ? (m / 7.0 - 0.4) : (0.6 - m / 7.0);
        vector<double> wq(W);
        for (int j = 0; j < W; j++) {
            double best = levs[0], bd = 1e9;
            for (double lv : levs) if (fabs(lv - w[j]) < bd) { bd = fabs(lv - w[j]); best = lv; }
            wq[j] = best;
        }
        if (locked) { wq[0] = levs[1]; wq[1] = levs[4]; wq[2] = levs[6]; }
        int N = rows.size();
        vector<double> dots(N, 0.0);
        for (int i = 0; i < N; i++) for (auto& kv : rows[i]) dots[i] += wq[kv.first] * kv.second;
        vector<vector<pair<int, double>>> occ(W);
        for (int i = 0; i < N; i++) for (auto& kv : rows[i]) occ[kv.first].push_back({i, kv.second});
        int start = locked ? 3 : 0;
        for (int pass = 0; pass < 4; pass++) {
            bool ch = false;
            for (int j = start; j < W; j++) {
                double ow = wq[j], bw = ow, bc = 1e18;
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
                    wq[j] = bw; ch = true;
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
    };
    return {cont, run_cd(false), run_cd(true), W};
}

int main() {
    string repo = "/working_dir/c_7154b2c5e39c6fad/artifacts/file_generation/ttl=63d/intermediate/golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1";
    ifstream f(repo + "/ten-hundred/ten-hundred.txt");
    string w; while (f >> w) WORDS.push_back(w);
    string alpha = "oeiauyrlhntspgwcmdkfbvjxzq";

    cout << "=== 1. Key concat orders (0B diff) ===\n";
    const char* knames[] = {"D+sl+j (base)", "j+sl+D", "sl+D+j", "D+j+sl", "j+D+sl", "sl+j+D"};
    for (int km = 0; km < 6; km++) {
        for (bool fu : {false, true}) {
            auto r = eval_cfg(alpha, {3,1,2,5}, km, fu, false);
            printf("  %-14s flip_u=%d: cont=%.3f free=%.3f lock=%.3f\n", knames[km], fu, r.cont, r.quant_free, r.quant_lock);
        }
    }

    cout << "\n=== 2. Best (perm, sign) for HEAD='*' locking (q[0..2]=(1,4,6)) ===\n";
    array<int,4> p = {1,2,3,5};
    vector<tuple<double, string, bool>> bests;
    do {
        for (bool fl : {false, true}) {
            auto r = eval_cfg(alpha, p, 0, false, fl);
            char buf[32]; sprintf(buf, "[%d,%d,%d,%d]", p[0], p[1], p[2], p[3]);
            bests.push_back({r.quant_lock, buf, fl});
        }
    } while (next_permutation(p.begin(), p.end()));
    sort(bests.begin(), bests.end());
    for (int i = 0; i < 12; i++) {
        auto [c, s, fl] = bests[i];
        printf("  %s %s -> lock=%.3f B\n", s.c_str(), fl ? "m/7-.4" : ".6-m/7", c);
    }
}
