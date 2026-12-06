#include <iostream>
#include <fstream>
#include <vector>
#include <array>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <map>
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <cstring>
#include <cstdint>
using namespace std;

static const double LN142 = log(142.0);
static const string ORD = "oeiauyrlhntspgwcmdkfbvzxqj";

vector<string> WORDS;
unordered_set<string> WSET, PSET;

void load_words() {
    ifstream fin("/Users/senokay/Works/git/golfhorse/ten-hundred/ten-hundred.txt");
    string w;
    while (fin >> w) {
        WORDS.push_back(w);
        WSET.insert(w);
        for (size_t i = 0; i <= w.size(); i++) PSET.insert(w.substr(0, i));
    }
}

struct Dec {
    int D;       // 0=E, <0=M (~l>>3), 1..26=L
    int ty;      // 0=E, 1=M, 2=L
    int l;       // 0..26 (for E:0, L:1..26, M:prev l 0..26)
    int bit;     // 0 or 1
    string s, u; // s = prefix, u = "2" + vc bits
    int sib_mask; // bitmask of children seen so far at this node (bit 0 = is_word, bits 1..26 = letters)
    int sib_cnt;  // count of children seen so far (excluding E)
    int is_word;  // whether this node is a word (known after E)
};

vector<Dec> DECS;
void collect_decs(const string& s, const string& u) {
    int mask = 0, scnt = 0, isw = 0;
    for (int l = 0; l <= 26; l++) {
        int bl = (l == 0) ? (WSET.count(s) > 0) : (PSET.count(s + ORD[l-1]) > 0);
        DECS.push_back({l, l == 0 ? 0 : 2, l, bl, s, u, mask, scnt, isw});
        if (!bl) continue;
        if (l == 0) { isw = 1; mask |= 1; }
        else {
            mask |= (1 << l);
            scnt++;
            collect_decs(s + ORD[l-1], u + (l < 7 ? '1' : '0'));
        }
        int hm = 0;
        for (int k = l; k < 26; k++) if (PSET.count(s + ORD[k])) { hm = 1; break; }
        int Dm = (~l) >> 3;
        DECS.push_back({Dm, 1, l, hm, s, u, mask, scnt, isw});
        if (!hm) break;
    }
}

static inline string sl(const string& v, int j) {
    if ((int)v.size() <= j) return v;
    return v.substr(v.size() - j);
}

static inline uint64_t hash_str(const string& s, uint64_t seed = 0) {
    uint64_t h = 14695981039346656037ULL ^ seed;
    for (unsigned char c : s) { h ^= c; h *= 1099511628211ULL; }
    return h;
}

// ==================== TEST 1: DIRECT ONLINE LOGISTIC REGRESSION (FTRL / AdaGrad / SGD / Count-LR) ====================
// Zero side weights! Zero weight-reader code!
// z = bias_init + sum_{i} W[ctx_i]
// p = 1 / (1 + exp(-z))
// err = b - p
// W[ctx_i] += lr_i * err
void test_online_lr() {
    cout << "\n=== TEST 1: DIRECT ONLINE LOGISTIC REGRESSION (0 side bytes, ~330-350 B code!) ===\n";

    auto run_lr = [&](const vector<int>& so, const vector<int>& vco, double b0, double lr, double decay_p,
                      bool adagrad, double ada_eps, bool per_ord_scale, bool add_extra) {
        unordered_map<uint64_t, double> W, N;
        W.reserve(100000); N.reserve(100000);
        double nll = 0.0;
        double nll_ty[3] = {0, 0, 0};

        vector<pair<uint64_t, double>> keys;
        keys.reserve(24);

        for (const auto& d : DECS) {
            keys.clear();
            uint64_t Dtag = (uint64_t)(d.D + 100) * 0x9e3779b97f4a7c15ULL;
            // s contexts
            for (int j : so) {
                string sub = sl(d.s, j);
                uint64_t h = hash_str(sub, Dtag ^ (uint64_t)(j * 1009 + 1));
                if ((int)d.s.size() < j) h ^= 0x123456789ULL;
                double sc = per_ord_scale ? (j == 0 ? 0.5 : (j == 1 ? 0.9 : (j == 2 ? 1.1 : (j == 3 ? 1.2 : 0.8)))) : 1.0;
                keys.push_back({h, sc});
            }
            // u contexts
            for (int j : vco) {
                string sub = sl(d.u, j);
                uint64_t h = hash_str(sub, Dtag ^ (uint64_t)(j * 1009 + 5555));
                if ((int)d.u.size() < j) h ^= 0x987654321ULL;
                double sc = per_ord_scale ? (j == 1 ? 0.5 : (j == 2 ? 0.7 : (j == 3 ? 0.9 : 0.8))) : 1.0;
                keys.push_back({h, sc});
            }
            if (add_extra) {
                // depth + D
                keys.push_back({Dtag ^ (uint64_t)(min((int)d.s.size(), 8) * 777 + 99999), 0.7});
                // sib_cnt > 0 + D
                keys.push_back({Dtag ^ (uint64_t)((d.sib_cnt > 0 ? 1 : 0) * 333 + (d.is_word ? 2 : 0) * 111 + 88888), 0.7});
                // order-0 (just D!)
                keys.push_back({Dtag ^ 0xabcdef123456ULL, 0.5});
                // D-class (vowel/cons) + s1, s2, u2, u3
                if (d.ty == 2) {
                    uint64_t vcD = (uint64_t)(d.l < 7 ? 1 : 2) * 0x55555555555ULL;
                    keys.push_back({hash_str(sl(d.s, 1), vcD ^ 11), 0.7});
                    keys.push_back({hash_str(sl(d.s, 2), vcD ^ 22), 0.7});
                    keys.push_back({hash_str(sl(d.u, 2), vcD ^ 33), 0.7});
                    keys.push_back({hash_str(sl(d.u, 3), vcD ^ 44), 0.7});
                }
            }

            double z = b0;
            for (auto& kv : keys) z += W[kv.first];
            double p = 1.0 / (1.0 + exp(-z));
            double loss = d.bit ? -log(max(p, 1e-12)) : -log(max(1.0 - p, 1e-12));
            nll += loss;
            nll_ty[d.ty] += loss;

            double err = d.bit - p;
            for (auto& kv : keys) {
                if (adagrad) {
                    double& g = N[kv.first];
                    g += err * err;
                    W[kv.first] += lr * kv.second * err / pow(g + ada_eps, decay_p);
                } else {
                    double& n = N[kv.first];
                    n += 1.0;
                    W[kv.first] += lr * kv.second * err / pow(n + ada_eps, decay_p);
                }
            }
        }
        return make_tuple(nll / LN142, nll_ty[0] / LN142, nll_ty[1] / LN142, nll_ty[2] / LN142);
    };

    vector<int> so1 = {0, 1, 2, 3, 5}, vco1 = {1, 2, 3, 5};
    vector<int> so2 = {0, 1, 2, 3, 4, 5}, vco2 = {1, 2, 3, 4, 5};

    // Pure SGD (no N table at all! decay_p = 0)
    for (double lr : {0.15, 0.25, 0.35, 0.5, 0.7}) {
        auto [tot, e, m, l] = run_lr(so1, vco1, -1.5, lr, 0.0, false, 1.0, false, false);
        cout << "  Pure SGD (0,1,2,3,5 + u1,2,3,5, b0=-1.5, lr=" << lr << "): "
             << tot << " B142 (E=" << e << " M=" << m << " L=" << l << ")\n";
    }
    // Count-decayed SGD: lr / (n + eps)^p
    for (double p : {0.35, 0.5, 0.65}) {
        double best = 1e9, blr = 0, beps = 0;
        for (double lr : {0.5, 0.8, 1.1, 1.5, 2.0})
        for (double eps : {0.5, 1.0, 2.0}) {
            auto [tot, e, m, l] = run_lr(so1, vco1, -1.5, lr, p, false, eps, false, false);
            if (tot < best) { best = tot; blr = lr; beps = eps; }
        }
        cout << "  Count-decayed SGD (p=" << p << ", lr=" << blr << ", eps=" << beps << "): " << best << " B142\n";
    }
    // AdaGrad (g += err^2)
    for (double p : {0.4, 0.5, 0.6}) {
        double best = 1e9, blr = 0, beps = 0;
        for (double lr : {0.5, 0.8, 1.1, 1.4, 1.8})
        for (double eps : {0.2, 0.5, 1.0}) {
            auto [tot, e, m, l] = run_lr(so1, vco1, -1.5, lr, p, true, eps, false, false);
            if (tot < best) { best = tot; blr = lr; beps = eps; }
        }
        cout << "  AdaGrad (p=" << p << ", lr=" << blr << ", eps=" << beps << "): " << best << " B142\n";
    }
    // AdaGrad with extra features + per-ord scale
    {
        double best = 1e9, blr = 0, beps = 0;
        for (double lr : {0.5, 0.8, 1.0, 1.3, 1.6})
        for (double eps : {0.2, 0.5, 1.0}) {
            auto [tot, e, m, l] = run_lr(so2, vco2, -1.5, lr, 0.5, true, eps, true, true);
            if (tot < best) { best = tot; blr = lr; beps = eps; }
        }
        cout << "  AdaGrad + ALL extra features (lr=" << blr << ", eps=" << beps << "): " << best << " B142\n";
    }
    // Pure SGD with ALL extra features
    {
        double best = 1e9, blr = 0;
        for (double lr : {0.15, 0.25, 0.35, 0.5}) {
            auto [tot, e, m, l] = run_lr(so2, vco2, -1.5, lr, 0.0, false, 1.0, true, true);
            if (tot < best) { best = tot; blr = lr; }
        }
        cout << "  Pure SGD + ALL extra features (lr=" << blr << "): " << best << " B142\n";
    }
}

// ==================== TEST 2: BASELINE COUNTS + LOW-RANK BILINEAR PRIOR / STATIC BIAS / MLP ====================
// How much does a tiny offline-fitted prior save on top of the exact 45-weight model?
void test_offline_priors() {
    cout << "\n=== TEST 2: BASELINE COUNTS + STATIC BIAS / LOW-RANK BILINEAR PRIOR (MDL!) ===\n";
    int ORDS[4] = {3, 1, 2, 5};
    unordered_map<string, pair<double,double>> cnt;
    map<string, int> wid;
    auto wk = [&](const string& k) {
        auto it = wid.find(k);
        if (it == wid.end()) { int id = (int)wid.size(); wid[k] = id; return id; }
        return it->second;
    };

    int N = (int)DECS.size();
    vector<vector<pair<int, double>>> rows(N);
    vector<int> bits(N), d_id(N), prev_ch(N), prev2_ch(N), depth(N);

    for (int n = 0; n < N; n++) {
        const auto& d = DECS[n];
        string Ds = to_string(d.D);
        map<int, double> acc;
        vector<pair<double,double>*> up;
        for (int j : ORDS) {
            for (int k = 0; k < 2; k++) {
                const string& v = k ? d.u : d.s;
                string ck = Ds + sl(v, j) + to_string(j);
                auto it = cnt.find(ck);
                if (it == cnt.end()) it = cnt.emplace(ck, make_pair(3.0, 1.0)).first;
                up.push_back(&it->second);
                // Note: in JS, log(c[0]/c[1]) = -x; P(b=1)=1/(1+exp(sum w*log(c0/c1)))
                // Let's store x = log(c[1]/c[0]) so P(b=1) = 1/(1+exp(-sum w*x))
                string wkey = to_string(d.ty) + "," + to_string(j) + "," + (v < d.s ? "1" : "0") + "," + ((int)v.size() <= j ? "1" : "0");
                acc[wk(wkey)] += log(it->second.second / it->second.first);
            }
        }
        for (auto* c : up) { if (d.bit) c->second += 6.0; else c->first += 6.0; }
        rows[n].assign(acc.begin(), acc.end());
        bits[n] = d.bit;
        // Map D to 0..30: 0=E, 1..26=L, 27..30=M (-1..-4)
        d_id[n] = (d.D >= 0) ? d.D : (26 - d.D);
        prev_ch[n] = d.s.empty() ? 0 : (int)ORD.find(d.s.back()) + 1;
        prev2_ch[n] = d.s.size() < 2 ? 0 : (int)ORD.find(d.s[d.s.size()-2]) + 1;
        depth[n] = min((int)d.s.size(), 9);
    }
    int NK = (int)wid.size();

    // Helper: fit linear + optional bias[31] + optional rank-R U[27,R]*V[31,R] + optional U2[27,R2]*V2[31,R2]
    auto fit_model = [&](bool use_bias, int R1, int R2, bool use_depth_bias, double l2_uv) {
        vector<double> w(NK, 0.2), mw(NK, 0), vw(NK, 0);
        vector<double> bD(31, 0.0), mb(31, 0), vb(31, 0);
        vector<double> bDep(30, 0.0), md(30, 0), vd(30, 0); // ty * 10 + depth
        vector<double> U1(27 * R1, 0.0), V1(31 * R1, 0.0), mU1(27*R1, 0), vU1(27*R1, 0), mV1(31*R1, 0), vV1(31*R1, 0);
        vector<double> U2(27 * R2, 0.0), V2(31 * R2, 0.0), mU2(27*R2, 0), vU2(27*R2, 0), mV2(31*R2, 0), vV2(31*R2, 0);

        // Deterministic small init for U, V
        uint64_t rng = 123456789ULL;
        auto rnd = [&]() { rng = rng * 6364136223846793005ULL + 1442695040888963407ULL; return ((double)(rng >> 33) / (double)(1ULL << 31) - 0.5) * 0.4; };
        for (auto& x : U1) x = rnd();
        for (auto& x : V1) x = rnd();
        for (auto& x : U2) x = rnd();
        for (auto& x : V2) x = rnd();

        auto adam = [&](vector<double>& p, const vector<double>& g, vector<double>& m, vector<double>& v, int it, double lr) {
            double b1t = 1.0 - pow(0.9, it), b2t = 1.0 - pow(0.999, it);
            for (size_t i = 0; i < p.size(); i++) {
                m[i] = 0.9 * m[i] + 0.1 * g[i];
                v[i] = 0.999 * v[i] + 0.001 * g[i] * g[i];
                p[i] -= lr * (m[i] / b1t) / (sqrt(v[i] / b2t) + 1e-8);
            }
        };

        double best_loss = 1e9;
        for (int it = 1; it <= 500; it++) {
            vector<double> gw(NK, 0), gb(31, 0), gd(30, 0);
            vector<double> gU1(27*R1, 0), gV1(31*R1, 0), gU2(27*R2, 0), gV2(31*R2, 0);
            double nll = 0.0;
            for (int n = 0; n < N; n++) {
                double z = 0.0;
                for (auto& kv : rows[n]) z += w[kv.first] * kv.second;
                int di = d_id[n], p1 = prev_ch[n], p2 = prev2_ch[n];
                if (use_bias) z += bD[di];
                if (use_depth_bias) z += bDep[DECS[n].ty * 10 + depth[n]];
                for (int r = 0; r < R1; r++) z += U1[p1 * R1 + r] * V1[di * R1 + r];
                for (int r = 0; r < R2; r++) z += U2[p2 * R2 + r] * V2[di * R2 + r];
                double p = 1.0 / (1.0 + exp(-z));
                nll += bits[n] ? log1p(exp(-z)) : log1p(exp(z));
                double err = p - bits[n];
                for (auto& kv : rows[n]) gw[kv.first] += err * kv.second;
                if (use_bias) gb[di] += err;
                if (use_depth_bias) gd[DECS[n].ty * 10 + depth[n]] += err;
                for (int r = 0; r < R1; r++) {
                    gU1[p1 * R1 + r] += err * V1[di * R1 + r];
                    gV1[di * R1 + r] += err * U1[p1 * R1 + r];
                }
                for (int r = 0; r < R2; r++) {
                    gU2[p2 * R2 + r] += err * V2[di * R2 + r];
                    gV2[di * R2 + r] += err * U2[p2 * R2 + r];
                }
            }
            for (size_t i = 0; i < U1.size(); i++) gU1[i] += l2_uv * U1[i];
            for (size_t i = 0; i < V1.size(); i++) gV1[i] += l2_uv * V1[i];
            for (size_t i = 0; i < U2.size(); i++) gU2[i] += l2_uv * U2[i];
            for (size_t i = 0; i < V2.size(); i++) gV2[i] += l2_uv * V2[i];

            double loss = nll / LN142;
            if (loss < best_loss) best_loss = loss;
            double lr = (it < 300) ? 0.025 : 0.008;
            adam(w, gw, mw, vw, it, lr);
            if (use_bias) adam(bD, gb, mb, vb, it, lr);
            if (use_depth_bias) adam(bDep, gd, md, vd, it, lr);
            if (R1) { adam(U1, gU1, mU1, vU1, it, lr); adam(V1, gV1, mV1, vV1, it, lr); }
            if (R2) { adam(U2, gU2, mU2, vU2, it, lr); adam(V2, gV2, mV2, vV2, it, lr); }
        }
        int extra_params = (use_bias ? 31 : 0) + (use_depth_bias ? 30 : 0) + (27 + 31) * R1 + (27 + 31) * R2;
        double side3 = extra_params * 3.0 / log2(142.0);
        double side2 = extra_params * 2.0 / log2(142.0);
        cout << "  bias=" << use_bias << " dep=" << use_depth_bias << " R1=" << R1 << " R2=" << R2
             << " | cont=" << best_loss << " B142"
             << " | extra_p=" << extra_params
             << " | +side2=" << best_loss + side2 << " +side3=" << best_loss + side3 << "\n";
    };

    fit_model(false, 0, 0, false, 0.0);
    fit_model(true,  0, 0, false, 0.0);
    fit_model(false, 0, 0, true,  0.0);
    fit_model(true,  0, 0, true,  0.0);
    fit_model(true,  1, 0, false, 0.5);
    fit_model(true,  2, 0, false, 0.5);
    fit_model(true,  3, 0, false, 0.5);
    fit_model(true,  4, 0, false, 0.5);
    fit_model(true,  2, 2, false, 0.5);
    fit_model(false, 2, 0, false, 0.5);
    fit_model(false, 3, 0, false, 0.5);
}

// ==================== TEST 3: STANDALONE TINY OFFLINE BILINEAR / MLP ON BINARY DECISIONS ====================
// What if we DON'T even have online counts, OR what if we have a tiny MLP?
// Wait: let's also test suffix-match and sibling-mask features on top of baseline counts!
void test_extra_count_features() {
    cout << "\n=== TEST 3: EXTRA STRUCTURAL FEATURES ON BASELINE (SUFFIX MATCH, SIBLING, PHONETIC CLASSES) ===\n";
    // Check how many trie nodes have a suffix s.slice(k) (len >= 2) already seen!
    unordered_set<string> seen_nodes, seen_words;
    int total_nodes = 0, suf_hit = 0, suf3_hit = 0, suf_word_hit = 0;
    // Also check if s.slice(k) + next_char was seen!
    int l_total = 0, l_yes = 0, l_suf_pred_hit = 0, l_suf_pred_yes = 0;

    // Run DFS
    function<void(const string&)> dfs = [&](const string& s) {
        total_nodes++;
        bool h2 = false, h3 = false, hw = false;
        for (size_t k = 1; k + 2 <= s.size(); k++) {
            string sf = s.substr(k);
            if (seen_nodes.count(sf)) { h2 = true; if (sf.size() >= 3) h3 = true; }
            if (seen_words.count(sf)) hw = true;
        }
        if (h2) suf_hit++;
        if (h3) suf3_hit++;
        if (hw) suf_word_hit++;
        seen_nodes.insert(s);
        if (WSET.count(s)) seen_words.insert(s);

        for (int l = 1; l <= 26; l++) {
            bool bl = PSET.count(s + ORD[l-1]) > 0;
            l_total++;
            if (bl) l_yes++;
            // check if any suffix s[k..]+c is in seen_nodes (len >= 4)
            bool sp = false;
            for (size_t k = 1; k + 3 <= s.size(); k++) {
                if (seen_nodes.count(s.substr(k) + ORD[l-1])) { sp = true; break; }
            }
            if (sp) { l_suf_pred_hit++; if (bl) l_suf_pred_yes++; }
            if (bl) dfs(s + ORD[l-1]);
        }
    };
    dfs("");
    cout << "  Nodes=" << total_nodes << " suf(>=2) hit=" << suf_hit << " suf(>=3) hit=" << suf3_hit << " suf_word hit=" << suf_word_hit << "\n";
    cout << "  L total=" << l_total << " yes=" << l_yes << " | suf(>=3)+c already seen: " << l_suf_pred_hit << " times, yes=" << l_suf_pred_yes << "\n";
}

int main() {
    load_words();
    collect_decs("", "2");
    cout << fixed << setprecision(2);
    cout << "Loaded " << WORDS.size() << " words, " << DECS.size() << " binary decisions.\n";
    test_online_lr();
    test_offline_priors();
    test_extra_count_features();
    return 0;
}
