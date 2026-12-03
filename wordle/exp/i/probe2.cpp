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
    uint32_t sib_mask;
    int prev_b;
    int has_more; // 1 if there is another child after ci in this node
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
        int last_child = -1;
        for (int ci = 0; ci < 26; ci++) if (pre[d + 1].count(s + Y[ci])) last_child = ci;
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci];
            string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            int hm = (ci < last_child) ? 1 : 0;
            D.push_back({s, c, q, k, b, d, ci, mask, last_b, hm});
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

// Exact JS: Y.search(x) < 6 -> for undefined: Y.search(undefined) == 0 < 6 == true!
// For number k: Y.search(k) == -1 < 6 == true!
// For char x: yidx[x] < 6!
int js_vowel(int x) {
    if (x < 0) return 1;
    return yidx[x] < 6 ? 1 : 0;
}

Col make_col_exact(const string& sp) {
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
                if (j == 1 && x == -1) key += ""; // JS [undefined]+'' is ""! Wait: in fr.js `key += undefined + ','` -> "undefined,"!
                // Wait: in entry.tmpl.js `[q,...].map(...)` -> undefined becomes "" when joined by `,`!
                // Wait: in fr.js `key += (g==0?x:...) + ','` -> `undefined + ','` is `"undefined,"`, which is distinct from any letter!
                // Let's make sure undefined is distinct from ""!
                if (j == 1 && x == -1) key += "U";
                else if (j == 2) key += to_string(x);
                else key += (char)x;
            } else if (g == 1) {
                if (j == 1 && x == -1) key += "1"; // Y.search(undefined) == 0 < 6 -> true!
                else if (j == 2) key += "1";       // Y.search(num) == -1 < 6 -> true!
                else key += (yidx[x] < 6 ? "1" : "0");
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

Col make_custom_col(function<string(const Dec&)> fn) {
    Col col;
    col.id.resize(D.size());
    unordered_map<string, int> mp;
    mp.reserve(8192);
    for (size_t i = 0; i < D.size(); i++) {
        string k = fn(D[i]);
        auto it = mp.find(k);
        int id;
        if (it == mp.end()) { id = (int)mp.size(); mp.emplace(k, id); }
        else id = it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size();
    return col;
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

int main() {
    ifstream f("wordle/wordle.txt");
    string w;
    while (f >> w) {
        words.push_back(w);
        for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l));
    }
    build_decisions(Y_str);

    ModelCfg cfg;
    vector<Col> base_cols;
    for (const auto& feat : cfg.feats) base_cols.push_back(make_col_exact(feat));

    vector<double> base_logits;
    double base = eval_base(cfg, base_cols, &base_logits);
    cout << "EXACT BASELINE (should be 9420.11459): " << fixed << setprecision(5) << base << endl;

    // === PROBE A: Depth-Independent (Right-Aligned) Contexts ===
    cout << "\n=== PROBE A: Depth-Independent Right-Aligned Contexts ===" << endl;
    auto test_di_list = [&](const string& name, vector<pair<function<string(const Dec&)>, int>> extras) {
        vector<Col> cols = base_cols;
        ModelCfg c2 = cfg;
        for (auto& [fn, z] : extras) {
            cols.push_back(make_custom_col(fn));
            c2.Z.push_back(z);
        }
        double v = eval_base(c2, cols);
        cout << "  " << setw(42) << left << name << " -> " << fixed << setprecision(2) << v << " (delta " << (v - base) << ")" << endl;
    };

    auto fn_di2 = [](const Dec& d){ return d.depth < 1 ? string("0") : string(1, d.s.back()) + (char)d.c; };
    auto fn_di3 = [](const Dec& d){ return d.depth < 2 ? string("0") : d.s.substr(d.depth-2) + (char)d.c; };
    auto fn_di4 = [](const Dec& d){ return d.depth < 3 ? string("0") : d.s.substr(d.depth-3) + (char)d.c; };
    auto fn_di2v = [](const Dec& d){ return d.depth < 2 ? string("0") : string(1, js_vowel((unsigned char)d.s[d.depth-2])+'0') + d.s.back() + (char)d.c; };
    auto fn_di3v = [](const Dec& d){ return d.depth < 3 ? string("0") : string(1, js_vowel((unsigned char)d.s[d.depth-3])+'0') + d.s.substr(d.depth-2) + (char)d.c; };
    auto fn_di2_q = [](const Dec& d){ return d.depth < 1 ? string("0") : string(1, d.s.back()) + (char)d.c + (d.q<0?'U':(char)d.q); };
    auto fn_di2_qv = [](const Dec& d){ return d.depth < 1 ? string("0") : string(1, d.s.back()) + (char)d.c + (char)(js_vowel(d.q)+'0'); };
    auto fn_di3_qv = [](const Dec& d){ return d.depth < 2 ? string("0") : d.s.substr(d.depth-2) + (char)d.c + (char)(js_vowel(d.q)+'0'); };
    auto fn_di_noc2 = [](const Dec& d){ return d.depth < 2 ? string("0") : d.s.substr(d.depth-2); };
    auto fn_di_noc3 = [](const Dec& d){ return d.depth < 3 ? string("0") : d.s.substr(d.depth-3); };
    auto fn_di_cv2 = [](const Dec& d){ return d.depth < 2 ? string("0") : d.s.substr(d.depth-2) + (char)(js_vowel(d.c)+'0'); };
    auto fn_di_skip1 = [](const Dec& d){ return d.depth < 2 ? string("0") : string(1, d.s[d.depth-2]) + (char)d.c; }; // (prev2, c)
    auto fn_di_skip1v = [](const Dec& d){ return d.depth < 2 ? string("0") : string(1, d.s[d.depth-2]) + (char)(js_vowel((unsigned char)d.s.back())+'0') + (char)d.c; };

    test_di_list("+di2(prev1,c)", {{fn_di2, 95}});
    test_di_list("+di3(prev2,prev1,c)", {{fn_di3, 95}});
    test_di_list("+di4(prev3,prev2,prev1,c)", {{fn_di4, 80}});
    test_di_list("+di2v(V(prev2),prev1,c)", {{fn_di2v, 80}});
    test_di_list("+di3v(V(prev3),prev2,prev1,c)", {{fn_di3v, 80}});
    test_di_list("+di2_q(q,prev1,c)", {{fn_di2_q, 80}});
    test_di_list("+di2_qv(V(q),prev1,c)", {{fn_di2_qv, 80}});
    test_di_list("+di3_qv(V(q),prev2,prev1,c)", {{fn_di3_qv, 80}});
    test_di_list("+di_noc2(prev2,prev1)", {{fn_di_noc2, 80}});
    test_di_list("+di_noc3(prev3,prev2,prev1)", {{fn_di_noc3, 80}});
    test_di_list("+di_cv2(prev2,prev1,V(c))", {{fn_di_cv2, 80}});
    test_di_list("+di_skip1(prev2,c)", {{fn_di_skip1, 80}});
    test_di_list("+di_skip1v(prev2,V(prev1),c)", {{fn_di_skip1v, 80}});
    test_di_list("+di2 + di3", {{fn_di2, 95}, {fn_di3, 95}});
    test_di_list("+di2 + di3 + di2v + di3v", {{fn_di2, 95}, {fn_di3, 95}, {fn_di2v, 80}, {fn_di3v, 80}});
    test_di_list("+di2+di3+di2v+di3v+di4+di_skip1v+di_cv2", {
        {fn_di2, 95}, {fn_di3, 95}, {fn_di2v, 80}, {fn_di3v, 80}, {fn_di4, 80}, {fn_di_skip1v, 80}, {fn_di_cv2, 80}
    });
    test_di_list("+ALL 11 di features", {
        {fn_di2, 95}, {fn_di3, 95}, {fn_di4, 80}, {fn_di2v, 80}, {fn_di3v, 80},
        {fn_di2_q, 80}, {fn_di2_qv, 80}, {fn_di3_qv, 80}, {fn_di_noc2, 80}, {fn_di_cv2, 80}, {fn_di_skip1v, 80}
    });

    // === PROBE B: Sibling-Bitmap (small slr & count-based pairwise) ===
    cout << "\n=== PROBE B: Sibling-Bitmap Predictor (small slr & count-based) ===" << endl;
    for (double slr : {0.001, 0.003, 0.006, 0.01}) {
        int n = (int)base_cols.size();
        vector<vector<double>> cnt(n);
        for (int j = 0; j < n; j++) cnt[j].assign(2 * base_cols[j].n, 0.0);
        vector<double> I(n), A1(n), W0(n);
        for (int j = 0; j < n; j++) {
            int z = cfg.Z[j];
            I[j] = pow(2.0, cfg.ibase - (z % 11));
            A1[j] = pow(0.9, z) * cfg.a1c;
            W0[j] = j / cfg.w0d;
        }
        double wts[10][64]; bool init[10] = {};
        double lg[64]; int ix[64];
        vector<vector<array<double, 27>>> W(5, vector<array<double, 27>>(26));
        for (auto& a : W) for (auto& b : a) b.fill(0.0);
        double bits = 0.0;
        for (size_t i = 0; i < D.size(); i++) {
            int sk = D[i].depth * 2 + (D[i].k == 0);
            if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
            double* w = wts[sk];
            double logt = 0.0;
            for (int j = 0; j < n; j++) {
                int k = base_cols[j].id[i]; ix[j] = k;
                double y = (cnt[j][k] * I[j] + 0.2) / (cnt[j][k + 1] + A1[j]);
                lg[j] = 1.0 - pow(y, -cfg.eps);
                logt += w[j] * log(y);
            }
            int ci = D[i].ci, dp = D[i].depth;
            uint32_t m = D[i].sib_mask;
            double s_logit = W[dp][ci][26];
            for (int pj = 0; pj < ci; pj++) if ((m >> pj) & 1) s_logit += W[dp][ci][pj];
            double p = 1.0 / (1.0 + exp(logt - s_logit));
            int b = D[i].b;
            bits -= log2(b ? p : 1.0 - p);
            double er = (b - p) / cfg.lr;
            for (int j = 0; j < n; j++) { w[j] -= er * lg[j]; cnt[j][ix[j] + b] += 1.0; }
            double ser = (b - p) * slr;
            W[dp][ci][26] += ser;
            for (int pj = 0; pj < ci; pj++) if ((m >> pj) & 1) W[dp][ci][pj] += ser;
        }
        cout << "  sib_linear slr=" << slr << " -> " << fixed << setprecision(2) << bits / log2(144.0) << " (delta " << (bits/log2(144.0) - base) << ")" << endl;
    }

    // Count-based pairwise sibling average (all earlier children j -> c at depth d) as an extra mixer input!
    for (int mode : {0, 1}) { // 0: sum of log ratios / k, 1: sum of log ratios
        int n = (int)base_cols.size();
        vector<vector<double>> cnt(n);
        for (int j = 0; j < n; j++) cnt[j].assign(2 * base_cols[j].n, 0.0);
        vector<double> I(n), A1(n), W0(n);
        for (int j = 0; j < n; j++) {
            int z = cfg.Z[j];
            I[j] = pow(2.0, cfg.ibase - (z % 11));
            A1[j] = pow(0.9, z) * cfg.a1c;
            W0[j] = j / cfg.w0d;
        }
        double wts[10][64]; bool init[10] = {};
        double lg[64]; int ix[64];
        // pair_cnt[depth][pj][ci][0/1]
        vector<double> pcnt(5 * 26 * 26 * 2, 0.0);
        double sw[10] = {};
        double bits = 0.0;
        for (size_t i = 0; i < D.size(); i++) {
            const auto& d = D[i];
            int sk = d.depth * 2 + (d.k == 0);
            if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
            double* w = wts[sk];
            double logt = 0.0;
            for (int j = 0; j < n; j++) {
                int k = base_cols[j].id[i]; ix[j] = k;
                double y = (cnt[j][k] * I[j] + 0.2) / (cnt[j][k + 1] + A1[j]);
                lg[j] = 1.0 - pow(y, -cfg.eps);
                logt += w[j] * log(y);
            }
            double s_feat = 0.0;
            if (d.k > 0) {
                for (int pj = 0; pj < d.ci; pj++) if ((d.sib_mask >> pj) & 1) {
                    int idx = ((d.depth * 26 + pj) * 26 + d.ci) * 2;
                    double y = (pcnt[idx] * 0.25 + 0.2) / (pcnt[idx + 1] + 0.5);
                    s_feat += log(y);
                }
                if (mode == 0) s_feat /= d.k;
            }
            logt += sw[sk] * s_feat;
            double p = 1.0 / (1.0 + exp(logt));
            int b = d.b;
            bits -= log2(b ? p : 1.0 - p);
            double er = (b - p) / cfg.lr;
            for (int j = 0; j < n; j++) { w[j] -= er * lg[j]; cnt[j][ix[j] + b] += 1.0; }
            sw[sk] -= (b - p) * s_feat / 500.0;
            for (int pj = 0; pj < d.ci; pj++) if ((d.sib_mask >> pj) & 1) {
                int idx = ((d.depth * 26 + pj) * 26 + d.ci) * 2;
                pcnt[idx + b] += 1.0;
            }
        }
        cout << "  sib_pair_cnt mode=" << mode << " -> " << fixed << setprecision(2) << bits / log2(144.0) << " (delta " << (bits/log2(144.0) - base) << ")" << endl;
    }

    // === PROBE C: Online Char-Embedding Bilinear/MLP + PAQ (zero-init U, small lr) ===
    cout << "\n=== PROBE C: Online NN + PAQ (zero-init U, small lr) ===" << endl;
    for (int H : {16, 32}) {
        for (double nlr : {0.002, 0.005, 0.01}) {
            int n = (int)base_cols.size();
            vector<vector<double>> cnt(n);
            for (int j = 0; j < n; j++) cnt[j].assign(2 * base_cols[j].n, 0.0);
            vector<double> I(n), A1(n), W0(n);
            for (int j = 0; j < n; j++) {
                int z = cfg.Z[j];
                I[j] = pow(2.0, cfg.ibase - (z % 11));
                A1[j] = pow(0.9, z) * cfg.a1c;
                W0[j] = j / cfg.w0d;
            }
            double wts[10][64]; bool init[10] = {};
            double lg[64]; int ix[64];

            mt19937 rng(42);
            normal_distribution<double> nd(0.0, 0.1);
            const int TOT_IN = 4 * 26 + 4 * 26 + 26 + 5 + 2;
            vector<double> E(TOT_IN * H), U(5 * 26 * H, 0.0);
            vector<double> E_g2(TOT_IN * H, 1.0), U_g2(5 * 26 * H, 1.0);
            for (auto& v : E) v = nd(rng);
            vector<double> h(H), dh(H);
            int feats_in[40];
            double bits = 0.0;
            for (size_t i = 0; i < D.size(); i++) {
                const auto& d = D[i];
                int sk = d.depth * 2 + (d.k == 0);
                if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
                double* w = wts[sk];
                double logt = 0.0;
                for (int j = 0; j < n; j++) {
                    int k = base_cols[j].id[i]; ix[j] = k;
                    double y = (cnt[j][k] * I[j] + 0.2) / (cnt[j][k + 1] + A1[j]);
                    lg[j] = 1.0 - pow(y, -cfg.eps);
                    logt += w[j] * log(y);
                }
                int nf = 0;
                for (int p = 0; p < d.depth; p++) {
                    int ch = d.s[p] - 'a';
                    feats_in[nf++] = p * 26 + ch;
                    feats_in[nf++] = 104 + (d.depth - 1 - p) * 26 + ch;
                }
                for (int pj = 0; pj < d.ci; pj++) if ((d.sib_mask >> pj) & 1) feats_in[nf++] = 208 + pj;
                feats_in[nf++] = 234 + d.depth;
                feats_in[nf++] = 239 + (d.k == 0 ? 0 : 1);
                for (int k = 0; k < H; k++) {
                    double s = 0.0;
                    for (int f = 0; f < nf; f++) s += E[feats_in[f] * H + k];
                    h[k] = tanh(s);
                }
                int oi = d.depth * 26 + d.ci;
                double nn_logit = 0.0;
                for (int k = 0; k < H; k++) nn_logit += U[oi * H + k] * h[k];
                double p = 1.0 / (1.0 + exp(logt - nn_logit));
                int b = d.b;
                bits -= log2(b ? p : 1.0 - p);
                double er = (b - p) / cfg.lr;
                for (int j = 0; j < n; j++) { w[j] -= er * lg[j]; cnt[j][ix[j] + b] += 1.0; }
                double g = (b - p);
                for (int k = 0; k < H; k++) {
                    double gu = g * h[k];
                    double uval = U[oi * H + k];
                    U_g2[oi * H + k] += gu * gu;
                    U[oi * H + k] += nlr * gu / sqrt(U_g2[oi * H + k]);
                    dh[k] = g * uval * (1.0 - h[k] * h[k]);
                }
                for (int f = 0; f < nf; f++) {
                    int base_e = feats_in[f] * H;
                    for (int k = 0; k < H; k++) {
                        double ge = dh[k];
                        E_g2[base_e + k] += ge * ge;
                        E[base_e + k] += nlr * ge / sqrt(E_g2[base_e + k]);
                    }
                }
            }
            cout << "  NN+PAQ H=" << H << " nlr=" << nlr << " -> " << fixed << setprecision(2) << bits / log2(144.0) << " (delta " << (bits/log2(144.0) - base) << ")" << endl;
        }
    }

    // === PROBE D: Proper Blended / Prior-Count APM (SSE) ===
    cout << "\n=== PROBE D: Proper Count-Based & Blended APM (SSE) ===" << endl;
    for (int ctx_mode : {0, 1, 2, 3, 4}) {
        int nctx = (ctx_mode == 1) ? 130 : (ctx_mode == 4 ? 20 : 10);
        int NB = 32;
        for (double prior_n : {10.0, 30.0, 100.0}) {
            vector<double> c0(nctx * (NB + 1)), c1(nctx * (NB + 1));
            for (int c = 0; c < nctx; c++) {
                for (int b = 0; b <= NB; b++) {
                    double x = -8.0 + 16.0 * b / NB;
                    double p0 = 1.0 / (1.0 + exp(-x));
                    c1[c * (NB + 1) + b] = prior_n * p0;
                    c0[c * (NB + 1) + b] = prior_n * (1.0 - p0);
                }
            }
            double bits = 0.0, bits_blend = 0.0;
            for (size_t i = 0; i < D.size(); i++) {
                const auto& d = D[i];
                int ctx = 0;
                if (ctx_mode == 0) ctx = d.depth * 2 + (d.k == 0);
                else if (ctx_mode == 1) ctx = d.depth * 26 + d.ci;
                else if (ctx_mode == 2) ctx = d.depth * 2 + js_vowel(d.c);
                else if (ctx_mode == 3) ctx = d.depth * 2 + d.prev_b;
                else if (ctx_mode == 4) ctx = d.depth * 4 + (d.k == 0) * 2 + js_vowel(d.c);

                double x = -base_logits[i];
                double p_orig = 1.0 / (1.0 + exp(-x));
                double pos = (x + 8.0) / 16.0 * NB;
                if (pos < 0) pos = 0;
                if (pos > NB - 1e-9) pos = NB - 1e-9;
                int idx = (int)pos;
                double frac = pos - idx;
                int b0 = ctx * (NB + 1) + idx;
                double pa0 = c1[b0] / (c0[b0] + c1[b0]);
                double pa1 = c1[b0 + 1] / (c0[b0 + 1] + c1[b0 + 1]);
                double p_apm = pa0 * (1.0 - frac) + pa1 * frac;
                double p_bl = 0.5 * p_orig + 0.5 * p_apm;
                int b = d.b;
                bits -= log2(b ? p_apm : 1.0 - p_apm);
                bits_blend -= log2(b ? p_bl : 1.0 - p_bl);
                if (b) { c1[b0] += 1.0 - frac; c1[b0 + 1] += frac; }
                else   { c0[b0] += 1.0 - frac; c0[b0 + 1] += frac; }
            }
            cout << "  APM ctx=" << ctx_mode << " K=" << prior_n
                 << " pure=" << fixed << setprecision(2) << bits / log2(144.0)
                 << " blend50=" << bits_blend / log2(144.0)
                 << " (delta " << (bits_blend / log2(144.0) - base) << ")" << endl;
        }
    }

    // === PROBE E: Additive Fine Mixer Weights (on EXACT baseline!) ===
    cout << "\n=== PROBE E: Additive & Finer Mixer Weights (exact baseline) ===" << endl;
    for (int fmode : {0, 1, 2, 3, 4}) {
        // 0: (depth, c), 1: (depth, V(c)), 2: (depth, !k, V(c)), 3: (depth, s_last), 4: (depth, !k, c)
        for (double flr : {150.0, 250.0, 400.0}) {
            int n = (int)base_cols.size();
            vector<vector<double>> cnt(n);
            for (int j = 0; j < n; j++) cnt[j].assign(2 * base_cols[j].n, 0.0);
            vector<double> I(n), A1(n), W0(n);
            for (int j = 0; j < n; j++) {
                int z = cfg.Z[j];
                I[j] = pow(2.0, cfg.ibase - (z % 11));
                A1[j] = pow(0.9, z) * cfg.a1c;
                W0[j] = j / cfg.w0d;
            }
            double wts[10][64]; bool init[10] = {};
            int nf = (fmode == 0 || fmode == 3) ? 130 : (fmode == 1 ? 10 : (fmode == 2 ? 20 : 260));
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
                else if (fmode == 2) fk = d.depth * 4 + (d.k == 0) * 2 + js_vowel(d.c);
                else if (fmode == 3) fk = d.depth * 26 + (d.depth ? yidx[(unsigned char)d.s.back()] : 0);
                else if (fmode == 4) fk = (d.depth * 2 + (d.k == 0)) * 26 + d.ci;

                double t = 1.0;
                for (int j = 0; j < n; j++) {
                    int k = base_cols[j].id[i]; ix[j] = k;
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
            cout << "  add_wt fmode=" << fmode << " flr=" << flr << " -> " << fixed << setprecision(2) << bits / log2(144.0) << " (delta " << (bits/log2(144.0) - base) << ")" << endl;
        }
    }

    // Also test REPLACING selector E with (depth, !k, V(c)) directly (no 2nd table!)
    for (double lr2 : {45.0, 59.0, 75.0, 95.0}) {
        int n = (int)base_cols.size();
        vector<vector<double>> cnt(n);
        for (int j = 0; j < n; j++) cnt[j].assign(2 * base_cols[j].n, 0.0);
        vector<double> I(n), A1(n), W0(n);
        for (int j = 0; j < n; j++) {
            int z = cfg.Z[j];
            I[j] = pow(2.0, cfg.ibase - (z % 11));
            A1[j] = pow(0.9, z) * cfg.a1c;
            W0[j] = j / cfg.w0d;
        }
        double wts[20][64]; bool init[20] = {};
        double lg[64]; int ix[64];
        double bits = 0.0;
        for (size_t i = 0; i < D.size(); i++) {
            const auto& d = D[i];
            int sk = d.depth * 4 + (d.k == 0) * 2 + js_vowel(d.c);
            if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
            double t = 1.0;
            for (int j = 0; j < n; j++) {
                int k = base_cols[j].id[i]; ix[j] = k;
                double y = (cnt[j][k] * I[j] + 0.2) / (cnt[j][k + 1] + A1[j]);
                lg[j] = 1.0 - pow(y, -cfg.eps);
                t *= pow(y, wts[sk][j]);
            }
            double p = 1.0 / (1.0 + t);
            int b = d.b;
            bits -= log2(b ? p : 1.0 - p);
            double er = (b - p) / lr2;
            for (int j = 0; j < n; j++) { wts[sk][j] -= er * lg[j]; cnt[j][ix[j] + b] += 1.0; }
        }
        cout << "  replace_E(d,!k,Vc) lr=" << lr2 << " -> " << fixed << setprecision(2) << bits / log2(144.0) << " (delta " << (bits/log2(144.0) - base) << ")" << endl;
    }

    return 0;
}
