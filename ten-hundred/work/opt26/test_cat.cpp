#include <iostream>
#include <vector>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <cstdio>
#include <functional>
#include <array>
using namespace std;

vector<string> WORDS;
unordered_set<string> WSET, PSET;

void load_words(const string& path) {
    ifstream fin(path);
    string w;
    while (fin >> w) {
        WORDS.push_back(w);
        WSET.insert(w);
        for (size_t i = 0; i <= w.size(); i++) PSET.insert(w.substr(0, i));
    }
}

static inline string slice_end(const string& v, int j) {
    if (j <= 0) return j == 0 ? v : "";
    if ((int)v.size() <= j) return v;
    return v.substr(v.size() - j);
}

// Categorical event: pick true_sym from allowed symbols [min_sym .. 26] (0 = STOP, 1..26 = letters)
struct CatEvent {
    int true_sym; // 0 = STOP, 1..26 = letter index
    int min_sym;  // 0 if STOP allowed, >0 if must pick letter >= min_sym
    int first_l;  // minimum letter index (prev_l + 1)
    bool allow_stop;
    string s, u, p;
    int is_word, n_child;
};

// Also E events
struct EEvent {
    int b;
    string s, u, p;
};

// Test 1: Pure PPM / linear mixture & log-linear mixture for categorical L (with E and M separate, or L+M fused!)
int main() {
    load_words("/Users/senokay/Works/git/golfhorse/ten-hundred/ten-hundred.txt");
    string ord = "oeiauyrlhntspgwcmdkfbvzxqj";
    // Also test alphabetical order!
    string ord_abc = "abcdefghijklmnopqrstuvwxyz";

    for (auto [oname, O] : vector<pair<string,string>>{{"tuned_ord", ord}, {"abc_ord", ord_abc}}) {
        cout << "==================== ORDER: " << oname << " ====================\n";
        vector<CatEvent> cevs;
        vector<EEvent> eevs;
        // Also separate M events
        vector<CatEvent> levs; // pure L (no stop)

        function<void(string, string, string)> dfs = [&](string s, string u, string p) {
            int isw = WSET.count(s) ? 1 : 0;
            eevs.push_back({isw, s, u, p});
            vector<int> ch;
            for (int l = 1; l <= 26; l++) if (PSET.count(s + O[l - 1])) ch.push_back(l);
            int prev_l = 0;
            int nch = 0;
            // Fused L+M:
            // If isw: STOP allowed right away; else must emit first child.
            if (isw && ch.empty()) {
                cevs.push_back({0, 0, 1, true, s, u, p, isw, 0});
                return;
            }
            for (size_t ci = 0; ci < ch.size(); ci++) {
                int l = ch[ci];
                bool allow_stop = (isw || nch > 0);
                cevs.push_back({l, allow_stop ? 0 : (prev_l + 1), prev_l + 1, allow_stop, s, u, p, isw, nch});
                levs.push_back({l, prev_l + 1, prev_l + 1, false, s, u, p, isw, nch});
                char c = O[l - 1];
                char cl = (l > 6 ? '1' : '0');
                dfs(s + c, u + cl, u + c);
                prev_l = l;
                nch++;
            }
            // After last child: STOP! (unless prev_l == 26, where no letters remain so STOP is free!)
            if (prev_l < 26) {
                cevs.push_back({0, 0, prev_l + 1, true, s, u, p, isw, nch});
            }
        };
        dfs("", "2", "");
        cout << "E events: " << eevs.size() << ", L events: " << levs.size() << ", Fused L+M events: " << cevs.size() << "\n";

        // ---- Model A: Linear mixture (PPM-style) on Fused L+M ----
        // Contexts: s[-0..3], u[-1..5], p[-2..5]
        auto eval_ppm_lin = [&](const vector<CatEvent>& evs, vector<double> w_s, vector<double> w_u, vector<double> w_p, double alpha, bool exclude_seen) {
            // Map (ctx_key) -> array<int, 27> + total
            unordered_map<string, array<int, 28>> cnt; // 0..26 counts, 27=total
            cnt.reserve(65536);
            double nats = 0.0;
            int s_ords[] = {-1, 1, 2, 3, 4}; // -1 = order 0
            int u_ords[] = {1, 2, 3, 5};
            int p_ords[] = {2, 3, 5};

            for (const auto& ev : evs) {
                // Gather context pointers
                vector<pair<array<int,28>*, double>> ctxs;
                for (int i = 0; i < (int)w_s.size(); i++) if (w_s[i] > 0) {
                    int j = s_ords[i];
                    string k = "s" + to_string(j) + "|" + slice_end(ev.s, j);
                    ctxs.push_back({&cnt[k], w_s[i]});
                }
                for (int i = 0; i < (int)w_u.size(); i++) if (w_u[i] > 0) {
                    int j = u_ords[i];
                    string k = "u" + to_string(j) + "|" + slice_end(ev.u, j);
                    ctxs.push_back({&cnt[k], w_u[i]});
                }
                for (int i = 0; i < (int)w_p.size(); i++) if (w_p[i] > 0) {
                    int j = p_ords[i];
                    string k = "p" + to_string(j) + "|" + slice_end(ev.p, j);
                    ctxs.push_back({&cnt[k], w_p[i]});
                }

                // Compute probability of each allowed symbol
                double p_all[27] = {};
                double sum_p = 0.0;
                // Count active symbols
                vector<int> syms;
                if (ev.allow_stop) syms.push_back(0);
                for (int l = ev.first_l; l <= 26; l++) syms.push_back(l);
                int nsym = syms.size();

                for (auto& [arr, w] : ctxs) {
                    double tot = 0.0;
                    if (exclude_seen) {
                        for (int sy : syms) tot += (*arr)[sy];
                        double denom = tot + nsym * alpha;
                        for (int sy : syms) p_all[sy] += w * ((*arr)[sy] + alpha) / denom;
                    } else {
                        double denom = (*arr)[27] + 27.0 * alpha;
                        for (int sy : syms) p_all[sy] += w * ((*arr)[sy] + alpha) / denom;
                    }
                }
                for (int sy : syms) sum_p += p_all[sy];
                double pt = p_all[ev.true_sym] / sum_p;
                nats -= log(pt);

                // Update counts
                for (auto& [arr, w] : ctxs) {
                    (*arr)[ev.true_sym]++;
                    (*arr)[27]++;
                }
            }
            return nats / log(142.0);
        };

        // ---- Model B: Product-of-experts (log-linear) on Fused L+M ----
        auto eval_poe = [&](const vector<CatEvent>& evs, vector<double> w_s, vector<double> w_u, vector<double> w_p, double alpha, bool use_denom, bool excl) {
            unordered_map<string, array<int, 28>> cnt;
            cnt.reserve(65536);
            double nats = 0.0;
            int s_ords[] = {-1, 1, 2, 3, 4};
            int u_ords[] = {1, 2, 3, 5};
            int p_ords[] = {2, 3, 5};

            for (const auto& ev : evs) {
                vector<pair<array<int,28>*, double>> ctxs;
                for (int i = 0; i < (int)w_s.size(); i++) if (w_s[i] != 0) {
                    int j = s_ords[i];
                    string k = "s" + to_string(j) + "|" + slice_end(ev.s, j);
                    ctxs.push_back({&cnt[k], w_s[i]});
                }
                for (int i = 0; i < (int)w_u.size(); i++) if (w_u[i] != 0) {
                    int j = u_ords[i];
                    string k = "u" + to_string(j) + "|" + slice_end(ev.u, j);
                    ctxs.push_back({&cnt[k], w_u[i]});
                }
                for (int i = 0; i < (int)w_p.size(); i++) if (w_p[i] != 0) {
                    int j = p_ords[i];
                    string k = "p" + to_string(j) + "|" + slice_end(ev.p, j);
                    ctxs.push_back({&cnt[k], w_p[i]});
                }

                vector<int> syms;
                if (ev.allow_stop) syms.push_back(0);
                for (int l = ev.first_l; l <= 26; l++) syms.push_back(l);

                double score[27];
                double sum_s = 0.0;
                for (int sy : syms) {
                    double lg = 0.0;
                    for (auto& [arr, w] : ctxs) {
                        double num = (*arr)[sy] + alpha;
                        if (use_denom) {
                            double den = (*arr)[27] + 27.0 * alpha;
                            lg += w * log(num / den);
                        } else {
                            lg += w * log(num);
                        }
                    }
                    score[sy] = exp(lg);
                    sum_s += score[sy];
                }
                nats -= log(score[ev.true_sym] / sum_s);
                for (auto& [arr, w] : ctxs) {
                    (*arr)[ev.true_sym]++;
                    (*arr)[27]++;
                }
            }
            return nats / log(142.0);
        };

        // ---- Model C: PPM-C / PPM-D with escape (interpolated) on pure L and Fused L+M ----
        auto eval_ppmd = [&](const vector<CatEvent>& evs, double esc_d, bool excl) {
            // Standard PPM-D over s orders 0, 1, 2, 3, 4
            unordered_map<string, array<int, 29>> cnt; // 0..26 counts, 27=total, 28=unique
            cnt.reserve(65536);
            double nats = 0.0;
            for (const auto& ev : evs) {
                vector<int> syms;
                if (ev.allow_stop) syms.push_back(0);
                for (int l = ev.first_l; l <= 26; l++) syms.push_back(l);
                int max_o = min((int)ev.s.size(), 4);
                // Interpolated Kneser-Ney / PPM-D
                double p[27];
                for (int sy : syms) p[sy] = 1.0 / syms.size();
                for (int o = 0; o <= max_o; o++) {
                    string k = to_string(o) + "|" + (o == 0 ? "" : ev.s.substr(ev.s.size() - o));
                    auto it = cnt.find(k);
                    if (it == cnt.end()) continue;
                    auto& a = it->second;
                    double tot = 0, uniq = 0;
                    for (int sy : syms) if (a[sy] > 0) { tot += a[sy]; uniq += 1.0; }
                    if (tot == 0) continue;
                    double lam = (tot - uniq * esc_d) / (tot + (excl ? 0.0 : 0.0) + 1e-9);
                    double esc = 1.0 - lam;
                    for (int sy : syms) {
                        double pk = (a[sy] > 0 ? (a[sy] - esc_d) / tot : 0.0);
                        p[sy] = pk + esc * p[sy];
                    }
                }
                double sp = 0; for (int sy : syms) sp += p[sy];
                nats -= log(p[ev.true_sym] / sp);
                for (int o = 0; o <= max_o; o++) {
                    string k = to_string(o) + "|" + (o == 0 ? "" : ev.s.substr(ev.s.size() - o));
                    auto& a = cnt[k];
                    if (a[ev.true_sym] == 0) a[28]++;
                    a[ev.true_sym]++; a[27]++;
                }
            }
            return nats / log(142.0);
        };

        // Remember baseline: E = 228 B, M = 233 B, L = 989 B -> L+M = 1222 B, total = 1450 B!
        printf("  [Baseline ref: E=228.1, M=232.9, L=989.0 -> L+M=1221.9, E+L+M=1450.0]\n");
        printf("  PPM-D (pure L,  d=0.5): L   = %.2f B  (vs baseline L=989.0)\n", eval_ppmd(levs, 0.5, true));
        printf("  PPM-D (pure L,  d=0.7): L   = %.2f B\n", eval_ppmd(levs, 0.7, true));
        printf("  PPM-D (fused LM,d=0.5): L+M = %.2f B  (vs baseline L+M=1221.9)\n", eval_ppmd(cevs, 0.5, true));
        printf("  PPM-D (fused LM,d=0.7): L+M = %.2f B\n", eval_ppmd(cevs, 0.7, true));

        printf("  LinMix (pure L,  s+u, a=0.2, excl): L   = %.2f B\n", eval_ppm_lin(levs, {0.1,0.4,0.8,0.8,0.2}, {0.1,0.2,0.3,0.2}, {0,0,0}, 0.2, true));
        printf("  LinMix (pure L,  s+u+p, a=0.2, ex): L   = %.2f B\n", eval_ppm_lin(levs, {0.1,0.4,0.8,0.8,0.2}, {0.1,0.2,0.3,0.2}, {0.4,0.5,0.2}, 0.2, true));
        printf("  LinMix (fused LM,s+u+p, a=0.2, ex): L+M = %.2f B\n", eval_ppm_lin(cevs, {0.1,0.4,0.8,0.8,0.2}, {0.1,0.2,0.3,0.2}, {0.4,0.5,0.2}, 0.2, true));
        printf("  PoE    (pure L,  s+u, a=0.2):       L   = %.2f B\n", eval_poe(levs, {0.2,0.4,0.4,0.3,0.1}, {0.1,0.2,0.2,0.1}, {0,0,0}, 0.2, true, true));
        printf("  PoE    (pure L,  s+u+p, a=0.2):     L   = %.2f B\n", eval_poe(levs, {0.2,0.4,0.4,0.3,0.1}, {0.1,0.2,0.2,0.1}, {0.2,0.2,0.1}, 0.2, true, true));
        printf("  PoE    (fused LM,s+u+p, a=0.2):     L+M = %.2f B\n", eval_poe(cevs, {0.2,0.4,0.4,0.3,0.1}, {0.1,0.2,0.2,0.1}, {0.2,0.2,0.1}, 0.2, true, true));
        printf("  PoE    (pure L,  s+u+p, a=0.1, nd): L   = %.2f B\n", eval_poe(levs, {0.2,0.4,0.4,0.3,0.1}, {0.1,0.2,0.2,0.1}, {0.2,0.2,0.1}, 0.1, false, true));
        printf("  PoE    (fused LM,s+u+p, a=0.1, nd): L+M = %.2f B\n", eval_poe(cevs, {0.2,0.4,0.4,0.3,0.1}, {0.1,0.2,0.2,0.1}, {0.2,0.2,0.1}, 0.1, false, true));
    }
    return 0;
}
