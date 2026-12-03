#include <iostream>
#include <fstream>
#include <iomanip>
#include <vector>
#include <string>
#include <array>
#include <unordered_map>
#include <unordered_set>
#include <functional>
#include <cmath>
#include <cstring>
#include <random>
#include <chrono>
#include <algorithm>
using namespace std;

struct Dec {
    string s;
    int c, q, k, b, depth, ci;
    uint32_t sib_mask; // bitmask of earlier children (in Y index order)
    int prev_b;
};

static vector<string> words;
static unordered_set<string> pre[6];
static string Y_str = "uioeaywsfhdrnbltcmpgkjvzxq";
static int yidx[128];
static vector<Dec> D;

void build_decisions(const string& Y) {
    Y_str = Y;
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y[i]] = i;
    D.clear();
    int last_b = 0;
    function<void(string)> rec = [&](string s) {
        int k = 0, q = -1;
        uint32_t mask = 0;
        int d = (int)s.size();
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci];
            string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            D.push_back({s, c, q, k, b, d, ci, mask, last_b});
            last_b = b;
            if (b) {
                if (d < 4) rec(sc);
                k++;
                q = c;
                mask |= (1u << ci);
            }
        }
    };
    rec("");
}

struct ModelCfg {
    vector<string> feats = {
        "0222221","0222211","2222200","0121210","2222002","0222220","0221110","0222111","0220100","1220002",
        "1221012","0022200","0121100","0221011","0001010","2222001","0022221","0222000","1221100","0220122",
        "0202101","0021111","1220000","0201120","2220022","0222200","0220010","0022210","0221000"
    };
    vector<int> Z = {
        3,27,3,48,0,124,80,125,70,22,114,44,69,80,68,69,81,73,83,69,56,58,57,46,80,80,71,56,57
    };
    double lr = 59.0;
    double w0d = 266.0;
    double eps = 0.1;
    double a1c = 227.0;
    double ibase = 1.0;
};

struct Col {
    vector<int> id;
    int n = 0;
};

Col make_col(const string& sp, function<int(int)> cls_fn) {
    Col col;
    col.id.resize(D.size());
    unordered_map<string, int> mp;
    mp.reserve(8192);
    string key;
    key.reserve(32);
    for (size_t i = 0; i < D.size(); i++) {
        const auto& d = D[i];
        int el[7];
        int len = 3 + d.depth;
        el[0] = d.c;
        el[1] = d.q;
        el[2] = d.k;
        for (int p = 0; p < d.depth; p++) el[3 + p] = (unsigned char)d.s[p];
        key.clear();
        for (int j = 0; j < len; j++) {
            int g = sp[j] - '0';
            int x = el[j];
            if (g == 0) {
                if (j == 1 && x == -1) key += "U";
                else if (j == 2) key += to_string(x);
                else key += (char)x;
            } else if (g == 1) {
                if (j == 1 && x == -1) key += "0"; // Y.search(undefined) == -1 < 6 -> true! Wait! Check JS!
                else if (j == 2) key += "1"; // Y.search(number) == -1 < 6 -> true!
                else key += to_string(cls_fn(x));
            }
            key += ',';
        }
        auto it = mp.find(key);
        int id;
        if (it == mp.end()) { id = (int)mp.size(); mp.emplace(key, id); }
        else id = it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size();
    return col;
}

// Note: In JS, Y.search(undefined) is 0 (wait! "uio...".search(undefined) == 0 < 6 == true! And Y.search(0) == -1 < 6 == true!)
// Let's make exact JS cls_fn:
int js_vowel(int x) {
    if (x < 0) return 1; // undefined -> true
    return yidx[x] < 6 ? 1 : 0;
}

double eval_base(const ModelCfg& cfg, const vector<Col>& cols, vector<double>* out_logit = nullptr) {
    int n = (int)cols.size();
    vector<vector<double>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j].n, 0.0);
    vector<double> I(n), A1(n), W0(n);
    for (int j = 0; j < n; j++) {
        int z = cfg.Z[j];
        I[j] = pow(2.0, cfg.ibase - (z % 11));
        A1[j] = pow(0.9, z) * cfg.a1c;
        W0[j] = j / cfg.w0d;
    }
    double wts[10][64];
    bool init[10] = {};
    double lg[64];
    int ix[64];
    double bits = 0.0;
    if (out_logit) out_logit->resize(D.size());
    for (size_t i = 0; i < D.size(); i++) {
        int sk = D[i].depth * 2 + (D[i].k == 0 ? 1 : 0);
        if (!init[sk]) {
            init[sk] = true;
            for (int j = 0; j < n; j++) wts[sk][j] = W0[j];
        }
        double* w = wts[sk];
        double t = 1.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j].id[i];
            ix[j] = k;
            double y = (cnt[j][k] * I[j] + 0.2) / (cnt[j][k + 1] + A1[j]);
            lg[j] = 1.0 - pow(y, -cfg.eps);
            t *= pow(y, w[j]);
        }
        if (out_logit) (*out_logit)[i] = log(t);
        double p = 1.0 / (1.0 + t);
        int b = D[i].b;
        bits -= log2(b ? p : 1.0 - p);
        double er = (b - p) / cfg.lr;
        for (int j = 0; j < n; j++) {
            w[j] -= er * lg[j];
            cnt[j][ix[j] + b] += 1.0;
        }
    }
    return bits / log2(144.0);
}

// Test 1: Add Online Sibling-Bitmap Linear Predictor to PAQ logit
void test_sibling_linear(const ModelCfg& cfg, const vector<Col>& cols) {
    cout << "\n=== TEST 1: Online Sibling-Bitmap Predictor (+ PAQ) ===" << endl;
    for (int mode : {0, 1, 2}) { // 0: only 1-bits, 1: both 0 and 1 bits, 2: conditioned on V(p_last)
        for (double slr : {0.02, 0.05, 0.1, 0.2}) {
            int n = (int)cols.size();
            vector<vector<double>> cnt(n);
            for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j].n, 0.0);
            vector<double> I(n), A1(n), W0(n);
            for (int j = 0; j < n; j++) {
                int z = cfg.Z[j];
                I[j] = pow(2.0, cfg.ibase - (z % 11));
                A1[j] = pow(0.9, z) * cfg.a1c;
                W0[j] = j / cfg.w0d;
            }
            double wts[10][64]; bool init[10] = {};
            double lg[64]; int ix[64];
            // Sibling weights: W[ctx][ci][pj] + bias
            int nctx = (mode == 2) ? 10 : 5;
            vector<vector<array<double, 27>>> W(nctx, vector<array<double, 27>>(26));
            for (auto& a : W) for (auto& b : a) b.fill(0.0);
            double bits = 0.0;
            for (size_t i = 0; i < D.size(); i++) {
                int sk = D[i].depth * 2 + (D[i].k == 0 ? 1 : 0);
                if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
                double* w = wts[sk];
                double logt = 0.0;
                for (int j = 0; j < n; j++) {
                    int k = cols[j].id[i]; ix[j] = k;
                    double y = (cnt[j][k] * I[j] + 0.2) / (cnt[j][k + 1] + A1[j]);
                    lg[j] = 1.0 - pow(y, -cfg.eps);
                    logt += w[j] * log(y);
                }
                int ci = D[i].ci;
                int sctx = D[i].depth;
                if (mode == 2 && D[i].depth > 0) sctx = D[i].depth * 2 + js_vowel((unsigned char)D[i].s.back());
                else if (mode == 2) sctx = 0;
                uint32_t m = D[i].sib_mask;
                double s_logit = W[sctx][ci][26];
                for (int pj = 0; pj < ci; pj++) {
                    int vb = (m >> pj) & 1;
                    if (mode == 0) { if (vb) s_logit += W[sctx][ci][pj]; }
                    else { s_logit += (vb ? 1.0 : -0.1) * W[sctx][ci][pj]; }
                }
                // p = 1/(1 + exp(logt - s_logit))
                double p = 1.0 / (1.0 + exp(logt - s_logit));
                int b = D[i].b;
                bits -= log2(b ? p : 1.0 - p);
                double er = (b - p) / cfg.lr;
                for (int j = 0; j < n; j++) { w[j] -= er * lg[j]; cnt[j][ix[j] + b] += 1.0; }
                double ser = (b - p) * slr;
                W[sctx][ci][26] += ser;
                for (int pj = 0; pj < ci; pj++) {
                    int vb = (m >> pj) & 1;
                    if (mode == 0) { if (vb) W[sctx][ci][pj] += ser; }
                    else { W[sctx][ci][pj] += ser * (vb ? 1.0 : -0.1); }
                }
            }
            cout << "  mode=" << mode << " slr=" << slr << " -> " << fixed << setprecision(2) << bits / log2(144.0) << endl;
        }
    }
}

// Test 2: Online Character-Embedding MLP (Standalone AND + PAQ)
void test_online_nn(const ModelCfg& cfg, const vector<Col>& cols, bool with_paq) {
    cout << "\n=== TEST 2: Online Char-Embedding MLP (" << (with_paq ? "+ PAQ" : "STANDALONE") << ") ===" << endl;
    for (int H : {16, 32, 64}) {
        for (double nlr : {0.03, 0.06, 0.12}) {
            int n = (int)cols.size();
            vector<vector<double>> cnt(n);
            if (with_paq) for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j].n, 0.0);
            vector<double> I(n), A1(n), W0(n);
            for (int j = 0; j < n; j++) {
                int z = cfg.Z[j];
                I[j] = pow(2.0, cfg.ibase - (z % 11));
                A1[j] = pow(0.9, z) * cfg.a1c;
                W0[j] = j / cfg.w0d;
            }
            double wts[10][64]; bool init[10] = {};
            double lg[64]; int ix[64];

            // Features into hidden layer (computed per node + sibling):
            // 4 positions * 26 chars = 104, plus 26 shared-pos chars, plus 4*26 bigram hashes? Let's start clean:
            // Inputs per node: pos0(26), pos1(26), pos2(26), pos3(26), depth(5), prev_siblings(26), k(min(k,6))
            // Actually even better: hidden h[H] = tanh(bias[depth] + sum_{p<d} E_pos[p][s[p]] + E_rel[d-1-p][s[p]] + sum_{pj<ci, b=1} E_sib[pj])
            // Output for (depth, c): logit = U[depth*26 + c] . h + b_out[depth*26 + c]
            mt19937 rng(42);
            normal_distribution<double> nd(0.0, 0.15);
            const int IN_POS = 4 * 26;       // 0..103: absolute pos
            const int IN_REL = 4 * 26;       // 104..207: relative pos from end
            const int IN_SIB = 26;           // 208..233: earlier children
            const int IN_DEPTH = 5;          // 234..238
            const int IN_K = 2;              // 239..240 (!k, k>0)
            const int TOT_IN = IN_POS + IN_REL + IN_SIB + IN_DEPTH + IN_K;
            vector<double> E(TOT_IN * H), E_g2(TOT_IN * H, 1e-3);
            vector<double> U(5 * 26 * H), U_g2(5 * 26 * H, 1e-3);
            vector<double> B_out(5 * 26, 0.0), B_g2(5 * 26, 1e-3);
            for (auto& v : E) v = nd(rng);
            for (auto& v : U) v = nd(rng) * 0.5;

            vector<double> h(H), dh(H);
            int feats_in[40];
            double bits = 0.0;
            for (size_t i = 0; i < D.size(); i++) {
                const auto& d = D[i];
                double logt = 0.0;
                double* w = nullptr;
                if (with_paq) {
                    int sk = d.depth * 2 + (d.k == 0 ? 1 : 0);
                    if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
                    w = wts[sk];
                    for (int j = 0; j < n; j++) {
                        int k = cols[j].id[i]; ix[j] = k;
                        double y = (cnt[j][k] * I[j] + 0.2) / (cnt[j][k + 1] + A1[j]);
                        lg[j] = 1.0 - pow(y, -cfg.eps);
                        logt += w[j] * log(y);
                    }
                }
                int nf = 0;
                for (int p = 0; p < d.depth; p++) {
                    int ch = d.s[p] - 'a';
                    feats_in[nf++] = p * 26 + ch;
                    feats_in[nf++] = IN_POS + (d.depth - 1 - p) * 26 + ch;
                }
                uint32_t m = d.sib_mask;
                for (int pj = 0; pj < d.ci; pj++) if ((m >> pj) & 1) feats_in[nf++] = IN_POS + IN_REL + pj;
                feats_in[nf++] = IN_POS + IN_REL + IN_SIB + d.depth;
                feats_in[nf++] = IN_POS + IN_REL + IN_SIB + IN_DEPTH + (d.k == 0 ? 0 : 1);

                for (int k = 0; k < H; k++) {
                    double s = 0.0;
                    for (int f = 0; f < nf; f++) s += E[feats_in[f] * H + k];
                    h[k] = tanh(s);
                }
                int oi = d.depth * 26 + d.ci;
                double nn_logit = B_out[oi];
                for (int k = 0; k < H; k++) nn_logit += U[oi * H + k] * h[k];

                double p = 1.0 / (1.0 + exp(logt - nn_logit));
                int b = d.b;
                bits -= log2(b ? p : 1.0 - p);

                if (with_paq) {
                    double er = (b - p) / cfg.lr;
                    for (int j = 0; j < n; j++) { w[j] -= er * lg[j]; cnt[j][ix[j] + b] += 1.0; }
                }
                // Adagrad update on NN
                double g = (b - p);
                B_g2[oi] += g * g;
                B_out[oi] += nlr * g / sqrt(B_g2[oi]);
                for (int k = 0; k < H; k++) {
                    double gu = g * h[k];
                    double uval = U[oi * H + k];
                    U_g2[oi * H + k] += gu * gu;
                    U[oi * H + k] += nlr * gu / sqrt(U_g2[oi * H + k]);
                    dh[k] = g * uval * (1.0 - h[k] * h[k]);
                }
                for (int f = 0; f < nf; f++) {
                    int base = feats_in[f] * H;
                    for (int k = 0; k < H; k++) {
                        double ge = dh[k];
                        E_g2[base + k] += ge * ge;
                        E[base + k] += nlr * ge / sqrt(E_g2[base + k]);
                    }
                }
            }
            cout << "  H=" << H << " nlr=" << nlr << " -> " << fixed << setprecision(2) << bits / log2(144.0) << endl;
        }
    }
}

// Test 3: 2nd-stage APM / SSE on top of PAQ logit
void test_apm(const vector<double>& logits) {
    cout << "\n=== TEST 3: 2nd-stage APM/SSE on PAQ logit ===" << endl;
    // Contexts: 0: depth*2+!k (10), 1: depth*26+ci (130), 2: depth*2+V(c) (10), 3: depth*2+prev_b (10), 4: depth*4+!k*2+V(c) (20)
    for (int ctx_mode = 0; ctx_mode < 5; ctx_mode++) {
        int nctx = (ctx_mode == 1) ? 130 : (ctx_mode == 4 ? 20 : 10);
        int NB = 32;
        for (double alpha : {0.03, 0.06, 0.12}) {
            vector<double> apm(nctx * (NB + 1));
            for (int c = 0; c < nctx; c++) {
                for (int b = 0; b <= NB; b++) {
                    double x = -8.0 + 16.0 * b / NB; // logit = -log(t)
                    apm[c * (NB + 1) + b] = 1.0 / (1.0 + exp(-x));
                }
            }
            double bits = 0.0;
            for (size_t i = 0; i < D.size(); i++) {
                const auto& d = D[i];
                int ctx = 0;
                if (ctx_mode == 0) ctx = d.depth * 2 + (d.k == 0);
                else if (ctx_mode == 1) ctx = d.depth * 26 + d.ci;
                else if (ctx_mode == 2) ctx = d.depth * 2 + js_vowel(d.c);
                else if (ctx_mode == 3) ctx = d.depth * 2 + d.prev_b;
                else if (ctx_mode == 4) ctx = d.depth * 4 + (d.k == 0) * 2 + js_vowel(d.c);

                double x = -logits[i]; // log(p/(1-p))
                double pos = (x + 8.0) / 16.0 * NB;
                if (pos < 0) pos = 0;
                if (pos > NB - 1e-9) pos = NB - 1e-9;
                int idx = (int)pos;
                double frac = pos - idx;
                int base = ctx * (NB + 1) + idx;
                double p = apm[base] * (1.0 - frac) + apm[base + 1] * frac;
                if (p < 1e-6) p = 1e-6;
                if (p > 1 - 1e-6) p = 1 - 1e-6;
                int b = D[i].b;
                bits -= log2(b ? p : 1.0 - p);
                apm[base] += (b - apm[base]) * alpha * (1.0 - frac);
                apm[base + 1] += (b - apm[base + 1]) * alpha * frac;
            }
            cout << "  ctx_mode=" << ctx_mode << " alpha=" << alpha << " -> " << fixed << setprecision(2) << bits / log2(144.0) << endl;
        }
    }
}

// Test 4: Finer Letter Classes (replacing binary vowel class in existing 29 features!)
void test_classes(const ModelCfg& cfg) {
    cout << "\n=== TEST 4: Finer Letter Classes (same 29 features!) ===" << endl;
    auto run_cls = [&](const string& name, function<int(int)> fn) {
        vector<Col> cols;
        for (const auto& f : cfg.feats) cols.push_back(make_col(f, fn));
        double c = eval_base(cfg, cols);
        cout << "  " << setw(28) << left << name << " -> " << fixed << setprecision(2) << c << endl;
    };
    run_cls("binary V (baseline)", js_vowel);
    run_cls("Y_idx / 8 (4 buckets)", [](int x){ return x < 0 ? 0 : yidx[x] / 8; });
    run_cls("Y_idx / 6 (5 buckets)", [](int x){ return x < 0 ? 0 : yidx[x] / 6; });
    run_cls("Y_idx / 9 (3 buckets)", [](int x){ return x < 0 ? 0 : yidx[x] / 9; });
    run_cls("Y_idx < 6 ? 0 : < 14 ? 1 : 2", [](int x){ return x < 0 ? 0 : (yidx[x] < 6 ? 0 : yidx[x] < 14 ? 1 : 2); });
    run_cls("Y_idx < 6 ? 0 : < 16 ? 1 : 2", [](int x){ return x < 0 ? 0 : (yidx[x] < 6 ? 0 : yidx[x] < 16 ? 1 : 2); });
    // Phonetic 3-class: vowels aeiouy, sonorants lrmnw, obstruents rest
    run_cls("phonetic 3-cls (V/son/obs)", [](int x){
        if (x < 0) return 0;
        string v = "aeiouy", s = "lrnwm";
        if (v.find((char)x) != string::npos) return 0;
        if (s.find((char)x) != string::npos) return 1;
        return 2;
    });
    // Phonetic 4-class: V / son(lrnmw) / sib+cor(stdcz) / rest(pbkgfhvjxq)
    run_cls("phonetic 4-cls (V/son/cor/r)", [](int x){
        if (x < 0) return 0;
        string v = "aeiouy", s = "lrnmw", c = "stdcz";
        if (v.find((char)x) != string::npos) return 0;
        if (s.find((char)x) != string::npos) return 1;
        if (c.find((char)x) != string::npos) return 2;
        return 3;
    });
}

// Test 5: Extra single contexts added on top of baseline 29 features
void test_extra_contexts(const ModelCfg& cfg, const vector<Col>& base_cols) {
    cout << "\n=== TEST 5: Extra Contexts Added to Baseline 29 ===" << endl;
    auto eval_plus = [&](const string& name, function<string(const Dec&)> keyfn) {
        Col extra;
        extra.id.resize(D.size());
        unordered_map<string, int> mp;
        for (size_t i = 0; i < D.size(); i++) {
            string k = keyfn(D[i]);
            auto it = mp.find(k);
            int id = (it == mp.end()) ? (mp[k] = (int)mp.size()) : it->second;
            extra.id[i] = id * 2;
        }
        extra.n = (int)mp.size();
        vector<Col> cols = base_cols;
        cols.push_back(extra);
        double best = 1e9;
        int bestz = 0;
        for (int z : {22, 44, 57, 68, 80, 95, 110}) {
            ModelCfg c2 = cfg;
            c2.Z.push_back(z);
            double v = eval_base(c2, cols);
            if (v < best) { best = v; bestz = z; }
        }
        cout << "  +" << setw(32) << left << name << " -> " << fixed << setprecision(2) << best << " (delta " << (best - 9420.11) << ", z=" << bestz << ")" << endl;
    };

    // Depth-independent n-grams (shared across all depths!)
    eval_plus("di_2gram(s[-1],c)", [](const Dec& d){
        if (d.depth == 0) return string("0");
        return string(1, d.s.back()) + (char)d.c;
    });
    eval_plus("di_3gram(s[-2:],c)", [](const Dec& d){
        if (d.depth < 2) return string("0");
        return d.s.substr(d.depth - 2) + (char)d.c;
    });
    eval_plus("di_4gram(s[-3:],c)", [](const Dec& d){
        if (d.depth < 3) return string("0");
        return d.s.substr(d.depth - 3) + (char)d.c;
    });
    // Repeat features
    eval_plus("double(depth,c,s[-1]==c)", [](const Dec& d){
        return to_string(d.depth) + (char)d.c + (d.depth > 0 && d.s.back() == d.c ? "1" : "0");
    });
    eval_plus("in_s(depth,c,s.has(c))", [](const Dec& d){
        return to_string(d.depth) + (char)d.c + (d.s.find((char)d.c) != string::npos ? "1" : "0");
    });
    eval_plus("triple(depth,s[-2]==s[-1],s[-1]==c)", [](const Dec& d){
        int a = (d.depth >= 2 && d.s[d.depth-2] == d.s[d.depth-1]);
        int b = (d.depth >= 1 && d.s.back() == d.c);
        return to_string(d.depth) + (char)d.c + to_string(a*2+b);
    });
    eval_plus("sib_has_s(depth,c,has_s)", [](const Dec& d){
        int hs = (d.sib_mask >> yidx['s']) & 1;
        return to_string(d.depth) + (char)d.c + to_string(hs);
    });
    eval_plus("sib_has_e_a_y_s(depth,c,mask4)", [](const Dec& d){
        int m = (((d.sib_mask >> yidx['e']) & 1) << 3)
              | (((d.sib_mask >> yidx['a']) & 1) << 2)
              | (((d.sib_mask >> yidx['y']) & 1) << 1)
              | ((d.sib_mask >> yidx['s']) & 1);
        return to_string(d.depth) + (char)d.c + to_string(m);
    });
    eval_plus("sib_top8_mask(depth,c,m&255)", [](const Dec& d){
        return to_string(d.depth) + (char)d.c + to_string(d.sib_mask & 255);
    });
    eval_plus("vowel_cnt(depth,c,vcnt)", [](const Dec& d){
        int vc = 0; for (char ch : d.s) vc += js_vowel((unsigned char)ch);
        return to_string(d.depth) + (char)d.c + to_string(vc);
    });
    // DFS-visible sh1: has(s[1:]+c) when Y_idx(s[1]) < Y_idx(s[0])
    eval_plus("dfs_sh1(depth,c,has(s[1:]+c))", [](const Dec& d){
        if (d.depth < 2) return string("0");
        int vis = (yidx[(unsigned char)d.s[1]] < yidx[(unsigned char)d.s[0]]);
        int h = vis ? (int)pre[d.depth].count(d.s.substr(1) + (char)d.c) : 2;
        return to_string(d.depth) + (char)d.c + to_string(h);
    });
    eval_plus("bfs_sh1(depth,c,has(s[1:]+c))", [](const Dec& d){
        if (d.depth < 1) return string("0");
        int h = (int)pre[d.depth].count(d.s.substr(1) + (char)d.c);
        return to_string(d.depth) + (char)d.c + to_string(h);
    });
    // BFS: is s[0]+s[1]+s[2]+c a prefix? (skip p3!)
    eval_plus("bfs_skip_last(depth,c,has(s[:-1]+c))", [](const Dec& d){
        if (d.depth < 1) return string("0");
        int h = (int)pre[d.depth].count(d.s.substr(0, d.depth - 1) + (char)d.c);
        return to_string(d.depth) + (char)d.c + to_string(h);
    });
    // Wait: is s[:-1]+c ALREADY visible in DFS if Y_idx(c) < Y_idx(s.back())? Let's check BOTH!
    eval_plus("dfs_skip_last(depth,c,has(s[:-1]+c))", [](const Dec& d){
        if (d.depth < 1) return string("0");
        int vis = (d.ci < yidx[(unsigned char)d.s.back()]);
        int h = vis ? (int)pre[d.depth].count(d.s.substr(0, d.depth - 1) + (char)d.c) : 2;
        return to_string(d.depth) + (char)d.c + to_string(h);
    });
    // Phonetic 4-class (c, p1_4, p2_4, p3_4)
    auto ph4 = [](char ch) -> char {
        if (string("aeiouy").find(ch) != string::npos) return '0';
        if (string("lrnmw").find(ch) != string::npos) return '1';
        if (string("stdcz").find(ch) != string::npos) return '2';
        return '3';
    };
    eval_plus("ph4(c,p0..p3)", [&](const Dec& d){
        string k = string(1, (char)d.c);
        for (char ch : d.s) k += ph4(ch);
        return k;
    });
    eval_plus("ph4(c,p1,p2,p3_exact)", [&](const Dec& d){
        string k = string(1, (char)d.c);
        if (d.depth > 0) k += d.s.back();
        for (int p = 0; p < d.depth - 1; p++) k += ph4(d.s[p]);
        return k;
    });
}

// Test 6: Additive Hierarchical Mixer Weights + Adaptive Optimizer on PAQ
void test_mixer_variants(const ModelCfg& cfg, const vector<Col>& cols) {
    cout << "\n=== TEST 6: Mixer Variants (Additive Weights, Adam/RMSProp, Dual n0/n1 weights) ===" << endl;
    int n = (int)cols.size();
    vector<double> I(n), A1(n), W0(n);
    for (int j = 0; j < n; j++) {
        int z = cfg.Z[j];
        I[j] = pow(2.0, cfg.ibase - (z % 11));
        A1[j] = pow(0.9, z) * cfg.a1c;
        W0[j] = j / cfg.w0d;
    }

    // 6a: Additive fine weight sets: w = w_base[depth*2 + !k] + w_fine[fine_ctx]
    for (int fmode : {0, 1, 2, 3}) { // 0: depth*26+ci, 1: depth*2+V(c), 2: depth*4+min(k,3), 3: depth*26+s_last
        for (double flr : {100.0, 200.0, 400.0}) {
            vector<vector<double>> cnt(n);
            for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j].n, 0.0);
            double wts[10][64]; bool init[10] = {};
            int nf = (fmode == 0 || fmode == 3) ? 130 : (fmode == 1 ? 10 : 20);
            vector<array<double, 64>> wf(nf);
            for (auto& a : wf) a.fill(0.0);
            double lg[64]; int ix[64];
            double bits = 0.0;
            for (size_t i = 0; i < D.size(); i++) {
                const auto& d = D[i];
                int sk = d.depth * 2 + (d.k == 0);
                if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
                int fk = 0;
                if (fmode == 0) fk = d.depth * 26 + d.ci;
                else if (fmode == 1) fk = d.depth * 2 + js_vowel(d.c);
                else if (fmode == 2) fk = d.depth * 4 + min(d.k, 3);
                else if (fmode == 3) fk = d.depth * 26 + (d.depth ? yidx[(unsigned char)d.s.back()] : 0);

                double t = 1.0;
                for (int j = 0; j < n; j++) {
                    int k = cols[j].id[i]; ix[j] = k;
                    double y = (cnt[j][k] * I[j] + 0.2) / (cnt[j][k + 1] + A1[j]);
                    lg[j] = 1.0 - pow(y, -cfg.eps);
                    t *= pow(y, wts[sk][j] + wf[fk][j]);
                }
                double p = 1.0 / (1.0 + t);
                int b = d.b;
                bits -= log2(b ? p : 1.0 - p);
                double er = (b - p) / cfg.lr;
                double fer = (b - p) / flr;
                for (int j = 0; j < n; j++) {
                    wts[sk][j] -= er * lg[j];
                    wf[fk][j] -= fer * lg[j];
                    cnt[j][ix[j] + b] += 1.0;
                }
            }
            cout << "  add_wt fmode=" << fmode << " flr=" << flr << " -> " << fixed << setprecision(2) << bits / log2(144.0) << endl;
        }
    }

    // 6b: Dual weights: separate weights for log(n0*I + 0.2) and log(n1 + A1)
    for (double dlr : {400.0, 600.0, 800.0}) {
        vector<vector<double>> cnt(n);
        for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j].n, 0.0);
        double w0[10][64], w1[10][64]; bool init[10] = {};
        double l0[64], l1[64]; int ix[64];
        double bits = 0.0;
        for (size_t i = 0; i < D.size(); i++) {
            const auto& d = D[i];
            int sk = d.depth * 2 + (d.k == 0);
            if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) { w0[sk][j] = W0[j]; w1[sk][j] = W0[j]; } }
            double logt = 0.0;
            for (int j = 0; j < n; j++) {
                int k = cols[j].id[i]; ix[j] = k;
                l0[j] = log(cnt[j][k] * I[j] + 0.2);
                l1[j] = log(cnt[j][k + 1] + A1[j]);
                logt += w0[sk][j] * l0[j] - w1[sk][j] * l1[j];
            }
            double p = 1.0 / (1.0 + exp(logt));
            int b = d.b;
            bits -= log2(b ? p : 1.0 - p);
            double er = (b - p) / dlr;
            for (int j = 0; j < n; j++) {
                w0[sk][j] -= er * l0[j];
                w1[sk][j] += er * l1[j];
                cnt[j][ix[j] + b] += 1.0;
            }
        }
        cout << "  dual_n0_n1 dlr=" << dlr << " -> " << fixed << setprecision(2) << bits / log2(144.0) << endl;
    }

    // 6c: Adaptive per-weight-set learning rate (decaying with step count t: lr0 / sqrt(1 + t/T) or 1/lr + 1/(c0+c1*t))
    for (double eta : {0.08, 0.15, 0.3}) {
        vector<vector<double>> cnt(n);
        for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j].n, 0.0);
        double wts[10][64], g2[10][64]; bool init[10] = {};
        double lg[64]; int ix[64];
        double bits = 0.0;
        for (size_t i = 0; i < D.size(); i++) {
            const auto& d = D[i];
            int sk = d.depth * 2 + (d.k == 0);
            if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) { wts[sk][j] = W0[j]; g2[sk][j] = 1.0; } }
            double t = 1.0;
            for (int j = 0; j < n; j++) {
                int k = cols[j].id[i]; ix[j] = k;
                double y = (cnt[j][k] * I[j] + 0.2) / (cnt[j][k + 1] + A1[j]);
                lg[j] = 1.0 - pow(y, -cfg.eps);
                t *= pow(y, wts[sk][j]);
            }
            double p = 1.0 / (1.0 + t);
            int b = d.b;
            bits -= log2(b ? p : 1.0 - p);
            for (int j = 0; j < n; j++) {
                double g = (b - p) * lg[j];
                g2[sk][j] += g * g;
                wts[sk][j] -= eta * g / sqrt(g2[sk][j]);
                cnt[j][ix[j] + b] += 1.0;
            }
        }
        cout << "  adagrad_mixer eta=" << eta << " -> " << fixed << setprecision(2) << bits / log2(144.0) << endl;
    }
}

int main() {
    ifstream f("wordle/wordle.txt");
    string w;
    while (f >> w) {
        words.push_back(w);
        for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l));
    }
    build_decisions(Y_str);
    cout << "Loaded " << words.size() << " words, " << D.size() << " decisions." << endl;

    ModelCfg cfg;
    vector<Col> base_cols;
    for (const auto& feat : cfg.feats) base_cols.push_back(make_col(feat, js_vowel));

    vector<double> logits;
    auto t0 = chrono::steady_clock::now();
    double base = eval_base(cfg, base_cols, &logits);
    auto t1 = chrono::steady_clock::now();
    cout << "Baseline (exact ri2.st.json): " << fixed << setprecision(5) << base
         << " B (" << chrono::duration_cast<chrono::milliseconds>(t1 - t0).count() << " ms)" << endl;

    test_sibling_linear(cfg, base_cols);
    test_online_nn(cfg, base_cols, false);
    test_online_nn(cfg, base_cols, true);
    test_apm(logits);
    test_classes(cfg);
    test_extra_contexts(cfg, base_cols);
    test_mixer_variants(cfg, base_cols);
    return 0;
}
