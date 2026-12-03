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
inline string sl(const string& v, int j) {
    if (j == 0) return v;
    return (j >= (int)v.size()) ? v : v.substr(v.size() - j);
}

// Fast evaluator for standard [1,2,3,5] x [s,u] with optional swap of one u-context
struct FastEval {
    vector<int> orders = {1, 2, 3, 5};
    int vthresh = 7;
    double p0 = 3.0, p1 = 1.0, inc = 6.0;
    double loff = -0.4; // m/7 - 0.4
    int replace_u_mode = 0; // 0: normal, 1: j==2 -> u[-4]+s[-1], 2: j==1 -> u[-3]+s[-1], 3: j==2 -> u[-3]+s[-1], 4: j==1 -> u[-4]+s[-1], 5: j==2 -> u[-4]+s[-1] AND j==1 -> len(s)

    struct Row { int wid[8]; double st[8]; int bit; };
    vector<Row> rows;
    int nk = 0;
    vector<double> last_w;

    void trace(const string& ord) {
        unordered_map<string, pair<double, double>> counts;
        counts.reserve(32768);
        unordered_map<string, int> wkid;
        rows.clear();
        rows.reserve(22000);

        auto decide = [&](int K, const string& s, const string& u, int bit) {
            Row row; row.bit = bit;
            pair<double,double>* used[8];
            int idx = 0;
            int kt = (K == 0 ? 0 : (K < 0 ? 1 : 2));
            string ks = to_string(K);
            for (int j : orders) {
                for (int vi = 0; vi < 2; vi++) {
                    string ctx;
                    int wlen_ref = (vi == 0 ? (int)s.size() : (int)u.size());
                    if (vi == 0) ctx = sl(s, j);
                    else {
                        if (replace_u_mode == 1 && j == 2) ctx = sl(u, 4) + sl(s, 1);
                        else if (replace_u_mode == 2 && j == 1) ctx = sl(u, 3) + sl(s, 1);
                        else if (replace_u_mode == 3 && j == 2) ctx = sl(u, 3) + sl(s, 1);
                        else if (replace_u_mode == 4 && j == 1) ctx = sl(u, 4) + sl(s, 1);
                        else if (replace_u_mode == 5 && j == 2) ctx = sl(u, 4) + sl(s, 1);
                        else if (replace_u_mode == 5 && j == 1) ctx = to_string(s.size());
                        else ctx = sl(u, j);
                    }
                    bool v_lt_s = (vi == 1 && !s.empty());
                    bool not_vj = (j >= wlen_ref);
                    string ckey = ks + ctx + to_string(j) + (vi?"U":"S");
                    string wkey = to_string(kt) + "," + to_string(j) + "," + (v_lt_s?"1":"0") + "," + (not_vj?"1":"0");
                    auto it = counts.find(ckey);
                    pair<double,double>* ptr = (it == counts.end()) ? &(counts[ckey] = {p0, p1}) : &it->second;
                    auto wit = wkid.find(wkey);
                    int wid = (wit == wkid.end()) ? (wkid[wkey] = wkid.size()) : wit->second;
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
                decide((~l) >> 3, s, u, has_more);
                if (!has_more) break;
            }
        };
        dfs("", "3");
        nk = wkid.size();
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

    // Fast Newton / Adam fit + quant
    pair<double, double> fit_and_quant(int iters = 150) {
        vector<double> w(nk, 0.2), m(nk, 0.0), v(nk, 0.0), g(nk, 0.0);
        if ((int)last_w.size() == nk) w = last_w;
        double b1p = 1.0, b2p = 1.0;
        for (int it = 1; it <= iters; it++) {
            fill(g.begin(), g.end(), 0.0);
            for (const auto& r : rows) {
                double dot = 0;
                for (int i = 0; i < 8; i++) dot += w[r.wid[i]] * r.st[i];
                double d = 1.0 / (1.0 + exp(-dot)) - r.bit;
                for (int i = 0; i < 8; i++) g[r.wid[i]] += d * r.st[i];
            }
            b1p *= 0.9; b2p *= 0.999;
            double s1 = 1.0 / (1.0 - b1p), s2 = 1.0 / (1.0 - b2p);
            for (int k = 0; k < nk; k++) {
                m[k] = 0.9 * m[k] + 0.1 * g[k];
                v[k] = 0.999 * v[k] + 0.001 * g[k] * g[k];
                w[k] -= 0.025 * (m[k] * s1) / (sqrt(v[k] * s2) + 1e-8);
            }
        }
        last_w = w;
        double cont = calc_bits(w) / log2(142.0);
        double L[8]; for (int i = 0; i < 8; i++) L[i] = i / 7.0 + loff;
        vector<int> q(nk); vector<double> wq(nk);
        for (int k = 0; k < nk; k++) {
            int bi = 0;
            for (int i = 1; i < 8; i++) if (fabs(L[i] - w[k]) < fabs(L[bi] - w[k])) bi = i;
            q[k] = bi; wq[k] = L[bi];
        }
        double best = calc_bits(wq);
        for (int pass = 0; pass < 3; pass++) {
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
        return {cont, best / log2(142.0) + (nk * 3.0) / log2(142.0)};
    }
};

int main() {
    load_words("../golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1/ten-hundred/ten-hundred.txt");
    string ord = "oeiauyrlhntspgwcmdkfbvzxjq";

    printf("=== 1. REPLACE WEAK u-CONTEXTS WITH MIXED u+s[-1] ===\n");
    for (int mode = 0; mode <= 5; mode++) {
        FastEval fe; fe.replace_u_mode = mode;
        fe.trace(ord);
        auto [cont, tot] = fe.fit_and_quant(250);
        printf("mode=%d (nk=%d): cont=%.2f payload142=%.2f\n", mode, fe.nk, cont, tot);
    }

    printf("\n=== 2. FAST ALPHABET LOCAL SEARCH (BASE MODEL, m/7-.4) ===\n");
    FastEval fe;
    fe.trace(ord);
    auto [c0, best_tot] = fe.fit_and_quant(250);
    vector<double> best_w = fe.last_w;
    printf("Start: %s -> cont=%.2f payload142=%.2f\n", ord.c_str(), c0, best_tot);

    // Phase 1: Fixed-weight fast screening of all 325 swaps + 650 moves, verify top candidates with full fit!
    string cur = ord;
    for (int round = 0; round < 6; round++) {
        vector<pair<double, string>> cands;
        // All pairwise swaps
        for (int i = 0; i < 26; i++) {
            for (int j = i + 1; j < 26; j++) {
                string nxt = cur; swap(nxt[i], nxt[j]);
                fe.trace(nxt);
                double approx = fe.calc_bits(best_w) / log2(142.0);
                cands.push_back({approx, nxt});
            }
        }
        // All single-element moves
        for (int i = 0; i < 26; i++) {
            for (int j = 0; j < 26; j++) {
                if (abs(i - j) <= 1) continue;
                string nxt = cur; char ch = nxt[i]; nxt.erase(i, 1); nxt.insert(j, 1, ch);
                fe.trace(nxt);
                double approx = fe.calc_bits(best_w) / log2(142.0);
                cands.push_back({approx, nxt});
            }
        }
        sort(cands.begin(), cands.end());
        bool improved = false;
        for (int ci = 0; ci < min(12, (int)cands.size()); ci++) {
            fe.last_w = best_w;
            fe.trace(cands[ci].second);
            auto [cc, tt] = fe.fit_and_quant(180);
            if (tt < best_tot - 0.05) {
                best_tot = tt; cur = cands[ci].second; best_w = fe.last_w;
                printf("Round %d IMPROVED: %s -> cont=%.2f payload142=%.2f\n", round, cur.c_str(), cc, best_tot);
                improved = true;
                break;
            }
        }
        if (!improved) { printf("Converged at round %d!\n", round); break; }
    }
    printf("FINAL ORD: %s (payload142=%.2f)\n", cur.c_str(), best_tot);
    return 0;
}
