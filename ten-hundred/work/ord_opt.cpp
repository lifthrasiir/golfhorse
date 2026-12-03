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

// Evaluate exact quantized cost for m/7-.4 (same levels as .6-m/7)
pair<double, double> eval_ord(const string& ord, bool do_quant = true) {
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
                string ckey;
                ckey.reserve(ks.size() + j + 2);
                ckey += ks;
                if (j >= vlen) ckey += v;
                else ckey.append(v, vlen - j, j);
                ckey += char('0' + j);
                auto it = counts.find(ckey);
                pair<double,double>* ptr = (it == counts.end()) ? &(counts[ckey] = {3.0, 1.0}) : &it->second;
                int& wid = wmap[kt][oi][v_lt_s?1:0][not_vj?1:0];
                if (wid < 0) wid = nk++;
                row.wid[idx] = wid;
                row.st[idx] = -log(ptr->first / ptr->second);
                used[idx] = ptr;
                idx++;
            }
        }
        for (int i = 0; i < 8; i++) {
            if (bit) used[i]->second += 6.0;
            else used[i]->first += 6.0;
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
            decide((~l) >> 3, s, u, has_more);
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
        double maxs = 0; for (int k = 0; k < nk; k++) { w[k] -= step[k]; maxs = max(maxs, fabs(step[k])); }
        if (maxs < 1e-3) break;
    }
    double lg142 = log2(142.0);
    double cont = calc_bits(w) / lg142;
    if (!do_quant) return {cont, cont + (nk * 3.0) / lg142};

    double L[8]; for (int i = 0; i < 8; i++) L[i] = i / 7.0 - 0.4;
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
    return {cont, best / lg142 + (nk * 3.0) / lg142};
}

int main() {
    load_words("../golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1/ten-hundred/ten-hundred.txt");
    string cur = "oeiauyrlhntspgwcmdkfbvzxjq";
    auto [c0, q0] = eval_ord(cur, true);
    printf("START: %s cont=%.2f quant+side=%.2f\n", cur.c_str(), c0, q0);

    // Exhaustive adjacent & near-adjacent swaps (within distance 6) + vowel-group swaps, then low-T SA!
    double best_q = q0;
    string best_ord = cur;
    for (int round = 0; round < 4; round++) {
        bool improved = false;
        for (int i = 0; i < 26; i++) {
            for (int j = i + 1; j < min(26, i + 7); j++) {
                // Keep vowels (0..5) separate from consonants unless checking boundary
                if (i < 6 && j >= 6) continue;
                string nxt = best_ord;
                swap(nxt[i], nxt[j]);
                auto [cc, qq] = eval_ord(nxt, true);
                if (qq < best_q - 0.02) {
                    best_q = qq; best_ord = nxt; improved = true;
                    printf("  Round %d swap(%d,%d): %s cont=%.2f quant+side=%.2f\n", round, i, j, best_ord.c_str(), cc, best_q);
                    fflush(stdout);
                }
            }
        }
        if (!improved) break;
    }

    // Also try low-T SA (T = 0.25 -> 0.01) keeping vowels in 0..5, 400 steps
    mt19937 rng(12345);
    cur = best_ord;
    double cur_q = best_q;
    for (int step = 0; step < 350; step++) {
        double T = 0.25 * pow(0.04, (double)step / 350.0);
        string nxt = cur;
        if (rng() % 2 == 0) {
            // swap within vowels (0..5) or within consonants (6..25)
            int a, b;
            if (rng() % 5 == 0) { a = rng() % 6; b = rng() % 6; }
            else { a = 6 + rng() % 20; b = 6 + rng() % 20; }
            if (a == b) continue;
            swap(nxt[a], nxt[b]);
        } else {
            // move within consonants (6..25)
            int a = 6 + rng() % 20, b = 6 + rng() % 20;
            if (a == b) continue;
            char ch = nxt[a]; nxt.erase(a, 1); nxt.insert(b, 1, ch);
        }
        auto [cc, qq] = eval_ord(nxt, true);
        double delta = qq - cur_q;
        if (delta < 0 || uniform_real_distribution<>(0,1)(rng) < exp(-delta / T)) {
            cur = nxt; cur_q = qq;
            if (cur_q < best_q - 0.01) {
                best_q = cur_q; best_ord = cur;
                printf("  SA step=%3d NEW BEST: %s cont=%.2f quant+side=%.2f\n", step, best_ord.c_str(), cc, best_q);
                fflush(stdout);
            }
        }
    }
    printf("FINAL BEST ORD: %s quant+side=%.2f\n", best_ord.c_str(), best_q);
    return 0;
}
