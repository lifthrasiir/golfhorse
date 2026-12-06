#include <iostream>
#include <fstream>
#include <vector>
#include <array>
#include <string>
#include <unordered_map>
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <cstring>
#include <cstdint>
using namespace std;

static const double LN142 = log(142.0);
static const string DEFAULT_ORD = "oeiauyrlhntspgwcmdkfbvzxqj";
static const string ALPHA_ORD   = "abcdefghijklmnopqrstuvwxyz";

struct Trie {
    vector<string> words;
    vector<array<int, 27>> ch; // 0 = is_word (1/0), 1..26 = child node id or -1
    int new_node() {
        array<int, 27> a; a.fill(-1); a[0] = 0;
        ch.push_back(a);
        return (int)ch.size() - 1;
    }
    void build(const vector<string>& ws, const string& ord, bool rev) {
        words = ws;
        ch.clear();
        new_node();
        int idx[256]; memset(idx, -1, sizeof(idx));
        for (int i = 0; i < 26; i++) idx[(unsigned char)ord[i]] = i + 1;
        for (auto w : ws) {
            if (rev) reverse(w.begin(), w.end());
            int u = 0;
            for (char c : w) {
                int l = idx[(unsigned char)c];
                if (ch[u][l] < 0) ch[u][l] = new_node();
                u = ch[u][l];
            }
            ch[u][0] = 1;
        }
    }
};

// Symbol alphabet for multi-symbol trie:
// 0 = E (word-end), 1..26 = letters in ord, 27 = STOP (no more children)
// At a node with prefix s, we start with prev = -1.
// Allowed symbols:
//   if prev == -1: {0, 1..26} (STOP is NOT allowed because every trie node has >=1 word in its subtree!)
//   if prev >= 0:  {prev+1..26, 27(STOP)}
// Wait: if prev == 26, only 27(STOP) is allowed (0 bits!).
// Let's also support "separate E" mode: first binary E (if node is word), then if E=1 STOP is allowed from prev=0, else STOP only allowed after first child.
// Notice that unified mode (0=E, 1..26=letters, 27=STOP) is IDENTICAL in decisions when E=0 implies next must be in 1..26!
// Wait: in unified mode, if a node is NOT a word (0 not chosen), first symbol chosen is the first letter l in 1..26 (so 0 was implicitly rejected AND l was chosen in ONE step!).
// If a node IS a word, first symbol chosen is 0 (E), then next step prev=0 allows {1..26, 27(STOP)}!
// That's SO CLEAN! Every node emits: [0 if word], [child1], [child2], ..., [childK], [27(STOP)]!
// Wait: if childK == 26, STOP is deterministic (0 bits)!

struct Step {
    string s;   // prefix letters (in actual chars)
    string vc;  // V/C string ('1' for l<=6 else '0')
    int prev;   // -1 initially, or 0..26
    int target; // 0..27
    bool can_stop;
};

void collect_steps(const Trie& tr, const string& ord, int u, string s, string vc, vector<Step>& out) {
    int prev = -1;
    // Word end?
    if (tr.ch[u][0]) {
        out.push_back({s, vc, prev, 0, false});
        prev = 0;
    }
    for (int l = 1; l <= 26; l++) {
        if (tr.ch[u][l] >= 0) {
            out.push_back({s, vc, prev, l, prev >= 0});
            collect_steps(tr, ord, tr.ch[u][l], s + ord[l-1], vc + (l <= 6 ? '1' : '0'), out);
            prev = l;
        }
    }
    // STOP (only needed if prev < 26; if prev == 26, STOP has prob 1)
    if (prev < 26) {
        out.push_back({s, vc, prev, 27, true});
    }
}

// Hash helper
static inline uint64_t fnv(const string& s, uint64_t seed) {
    uint64_t h = 14695981039346656037ULL ^ seed;
    for (unsigned char c : s) { h ^= c; h *= 1099511628211ULL; }
    return h;
}

// Model 1A: Interpolated PPM / Linear mixture of n-gram distributions over allowed symbols
double eval_ppm_linear(const vector<Step>& steps, const vector<int>& s_ords, const vector<int>& vc_ords,
                       const vector<double>& ws, double alpha, double stop_prior, double e_prior, bool use_kn = false) {
    // counts[ctx_hash][28], totals[ctx_hash], uniq[ctx_hash]
    unordered_map<uint64_t, array<double, 29>> tbl; // [0..27]=counts, [28]=total
    tbl.reserve(30000);
    double total_nll = 0.0;

    int nctx = (int)(s_ords.size() + vc_ords.size());
    vector<uint64_t> keys(nctx);

    for (const auto& st : steps) {
        int ki = 0;
        for (int j : s_ords) {
            int len = min((int)st.s.size(), j);
            uint64_t h = 14695981039346656037ULL ^ (uint64_t)(j * 131 + 1);
            // distinguish short prefix from full?
            if ((int)st.s.size() < j) h ^= 0x9e3779b97f4a7c15ULL;
            for (int p = (int)st.s.size() - len; p < (int)st.s.size(); p++) {
                h ^= (unsigned char)st.s[p]; h *= 1099511628211ULL;
            }
            keys[ki++] = h;
        }
        for (int j : vc_ords) {
            int len = min((int)st.vc.size(), j);
            uint64_t h = 14695981039346656037ULL ^ (uint64_t)(j * 131 + 77);
            if ((int)st.vc.size() < j) h ^= 0x9e3779b97f4a7c15ULL;
            for (int p = (int)st.vc.size() - len; p < (int)st.vc.size(); p++) {
                h ^= (unsigned char)st.vc[p]; h *= 1099511628211ULL;
            }
            keys[ki++] = h;
        }

        // Compute score for allowed symbols
        double probs[28];
        double sum_p = 0.0;
        // Gather pointers
        array<double, 29>* ptrs[16];
        for (int i = 0; i < nctx; i++) {
            auto it = tbl.find(keys[i]);
            ptrs[i] = (it != tbl.end()) ? &it->second : nullptr;
        }

        // Allowed set: prev+1 .. 26, plus 27 if can_stop
        auto sym_score = [&](int c) {
            double p = 0.0;
            for (int i = 0; i < nctx; i++) {
                double pr = (c == 27 ? stop_prior : (c == 0 ? e_prior : alpha));
                if (!ptrs[i]) {
                    p += ws[i] * pr / (26.0 * alpha + stop_prior + e_prior);
                } else {
                    auto& arr = *ptrs[i];
                    p += ws[i] * (arr[c] + pr) / (arr[28] + 26.0 * alpha + stop_prior + e_prior);
                }
            }
            return p;
        };

        for (int c = st.prev + 1; c <= 26; c++) {
            probs[c] = sym_score(c);
            sum_p += probs[c];
        }
        if (st.can_stop) {
            probs[27] = sym_score(27);
            sum_p += probs[27];
        }

        total_nll -= log(probs[st.target] / sum_p);

        // Update counts
        for (int i = 0; i < nctx; i++) {
            auto& arr = tbl[keys[i]];
            arr[st.target] += 1.0;
            arr[28] += 1.0;
        }
    }
    return total_nll / LN142;
}

// Model 1B: PPM with Escape (PPMC/PPMD style) + Exclusion over allowed symbols!
double eval_ppm_escape(const vector<Step>& steps, int max_ord, double D_disc, double esc_mult) {
    // Only s-orders 0..max_ord, plus order -1 uniform
    unordered_map<uint64_t, array<double, 29>> tbl; // [0..27]=cnt, [28]=total
    tbl.reserve(30000);
    double total_nll = 0.0;

    for (const auto& st : steps) {
        // Allowed mask
        bool allowed[28] = {};
        for (int c = st.prev + 1; c <= 26; c++) allowed[c] = true;
        if (st.can_stop) allowed[27] = true;

        // Compute P(c) via escape from max_ord down to -1, with exclusion of already-seen symbols?
        // Actually in PPM with allowed set A, we restrict EVERY context to allowed symbols!
        // That gives AUTOMATIC exclusion of disallowed symbols!
        double p_sym[28] = {};
        bool seen_higher[28] = {};
        double rem_mass = 1.0;

        uint64_t keys[8];
        int actual_max = min(max_ord, (int)st.s.size());
        for (int j = 0; j <= actual_max; j++) {
            uint64_t h = 14695981039346656037ULL ^ (uint64_t)(j * 131 + 1);
            for (int p = (int)st.s.size() - j; p < (int)st.s.size(); p++) {
                h ^= (unsigned char)st.s[p]; h *= 1099511628211ULL;
            }
            keys[j] = h;
        }

        for (int j = actual_max; j >= 0; j--) {
            auto it = tbl.find(keys[j]);
            if (it == tbl.end()) continue;
            auto& arr = it->second;
            double tot = 0.0;
            int uniq = 0;
            for (int c = 0; c < 28; c++) {
                if (allowed[c] && !seen_higher[c] && arr[c] > 0) {
                    tot += arr[c];
                    uniq++;
                }
            }
            if (uniq == 0) continue;
            double esc = esc_mult * uniq * D_disc;
            double denom = tot + esc - uniq * D_disc + esc; // wait: PPMD: (c - D)/(tot), esc = uniq*D/tot; PPMC: c/(tot+uniq), esc = uniq/(tot+uniq)
            // Let's use generalized: mass_c = (arr[c] - D_disc), esc_mass = uniq * (D_disc + esc_mult)
            double num_sum = tot - uniq * D_disc;
            double esc_mass = uniq * (D_disc + esc_mult);
            double Z = num_sum + esc_mass;
            for (int c = 0; c < 28; c++) {
                if (allowed[c] && !seen_higher[c] && arr[c] > 0) {
                    p_sym[c] += rem_mass * (arr[c] - D_disc) / Z;
                    seen_higher[c] = true;
                }
            }
            rem_mass *= esc_mass / Z;
        }
        // Order -1 uniform over remaining allowed unseen symbols
        int rem_cnt = 0;
        for (int c = 0; c < 28; c++) if (allowed[c] && !seen_higher[c]) rem_cnt++;
        if (rem_cnt > 0) {
            for (int c = 0; c < 28; c++) if (allowed[c] && !seen_higher[c]) p_sym[c] += rem_mass / rem_cnt;
        } else {
            // Normalize p_sym if all allowed were seen
            double sp = 0;
            for (int c = 0; c < 28; c++) if (allowed[c]) sp += p_sym[c];
            for (int c = 0; c < 28; c++) if (allowed[c]) p_sym[c] /= sp;
        }

        total_nll -= log(p_sym[st.target]);

        for (int j = 0; j <= actual_max; j++) {
            auto& arr = tbl[keys[j]];
            arr[st.target] += 1.0;
            arr[28] += 1.0;
        }
    }
    return total_nll / LN142;
}

// Model 1C: Multi-symbol Product of Experts (Log-Linear Softmax)
// score(c) = prod_i (count(ctx_i, c) + alpha_i) ** w_i
double eval_poe_softmax(const vector<Step>& steps, const vector<int>& s_ords, const vector<int>& vc_ords,
                        const vector<double>& ws, double alpha, double stop_bias, double e_bias, bool use_prev_ctx) {
    unordered_map<uint64_t, array<double, 28>> tbl;
    tbl.reserve(30000);
    double total_nll = 0.0;
    int nctx = (int)(s_ords.size() + vc_ords.size() + (use_prev_ctx ? 1 : 0));
    vector<uint64_t> keys(nctx);

    for (const auto& st : steps) {
        int ki = 0;
        for (int j : s_ords) {
            int len = min((int)st.s.size(), j);
            uint64_t h = 14695981039346656037ULL ^ (uint64_t)(j * 131 + 1);
            if ((int)st.s.size() < j) h ^= 0x9e3779b97f4a7c15ULL;
            for (int p = (int)st.s.size() - len; p < (int)st.s.size(); p++) {
                h ^= (unsigned char)st.s[p]; h *= 1099511628211ULL;
            }
            keys[ki++] = h;
        }
        for (int j : vc_ords) {
            int len = min((int)st.vc.size(), j);
            uint64_t h = 14695981039346656037ULL ^ (uint64_t)(j * 131 + 77);
            if ((int)st.vc.size() < j) h ^= 0x9e3779b97f4a7c15ULL;
            for (int p = (int)st.vc.size() - len; p < (int)st.vc.size(); p++) {
                h ^= (unsigned char)st.vc[p]; h *= 1099511628211ULL;
            }
            keys[ki++] = h;
        }
        if (use_prev_ctx) {
            keys[ki++] = 0x123456789abcdefULL ^ (uint64_t)(st.prev >> 2);
        }

        array<double, 28>* ptrs[16];
        for (int i = 0; i < nctx; i++) {
            auto it = tbl.find(keys[i]);
            ptrs[i] = (it != tbl.end()) ? &it->second : nullptr;
        }

        double logits[28];
        double mx = -1e18;
        auto calc_logit = [&](int c) {
            double z = (c == 27 ? stop_bias : (c == 0 ? e_bias : 0.0));
            for (int i = 0; i < nctx; i++) {
                double cnt = ptrs[i] ? (*ptrs[i])[c] : 0.0;
                z += ws[i] * log(cnt + alpha);
            }
            return z;
        };

        for (int c = st.prev + 1; c <= 26; c++) {
            logits[c] = calc_logit(c);
            if (logits[c] > mx) mx = logits[c];
        }
        if (st.can_stop) {
            logits[27] = calc_logit(27);
            if (logits[27] > mx) mx = logits[27];
        }
        double sum_e = 0.0;
        for (int c = st.prev + 1; c <= 26; c++) sum_e += exp(logits[c] - mx);
        if (st.can_stop) sum_e += exp(logits[27] - mx);

        total_nll += (mx - logits[st.target]) + log(sum_e);

        for (int i = 0; i < nctx; i++) {
            tbl[keys[i]][st.target] += 1.0;
        }
    }
    return total_nll / LN142;
}

// Model 1D: Online Discriminative Softmax Regression (SGD / AdaGrad over context x symbol)!
double eval_online_softmax(const vector<Step>& steps, const vector<int>& s_ords, const vector<int>& vc_ords,
                           double lr, double l2, bool adagrad, bool use_depth, bool use_prev_ctx,
                           double stop_init, double e_init) {
    unordered_map<uint64_t, array<double, 28>> W, G;
    W.reserve(30000);
    if (adagrad) G.reserve(30000);
    double total_nll = 0.0;

    vector<uint64_t> keys;
    keys.reserve(16);

    for (const auto& st : steps) {
        keys.clear();
        for (int j : s_ords) {
            int len = min((int)st.s.size(), j);
            uint64_t h = 14695981039346656037ULL ^ (uint64_t)(j * 131 + 1);
            if ((int)st.s.size() < j) h ^= 0x9e3779b97f4a7c15ULL;
            for (int p = (int)st.s.size() - len; p < (int)st.s.size(); p++) {
                h ^= (unsigned char)st.s[p]; h *= 1099511628211ULL;
            }
            keys.push_back(h);
        }
        for (int j : vc_ords) {
            int len = min((int)st.vc.size(), j);
            uint64_t h = 14695981039346656037ULL ^ (uint64_t)(j * 131 + 77);
            if ((int)st.vc.size() < j) h ^= 0x9e3779b97f4a7c15ULL;
            for (int p = (int)st.vc.size() - len; p < (int)st.vc.size(); p++) {
                h ^= (unsigned char)st.vc[p]; h *= 1099511628211ULL;
            }
            keys.push_back(h);
        }
        if (use_depth) {
            keys.push_back(0xdeadbeef0000ULL + min((int)st.s.size(), 9));
        }
        if (use_prev_ctx) {
            keys.push_back(0xcafebabe0000ULL + (st.prev < 0 ? 0 : (st.prev >> 2) + 1));
        }

        int nctx = (int)keys.size();
        array<double, 28>* ptrs[20];
        for (int i = 0; i < nctx; i++) {
            ptrs[i] = &W[keys[i]];
        }

        double logits[28], probs[28];
        double mx = -1e18;
        for (int c = st.prev + 1; c <= 26; c++) {
            double z = (c == 0 ? e_init : 0.0);
            for (int i = 0; i < nctx; i++) z += (*ptrs[i])[c];
            logits[c] = z;
            if (z > mx) mx = z;
        }
        if (st.can_stop) {
            double z = stop_init;
            for (int i = 0; i < nctx; i++) z += (*ptrs[i])[27];
            logits[27] = z;
            if (z > mx) mx = z;
        }

        double sum_e = 0.0;
        for (int c = st.prev + 1; c <= 26; c++) { probs[c] = exp(logits[c] - mx); sum_e += probs[c]; }
        if (st.can_stop) { probs[27] = exp(logits[27] - mx); sum_e += probs[27]; }
        for (int c = st.prev + 1; c <= 26; c++) probs[c] /= sum_e;
        if (st.can_stop) probs[27] /= sum_e;

        total_nll -= log(probs[st.target]);

        // Update
        for (int i = 0; i < nctx; i++) {
            auto& w = *ptrs[i];
            array<double, 28>* g = adagrad ? &G[keys[i]] : nullptr;
            auto upd = [&](int c) {
                double err = (c == st.target ? 1.0 : 0.0) - probs[c];
                if (adagrad) {
                    (*g)[c] += err * err;
                    w[c] += lr * err / sqrt((*g)[c] + 1.0) - l2 * w[c];
                } else {
                    w[c] += lr * err - l2 * w[c];
                }
            };
            for (int c = st.prev + 1; c <= 26; c++) upd(c);
            if (st.can_stop) upd(27);
        }
    }
    return total_nll / LN142;
}

int main() {
    ifstream fin("/Users/senokay/Works/git/golfhorse/ten-hundred/ten-hundred.txt");
    vector<string> words;
    string w;
    while (fin >> w) words.push_back(w);
    cout << "Loaded " << words.size() << " words.\n";

    for (bool rev : {false, true}) {
        for (const string& ord : {DEFAULT_ORD, ALPHA_ORD}) {
            Trie tr;
            tr.build(words, ord, rev);
            vector<Step> steps;
            collect_steps(tr, ord, 0, "", "", steps);
            cout << "\n=== " << (rev ? "SUFFIX" : "PREFIX") << " TRIE, ord=" << (ord == DEFAULT_ORD ? "tuned" : "alpha")
                 << " (nodes=" << tr.ch.size() << ", steps=" << steps.size() << ") ===\n";

            // 1A: PPM Linear
            {
                vector<int> so = {0, 1, 2, 3, 4}, vco = {1, 2, 3, 4};
                vector<double> ws = {0.05, 0.25, 0.35, 0.25, 0.15, 0.05, 0.1, 0.1, 0.05};
                double best = 1e9;
                for (double a : {0.02, 0.05, 0.1, 0.2, 0.5}) {
                    double r = eval_ppm_linear(steps, so, vco, ws, a, a*5, a*3);
                    if (r < best) best = r;
                }
                cout << "  1A PPM-Linear (s0..4+vc1..4): " << fixed << setprecision(2) << best << " B142\n";
            }

            // 1B: PPM Escape
            {
                double best = 1e9; int bm = 0; double bd = 0, be = 0;
                for (int mo : {2, 3, 4, 5})
                for (double d : {0.0, 0.25, 0.5, 0.65, 0.75})
                for (double e : {0.1, 0.25, 0.5, 1.0}) {
                    if (d + e <= 0.01) continue;
                    double r = eval_ppm_escape(steps, mo, d, e);
                    if (r < best) { best = r; bm = mo; bd = d; be = e; }
                }
                cout << "  1B PPM-Escape (s0.." << bm << ", D=" << bd << ", E=" << be << "): " << best << " B142\n";
            }

            // 1C: PoE Softmax
            {
                vector<int> so = {0, 1, 2, 3, 4}, vco = {1, 2, 3, 5};
                double best = 1e9; double ba = 0, bw = 0;
                for (double a : {0.05, 0.1, 0.2, 0.3, 0.5})
                for (double w0 : {0.2, 0.35, 0.5}) {
                    vector<double> ws = {w0*0.6, w0, w0, w0*0.8, w0*0.5, w0*0.4, w0*0.4, w0*0.4, w0*0.3};
                    double r = eval_poe_softmax(steps, so, vco, ws, a, 1.0, 0.0, false);
                    if (r < best) { best = r; ba = a; bw = w0; }
                }
                cout << "  1C PoE-Softmax (untuned ws, a=" << ba << ", w=" << bw << "): " << best << " B142\n";
            }

            // 1D: Online Discriminative Softmax Regression
            {
                vector<int> so = {0, 1, 2, 3, 4}, vco = {1, 2, 3, 5};
                double best_sgd = 1e9, best_ada = 1e9;
                double blr_s = 0, blr_a = 0;
                for (double lr : {0.15, 0.25, 0.35, 0.5, 0.7}) {
                    double r = eval_online_softmax(steps, so, vco, lr, 0.001, false, true, true, 1.5, 0.0);
                    if (r < best_sgd) { best_sgd = r; blr_s = lr; }
                }
                for (double lr : {0.4, 0.7, 1.0, 1.4, 1.8}) {
                    double r = eval_online_softmax(steps, so, vco, lr, 0.001, true, true, true, 1.5, 0.0);
                    if (r < best_ada) { best_ada = r; blr_a = lr; }
                }
                cout << "  1D Online-Softmax SGD(lr=" << blr_s << "): " << best_sgd
                     << " | AdaGrad(lr=" << blr_a << "): " << best_ada << " B142\n";
            }
        }
    }
    return 0;
}
