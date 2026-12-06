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
    vector<array<int, 27>> ch;
    int new_node() { array<int, 27> a; a.fill(-1); a[0] = 0; ch.push_back(a); return (int)ch.size() - 1; }
    void build(const vector<string>& ws, const string& ord, bool rev) {
        ch.clear(); new_node();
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

struct LStep {
    string s, vc;
    int prev;   // 0..25 (allowed letters are prev+1 .. 26)
    int target; // 1..26
    bool is_word;
    bool is_first_child;
};

struct BStep {
    string s, vc;
    int type; // 0=E, 1=M
    int prev; // for M: 0..26 (0 if after E, l if after child l)
    int bit;
    bool is_word;
};

void collect_eml(const Trie& tr, const string& ord, int u, string s, string vc,
                 vector<BStep>& bsteps, vector<LStep>& lsteps) {
    bool is_w = tr.ch[u][0] != 0;
    // E decision
    bsteps.push_back({s, vc, 0, 0, is_w ? 1 : 0, is_w});
    // Find children
    vector<int> kids;
    for (int l = 1; l <= 26; l++) if (tr.ch[u][l] >= 0) kids.push_back(l);

    if (is_w) {
        // M after E
        bsteps.push_back({s, vc, 1, 0, kids.empty() ? 0 : 1, is_w});
    }
    int prev = 0;
    for (size_t i = 0; i < kids.size(); i++) {
        int l = kids[i];
        // L multi-symbol decision: choose l from {prev+1 .. 26}
        lsteps.push_back({s, vc, prev, l, is_w, i == 0});
        // Recurse
        collect_eml(tr, ord, tr.ch[u][l], s + ord[l-1], vc + (l <= 6 ? '1' : '0'), bsteps, lsteps);
        prev = l;
        // M after child l (only if l < 26, if l==26 M=0 is deterministic!)
        if (l < 26) {
            bsteps.push_back({s, vc, 1, l, (i + 1 < kids.size()) ? 1 : 0, is_w});
        }
    }
}

// Baseline E + M + L from current binary model:
// Wait: we know from NEXT.md brk.js:
// E = 205 B8 = 230.2 B142
// M = 211 B8 = 237.0 B142
// L = 884 B8 = 992.9 B142
// Total = 1300 B8 = 1460.1 B142 (actually 1455 B142 quantized, 1450.75 cont)
// So our target to BEAT on L alone is < 988 B142! (Or < 950 B142 for a huge win!)

// Test 1: Pure PPM-Escape on L (over allowed {prev+1 .. 26})
double test_L_ppm(const vector<LStep>& steps, int max_ord, double D, double E, bool update_on_seen_only = false) {
    unordered_map<uint64_t, array<double, 27>> tbl;
    tbl.reserve(30000);
    double nll = 0.0;
    for (const auto& st : steps) {
        if (st.prev == 25) continue; // only 1 choice (l=26), 0 bits!
        double p[27] = {};
        bool seen[27] = {};
        double rem = 1.0;
        int am = min(max_ord, (int)st.s.size());
        uint64_t keys[8];
        for (int j = 0; j <= am; j++) {
            uint64_t h = 14695981039346656037ULL ^ (uint64_t)(j * 131 + 1);
            for (int q = (int)st.s.size() - j; q < (int)st.s.size(); q++) { h ^= (unsigned char)st.s[q]; h *= 1099511628211ULL; }
            keys[j] = h;
        }
        for (int j = am; j >= 0; j--) {
            auto it = tbl.find(keys[j]);
            if (it == tbl.end()) continue;
            auto& arr = it->second;
            double tot = 0; int uniq = 0;
            for (int c = st.prev + 1; c <= 26; c++) if (!seen[c] && arr[c] > 0) { tot += arr[c]; uniq++; }
            if (!uniq) continue;
            double num_sum = tot - uniq * D;
            double esc = uniq * (D + E);
            double Z = num_sum + esc;
            for (int c = st.prev + 1; c <= 26; c++) if (!seen[c] && arr[c] > 0) {
                p[c] += rem * (arr[c] - D) / Z;
                seen[c] = true;
            }
            rem *= esc / Z;
        }
        int rcnt = 0;
        for (int c = st.prev + 1; c <= 26; c++) if (!seen[c]) rcnt++;
        if (rcnt > 0) {
            for (int c = st.prev + 1; c <= 26; c++) if (!seen[c]) p[c] += rem / rcnt;
        } else {
            double sp = 0; for (int c = st.prev + 1; c <= 26; c++) sp += p[c];
            for (int c = st.prev + 1; c <= 26; c++) p[c] /= sp;
        }
        nll -= log(p[st.target]);
        for (int j = 0; j <= am; j++) tbl[keys[j]][st.target] += 1.0;
    }
    return nll / LN142;
}

// Test 2: PPM-Escape using BOTH s-orders and vc-orders (interpolated!)
// Or PoE Softmax with fitted weights on L!
// Let's do BOTH:
// 2A: PoE Softmax: logit(c) = sum_i w_i * log((cnt(ctx_i, c) + a) / (tot(ctx_i) + 26*a))
//     Note: denom cancels! So logit(c) = sum_i w_i * log(cnt(ctx_i, c) + a)
//     Wait: what if we ALSO include negative evidence (cnt_miss = times c was allowed & skipped)?!
//     HOLD ON! Let's test BOTH count-only AND (cnt_hit, cnt_miss)!!
double test_L_poe(const vector<LStep>& steps, const vector<int>& so, const vector<int>& vco,
                  double a, bool use_miss, bool fit_w) {
    int nctx = (int)(so.size() + vco.size());
    // Pre-collect features per step so we can optimize w via Newton/GD!
    struct FStep {
        int prev, target;
        // feats[c][i]
        vector<array<double, 12>> f; // size = 27
    };
    vector<FStep> fsteps;
    fsteps.reserve(steps.size());
    unordered_map<uint64_t, array<double, 27>> hit, miss;
    hit.reserve(30000);
    if (use_miss) miss.reserve(30000);

    for (const auto& st : steps) {
        if (st.prev == 25) continue;
        uint64_t keys[12]; int ki = 0;
        for (int j : so) {
            int len = min((int)st.s.size(), j);
            uint64_t h = 14695981039346656037ULL ^ (uint64_t)(j * 131 + 1);
            if ((int)st.s.size() < j) h ^= 0x9e3779b97f4a7c15ULL;
            for (int q = (int)st.s.size() - len; q < (int)st.s.size(); q++) { h ^= (unsigned char)st.s[q]; h *= 1099511628211ULL; }
            keys[ki++] = h;
        }
        for (int j : vco) {
            int len = min((int)st.vc.size(), j);
            uint64_t h = 14695981039346656037ULL ^ (uint64_t)(j * 131 + 77);
            if ((int)st.vc.size() < j) h ^= 0x9e3779b97f4a7c15ULL;
            for (int q = (int)st.vc.size() - len; q < (int)st.vc.size(); q++) { h ^= (unsigned char)st.vc[q]; h *= 1099511628211ULL; }
            keys[ki++] = h;
        }
        FStep fs; fs.prev = st.prev; fs.target = st.target; fs.f.resize(27);
        for (int i = 0; i < nctx; i++) {
            auto itH = hit.find(keys[i]);
            auto itM = use_miss ? miss.find(keys[i]) : miss.end();
            for (int c = st.prev + 1; c <= 26; c++) {
                double h_cnt = (itH != hit.end()) ? itH->second[c] : 0.0;
                if (use_miss) {
                    double m_cnt = (itM != miss.end()) ? itM->second[c] : 0.0;
                    fs.f[c][i] = log((6.0 * h_cnt + 1.0) / (6.0 * m_cnt + 3.0));
                } else {
                    fs.f[c][i] = log(h_cnt + a);
                }
            }
        }
        fsteps.push_back(move(fs));

        for (int i = 0; i < nctx; i++) {
            hit[keys[i]][st.target] += 1.0;
            if (use_miss) {
                auto& m = miss[keys[i]];
                for (int c = st.prev + 1; c < st.target; c++) m[c] += 1.0;
            }
        }
    }

    vector<double> w(nctx, 0.3);
    auto eval_w = [&](const vector<double>& ww, vector<double>& grad) {
        grad.assign(nctx, 0.0);
        double nll = 0.0;
        for (const auto& fs : fsteps) {
            double lg[27], mx = -1e18;
            for (int c = fs.prev + 1; c <= 26; c++) {
                double z = 0;
                for (int i = 0; i < nctx; i++) z += ww[i] * fs.f[c][i];
                lg[c] = z; if (z > mx) mx = z;
            }
            double se = 0;
            for (int c = fs.prev + 1; c <= 26; c++) se += exp(lg[c] - mx);
            nll += (mx - lg[fs.target]) + log(se);
            for (int c = fs.prev + 1; c <= 26; c++) {
                double p = exp(lg[c] - mx) / se;
                double d = p - (c == fs.target ? 1.0 : 0.0);
                for (int i = 0; i < nctx; i++) grad[i] += d * fs.f[c][i];
            }
        }
        return nll / LN142;
    };

    vector<double> g, m(nctx, 0), v(nctx, 0);
    double best = 1e9;
    int iters = fit_w ? 300 : 1;
    for (int it = 1; it <= iters; it++) {
        double c = eval_w(w, g);
        if (c < best) best = c;
        if (!fit_w) break;
        for (int i = 0; i < nctx; i++) {
            m[i] = 0.9 * m[i] + 0.1 * g[i];
            v[i] = 0.999 * v[i] + 0.001 * g[i] * g[i];
            w[i] -= 0.02 * (m[i] / (1 - pow(0.9, it))) / (sqrt(v[i] / (1 - pow(0.999, it))) + 1e-8);
        }
    }
    return best;
}

// Test 3: Online Discriminative Softmax on L ONLY!
double test_L_online_softmax(const vector<LStep>& steps, const vector<int>& so, const vector<int>& vco,
                             double lr, double l2, bool adagrad, bool use_all_neg) {
    unordered_map<uint64_t, array<double, 27>> W, G;
    W.reserve(30000);
    if (adagrad) G.reserve(30000);
    double nll = 0.0;
    int nctx = (int)(so.size() + vco.size());
    for (const auto& st : steps) {
        if (st.prev == 25) continue;
        uint64_t keys[16]; int ki = 0;
        for (int j : so) {
            int len = min((int)st.s.size(), j);
            uint64_t h = 14695981039346656037ULL ^ (uint64_t)(j * 131 + 1);
            if ((int)st.s.size() < j) h ^= 0x9e3779b97f4a7c15ULL;
            for (int q = (int)st.s.size() - len; q < (int)st.s.size(); q++) { h ^= (unsigned char)st.s[q]; h *= 1099511628211ULL; }
            keys[ki++] = h;
        }
        for (int j : vco) {
            int len = min((int)st.vc.size(), j);
            uint64_t h = 14695981039346656037ULL ^ (uint64_t)(j * 131 + 77);
            if ((int)st.vc.size() < j) h ^= 0x9e3779b97f4a7c15ULL;
            for (int q = (int)st.vc.size() - len; q < (int)st.vc.size(); q++) { h ^= (unsigned char)st.vc[q]; h *= 1099511628211ULL; }
            keys[ki++] = h;
        }
        array<double, 27>* ptrs[16];
        for (int i = 0; i < nctx; i++) ptrs[i] = &W[keys[i]];
        double lg[27], pr[27], mx = -1e18;
        for (int c = st.prev + 1; c <= 26; c++) {
            double z = 0; for (int i = 0; i < nctx; i++) z += (*ptrs[i])[c];
            lg[c] = z; if (z > mx) mx = z;
        }
        double se = 0;
        for (int c = st.prev + 1; c <= 26; c++) { pr[c] = exp(lg[c] - mx); se += pr[c]; }
        for (int c = st.prev + 1; c <= 26; c++) pr[c] /= se;
        nll -= log(pr[st.target]);

        for (int i = 0; i < nctx; i++) {
            auto& w = *ptrs[i];
            array<double, 27>* g = adagrad ? &G[keys[i]] : nullptr;
            int hi = use_all_neg ? 26 : st.target;
            for (int c = st.prev + 1; c <= hi; c++) {
                double err = (c == st.target ? 1.0 : 0.0) - pr[c];
                if (adagrad) {
                    (*g)[c] += err * err;
                    w[c] += lr * err / sqrt((*g)[c] + 1.0) - l2 * w[c];
                } else {
                    w[c] += lr * err - l2 * w[c];
                }
            }
        }
    }
    return nll / LN142;
}

// Test 4: Online Discriminative Binary Logistic Regression on E and M!
double test_EM_online(const vector<BStep>& steps, const vector<int>& so, const vector<int>& vco, double lr, bool adagrad) {
    unordered_map<uint64_t, double> W, G;
    W.reserve(30000);
    double nllE = 0, nllM = 0;
    for (const auto& st : steps) {
        uint64_t keys[16]; int ki = 0;
        uint64_t tag = (st.type == 0) ? 0x1111ULL : (0x2222ULL + (st.prev >> 3));
        for (int j : so) {
            int len = min((int)st.s.size(), j);
            uint64_t h = 14695981039346656037ULL ^ (uint64_t)(j * 131 + 1) ^ (tag * 0x9e3779b97f4a7c15ULL);
            if ((int)st.s.size() < j) h ^= 0x5555555555555555ULL;
            for (int q = (int)st.s.size() - len; q < (int)st.s.size(); q++) { h ^= (unsigned char)st.s[q]; h *= 1099511628211ULL; }
            keys[ki++] = h;
        }
        for (int j : vco) {
            int len = min((int)st.vc.size(), j);
            uint64_t h = 14695981039346656037ULL ^ (uint64_t)(j * 131 + 77) ^ (tag * 0x9e3779b97f4a7c15ULL);
            if ((int)st.vc.size() < j) h ^= 0x5555555555555555ULL;
            for (int q = (int)st.vc.size() - len; q < (int)st.vc.size(); q++) { h ^= (unsigned char)st.vc[q]; h *= 1099511628211ULL; }
            keys[ki++] = h;
        }
        double z = 0;
        for (int i = 0; i < ki; i++) z += W[keys[i]];
        double p = 1.0 / (1.0 + exp(-z));
        double loss = st.bit ? -log(p) : -log(1.0 - p);
        if (st.type == 0) nllE += loss; else nllM += loss;
        double err = st.bit - p;
        for (int i = 0; i < ki; i++) {
            if (adagrad) {
                G[keys[i]] += err * err;
                W[keys[i]] += lr * err / sqrt(G[keys[i]] + 1.0);
            } else {
                W[keys[i]] += lr * err;
            }
        }
    }
    cout << "    EM online (lr=" << lr << ", ada=" << adagrad << "): E=" << nllE/LN142 << " M=" << nllM/LN142 << " E+M=" << (nllE+nllM)/LN142 << "\n";
    return (nllE + nllM) / LN142;
}

int main() {
    ifstream fin("/Users/senokay/Works/git/golfhorse/ten-hundred/ten-hundred.txt");
    vector<string> words; string w; while (fin >> w) words.push_back(w);
    cout << fixed << setprecision(2);
    cout << "Baseline binary model (NEXT.md): E~230, M~237, L~988, Total=1455.06 B142 (+18.9 side = 1473.94)\n";

    for (bool rev : {false, true}) {
        for (const string& ord : {DEFAULT_ORD, ALPHA_ORD}) {
            Trie tr; tr.build(words, ord, rev);
            vector<BStep> bsteps; vector<LStep> lsteps;
            collect_eml(tr, ord, 0, "", "", bsteps, lsteps);
            cout << "\n=== " << (rev ? "SUFFIX" : "PREFIX") << " ord=" << (ord == DEFAULT_ORD ? "tuned" : "alpha")
                 << " (Lsteps=" << lsteps.size() << ", Bsteps=" << bsteps.size() << ") ===\n";

            // 1. PPM on L
            double best_ppm = 1e9; int bm = 0; double bd = 0, be = 0;
            for (int mo : {2, 3, 4, 5})
            for (double d : {0.0, 0.25, 0.5, 0.75})
            for (double e : {0.1, 0.25, 0.5, 1.0}) {
                if (d + e < 0.01) continue;
                double r = test_L_ppm(lsteps, mo, d, e);
                if (r < best_ppm) { best_ppm = r; bm = mo; bd = d; be = e; }
            }
            cout << "  L PPM-Escape (s0.." << bm << ", D=" << bd << ", E=" << be << "): " << best_ppm << " B142\n";

            // 2. PoE Softmax on L (count-only vs hit/miss)
            vector<int> so = {0, 1, 2, 3, 5}, vco = {1, 2, 3, 5};
            double poe_cnt = 1e9;
            for (double a : {0.05, 0.1, 0.2, 0.4}) poe_cnt = min(poe_cnt, test_L_poe(lsteps, so, vco, a, false, true));
            double poe_hm = test_L_poe(lsteps, so, vco, 0.1, true, true);
            cout << "  L PoE-Softmax (fitted 9w): count-only=" << poe_cnt << " | hit/miss=" << poe_hm << " B142\n";

            // 3. Online Discriminative Softmax on L
            double best_s_all = 1e9, best_a_all = 1e9, best_a_part = 1e9;
            for (double lr : {0.1, 0.2, 0.3, 0.4}) best_s_all = min(best_s_all, test_L_online_softmax(lsteps, so, vco, lr, 0.0005, false, true));
            for (double lr : {0.2, 0.35, 0.5, 0.7}) {
                best_a_all = min(best_a_all, test_L_online_softmax(lsteps, so, vco, lr, 0.0005, true, true));
                best_a_part = min(best_a_part, test_L_online_softmax(lsteps, so, vco, lr, 0.0005, true, false));
            }
            cout << "  L Online-Softmax: SGD=" << best_s_all << " | AdaGrad(all)=" << best_a_all << " | AdaGrad(upto target)=" << best_a_part << " B142\n";

            // 4. Online EM
            if (!rev && ord == DEFAULT_ORD) {
                test_EM_online(bsteps, {0,1,2,3,5}, {1,2,3,5}, 0.4, false);
                test_EM_online(bsteps, {0,1,2,3,5}, {1,2,3,5}, 0.8, true);
            }
        }
    }
    return 0;
}
