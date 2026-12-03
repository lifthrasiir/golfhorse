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
#include <cstdint>
#include <algorithm>
#include <thread>
#include <atomic>
using namespace std;

static const string Y_STR = "uioeaywsfhdrntbclmpgkjzvxq";
static const vector<int> BASE_CODES = {
    235, 892, 108, 101, 628, 36, 1348, 1594, 352, 1837,
    2779, 1540, 889, 2581, 109, 568, 1341, 859, 943, 946,
    961, 1864, 2377, 118, 122, 124, 1213, 929, 22, 877
};
static const vector<int> BASE_Z = {
    29, 21, 3, 11, 43, 2, 67, 84, 40, 48,
    48, 98, 66, 67, 86, 101, 68, 69, 75, 124,
    66, 75, 41, 71, 49, 51, 59, 75, 76, 63
};
static const double INV_LOG2_144 = 1.0 / log2(144.0);
static const double INV_LN2 = 1.0 / log(2.0);

struct Dec {
    string s;
    uint8_t el_ex[8], el_vc[8];
    uint8_t depth, k0, k, ci, b;
    int q;
    // Extra features for 9th-element sweep
    int last_idx_c; // S.lastIndexOf(c) in padded 4-char S (-1,0,1,2,3)
    int has_c; // s.includes(c)
    int dbl_c; // c == s.back()
    int cnt_c; // count of c in s (0,1,2)
    int has_dbl_s; // /(.)\1/.test(s)
    int end_dbl_s; // p2 == p3
    int vc_s; // vowel count in s
    int sib_or_bit; // (sibOr >> ci) & 1
    int sib_c_cnt; // count of earlier siblings of s having c (clamped 0..3)
    int prev_sib_bit; // (prevSibMask >> ci) & 1
    int prev_sib_k; // clamped 0..5
    int prev_sib_has_s; // (prevSibMask >> yidx['s']) & 1
    int q0; // first child of s (-1..25)
    int kv; // vowel children of s
    int suf4_flag; // d==4: suf4(s)>0, d==3: suf4(s+c)>0
    int pre4_s1c_k; // k of s[1:]+c (-1..4)
    int lw_eq; // W[d] == c
    int lw_ch; // W[d] (0..26)
    int anag_flag; // anagram(s+c) emitted
    int pq; // parent's q (-1..25)
    int pk; // parent's k (0..5)
    int c_ph4, p3_ph4; // phonetic 4-class
    int sib_es; // 2-bit mask of e,s in current node's children
    int run0; // consecutive 0s in node (0..4)
    int par_sib_c; // (par_sib_mask >> ci) & 1
    int gpar_sib_or; // cousin has c
    int prev_b_node; // previous bit in same node
};

static vector<string> words;
static unordered_set<string> pre[6];
static int yidx[128];
static vector<Dec> D;
static int N_DEC = 0;

int phon4(char ch) {
    if (yidx[(unsigned char)ch] < 6) return 0;
    if (string("lrnmw").find(ch) != string::npos) return 1;
    if (string("stdcz").find(ch) != string::npos) return 2;
    return 3;
}

void build_decisions() {
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y_STR[i]] = i;
    D.clear(); D.reserve(310000);

    unordered_map<string, int> suf4_cnt, anag_cnt, node_k;
    string last_word = "";

    function<pair<int, uint32_t>(string, int, int, uint32_t, uint32_t, uint32_t, int, array<int,26>, uint32_t)> rec =
        [&](string s, int pk, int pq, uint32_t par_sib_mask, uint32_t sib_or_mask, uint32_t prev_sib_mask, int prev_sib_k, array<int,26> sib_cnts, uint32_t gpar_or) -> pair<int, uint32_t> {
        int k = 0, q = -1, q0 = -1, d = (int)s.size();
        uint32_t my_mask = 0;
        int kv = 0, run0 = 0, prev_bn = 0;
        uint32_t child_sib_or = 0, child_prev_mask = 0, child_gpar_or = 0;
        int child_prev_k = 0;
        array<int, 26> child_cnts{};

        int has_dbl = 0;
        for (int i = 1; i < d; i++) if (s[i] == s[i-1]) has_dbl = 1;
        int end_dbl = (d >= 2 && s[d-1] == s[d-2]);
        int vc = 0;
        for (char ch : s) if (yidx[(unsigned char)ch] < 6) vc++;
        string spad = string(4 - d, ' ') + s;

        for (int ci = 0; ci < 26; ci++) {
            char c = Y_STR[ci];
            string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;

            Dec dec;
            dec.s = s; dec.depth = d; dec.k0 = (k == 0); dec.k = k; dec.ci = ci; dec.b = b; dec.q = q;
            dec.el_ex[0] = ci; dec.el_vc[0] = (ci < 6);
            for (int p = 0; p < 4; p++) {
                int sp_idx = p - (4 - d);
                if (sp_idx < 0) { dec.el_ex[1+p] = 26; dec.el_vc[1+p] = 1; }
                else { int ch = (unsigned char)s[sp_idx]; dec.el_ex[1+p] = yidx[ch]; dec.el_vc[1+p] = (yidx[ch] < 6); }
            }
            dec.el_ex[5] = (q < 0 ? 26 : yidx[q]);
            dec.el_vc[5] = (q < 0 ? 1 : (yidx[q] < 6));
            dec.el_ex[6] = d;
            dec.el_vc[6] = (d < 4);
            dec.el_ex[7] = k;
            dec.el_vc[7] = 1;

            auto pos = spad.rfind(c);
            dec.last_idx_c = (pos == string::npos) ? -1 : (int)pos;
            dec.has_c = (pos != string::npos);
            dec.dbl_c = (d > 0 && s.back() == c);
            int cc = 0; for (char ch : s) if (ch == c) cc++;
            dec.cnt_c = min(cc, 2);
            dec.has_dbl_s = has_dbl;
            dec.end_dbl_s = end_dbl;
            dec.vc_s = vc;
            dec.sib_or_bit = (sib_or_mask >> ci) & 1;
            dec.sib_c_cnt = min(sib_cnts[ci], 3);
            dec.prev_sib_bit = (prev_sib_mask >> ci) & 1;
            dec.prev_sib_k = min(prev_sib_k, 5);
            dec.prev_sib_has_s = (prev_sib_mask >> yidx['s']) & 1;
            dec.q0 = (q0 < 0 ? 26 : yidx[q0]);
            dec.kv = kv;
            dec.suf4_flag = (d == 4) ? (suf4_cnt.count(s) > 0) : (d == 3 ? (suf4_cnt.count(sc) > 0) : 0);
            if (d == 4) {
                auto it = node_k.find(s.substr(1) + c);
                dec.pre4_s1c_k = (it == node_k.end()) ? 0 : min(it->second + 1, 4);
                string sorted = sc; sort(sorted.begin(), sorted.end());
                dec.anag_flag = anag_cnt.count(sorted) > 0;
            } else {
                dec.pre4_s1c_k = 0; dec.anag_flag = 0;
            }
            dec.lw_eq = (last_word.size() == 5 && last_word[d] == c);
            dec.lw_ch = (last_word.size() == 5) ? yidx[(unsigned char)last_word[d]] : 26;
            dec.pq = (pq < 0 ? 26 : yidx[pq]);
            dec.pk = min(pk, 5);
            dec.c_ph4 = phon4(c);
            dec.p3_ph4 = (d > 0) ? phon4(s.back()) : 0;
            dec.sib_es = (((my_mask >> yidx['e']) & 1) << 1) | ((my_mask >> yidx['s']) & 1);
            dec.run0 = min(run0, 4);
            dec.par_sib_c = (par_sib_mask >> ci) & 1;
            dec.gpar_sib_or = (gpar_or >> ci) & 1;
            dec.prev_b_node = prev_bn;

            D.push_back(dec);
            prev_bn = b;

            if (b) {
                my_mask |= (1u << ci);
                if (ci < 6) kv++;
                run0 = 0;
                if (d < 4) {
                    auto res = rec(sc, k, q, my_mask, child_sib_or, child_prev_mask, child_prev_k, child_cnts, child_gpar_or);
                    child_sib_or |= res.second;
                    child_prev_mask = res.second;
                    child_prev_k = res.first;
                    for (int j = 0; j < 26; j++) if ((res.second >> j) & 1) child_cnts[j]++;
                } else {
                    last_word = sc;
                    suf4_cnt[sc.substr(1)]++;
                    string sorted = sc; sort(sorted.begin(), sorted.end());
                    anag_cnt[sorted]++;
                }
                if (q0 < 0) q0 = c;
                q = c; k++;
            } else {
                run0++;
            }
        }
        node_k[s] = k;
        return {k, my_mask};
    };
    array<int, 26> zc{};
    rec("", 0, -1, 0, 0, 0, 0, zc, 0);
    N_DEC = (int)D.size();
}

struct Col { vector<int> id; int n = 0; };

Col build_base_col(int code) {
    int dig[8], tmp = code;
    for (int i = 0; i < 8; i++) { dig[i] = tmp % 3; tmp /= 3; }
    Col col; col.id.resize(N_DEC);
    unordered_map<uint64_t, int> mp; mp.reserve(8192);
    for (int i = 0; i < N_DEC; i++) {
        uint64_t h = 0;
        for (int e = 0; e < 8; e++) {
            uint64_t v = (dig[e] == 0) ? 0 : (dig[e] == 1 ? (D[i].el_ex[e] + 1) : (D[i].el_vc[e] + 1));
            h = h * 37 + v;
        }
        auto it = mp.find(h);
        int id = (it == mp.end()) ? (mp[h] = (int)mp.size()) : it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size();
    return col;
}

Col build_col_plus_x(int code, const vector<uint8_t>& xvals) {
    int dig[8], tmp = code;
    for (int i = 0; i < 8; i++) { dig[i] = tmp % 3; tmp /= 3; }
    Col col; col.id.resize(N_DEC);
    unordered_map<uint64_t, int> mp; mp.reserve(16384);
    for (int i = 0; i < N_DEC; i++) {
        uint64_t h = xvals[i] + 1;
        for (int e = 0; e < 8; e++) {
            uint64_t v = (dig[e] == 0) ? 0 : (dig[e] == 1 ? (D[i].el_ex[e] + 1) : (D[i].el_vc[e] + 1));
            h = h * 37 + v;
        }
        auto it = mp.find(h);
        int id = (it == mp.end()) ? (mp[h] = (int)mp.size()) : it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size();
    return col;
}

static const int MC = 2048;
static double LN0[128][MC], PN0[128][MC], LN1[128][MC], PN1[128][MC], IV[128], A1V[128];

void init_tbl() {
    for (int z = 0; z < 128; z++) {
        IV[z] = pow(2.0, 1.0 - (z % 8));
        A1V[z] = pow(0.9, z) * 225.0;
        for (int c = 0; c < MC; c++) {
            double v0 = c * IV[z] + 0.2; LN0[z][c] = log(v0); PN0[z][c] = pow(v0, -0.1);
            double v1 = c + A1V[z]; LN1[z][c] = log(v1); PN1[z][c] = pow(v1, 0.1);
        }
    }
}

double eval_fast(const vector<const Col*>& cols, const vector<int>& Z, const vector<double>& W0, const vector<double>& LRS) {
    int n = (int)cols.size();
    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j]->n, 0);
    double wts[10][64]; bool init[10] = {};
    double lg[64]; int ix[64];
    double nats = 0.0;
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i];
        int sk = d.depth * 2 + d.k0;
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
        double* w = wts[sk]; double logt = 0.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j]->id[i]; ix[j] = k;
            int n0 = cnt[j][k], n1 = cnt[j][k + 1], zj = Z[j];
            double ly, p0, p1;
            if (n0 < MC) { ly = LN0[zj][n0]; p0 = PN0[zj][n0]; }
            else { double v = n0 * IV[zj] + 0.2; ly = log(v); p0 = pow(v, -0.1); }
            if (n1 < MC) { ly -= LN1[zj][n1]; p1 = PN1[zj][n1]; }
            else { double v = n1 + A1V[zj]; ly -= log(v); p1 = pow(v, 0.1); }
            lg[j] = 1.0 - p0 * p1;
            logt += w[j] * ly;
        }
        double p = 1.0 / (1.0 + exp(logt));
        int b = d.b;
        nats -= log(b ? p : 1.0 - p);
        double er = b - p;
        for (int j = 0; j < n; j++) {
            w[j] -= er * lg[j] * LRS[j];
            cnt[j][ix[j] + b]++;
        }
    }
    return nats * INV_LN2 * INV_LOG2_144;
}

// Non-integer count update variants
double eval_float_cnt(const vector<const Col*>& cols, const vector<int>& Z, int mode, double param) {
    int n = (int)cols.size();
    vector<vector<double>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j]->n, 0.0);
    double wts[10][64]; bool init[10] = {};
    double lg[64]; int ix[64];
    double nats = 0.0;
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i];
        int sk = d.depth * 2 + d.k0;
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = j / 252.0; }
        double* w = wts[sk]; double logt = 0.0;
        int seen[64];
        for (int j = 0; j < n; j++) {
            int k = cols[j]->id[i]; ix[j] = k;
            double n0 = cnt[j][k], n1 = cnt[j][k + 1];
            seen[j] = (n0 + n1 > 0);
            int zj = Z[j];
            double y = (n0 * IV[zj] + 0.2) / (n1 + A1V[zj]);
            if (mode == 5 && !seen[j]) y = 1.0;
            lg[j] = 1.0 - pow(y, -0.1);
            if (mode == 6) lg[j] *= (n0 + n1) / (n0 + n1 + param);
            logt += w[j] * log(y);
        }
        double p = 1.0 / (1.0 + exp(logt));
        int b = d.b;
        nats -= log(b ? p : 1.0 - p);
        double er = (b - p) / 62.0;
        double inc = 1.0;
        if (mode == 1) inc = 1.0 + param * fabs(b - p); // surprise boost
        else if (mode == 2) inc = pow(fabs(b - p) + 0.01, param); // pure surprise
        else if (mode == 3) inc = (d.depth == 4) ? param : 1.0; // depth-4 count weight
        else if (mode == 4) inc = d.k0 ? param : 1.0; // k==0 count weight
        for (int j = 0; j < n; j++) {
            if (!(mode == 7 && !seen[j])) w[j] -= er * lg[j];
            cnt[j][ix[j] + b] += inc;
        }
    }
    return nats * INV_LN2 * INV_LOG2_144;
}

int main() {
    ifstream f("/Users/senokay/Works/git/golfhorse/wordle/wordle.txt");
    string w;
    while (f >> w) { words.push_back(w); for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l)); }
    build_decisions();
    init_tbl();

    vector<Col> base_cols;
    vector<const Col*> cptr;
    vector<double> base_w0, base_lrs;
    for (int j = 0; j < (int)BASE_CODES.size(); j++) {
        base_cols.push_back(build_base_col(BASE_CODES[j]));
        base_w0.push_back(j / 252.0);
        base_lrs.push_back(1.0 / 62.0);
    }
    for (auto& c : base_cols) cptr.push_back(&c);
    double base = eval_fast(cptr, BASE_Z, base_w0, base_lrs);
    cout << "Baseline: " << fixed << setprecision(3) << base << " B\n\n";

    // === TEST 1: Per-j LR (quick sweep + 1-pass ord on best!) ===
    cout << "=== 1. PER-J LEARNING RATE (/(K+j*m)) ===\n";
    double best_k = 40, best_m = 1, best_init = 1e9;
    for (auto [K, m] : vector<pair<double,double>>{{40,1},{45,1},{50,1},{30,2},{35,2},{40,2},{25,3},{30,3},{20,4}}) {
        vector<double> lrs(30);
        for (int j = 0; j < 30; j++) lrs[j] = 1.0 / (K + j * m);
        double v0 = eval_fast(cptr, BASE_Z, base_w0, lrs);
        cout << "  /(" << K << "+" << m << "*j): init=" << v0 << " (" << showpos << (v0-base) << noshowpos << " B)\n" << flush;
        if (v0 < best_init) { best_init = v0; best_k = K; best_m = m; }
    }
    {
        vector<double> lrs(30);
        for (int j = 0; j < 30; j++) lrs[j] = 1.0 / (best_k + j * best_m);
        vector<const Col*> cp = cptr; vector<int> Z = BASE_Z;
        double cur = best_init;
        for (int a = 0; a < 30; a++) {
            double best_v = cur; int best_b = -1;
            vector<double> sc(30, 1e9);
            vector<thread> ts; atomic<int> nxt(a + 1);
            for (int t = 0; t < 8; t++) ts.emplace_back([&]{
                while (true) {
                    int b = nxt.fetch_add(1); if (b >= 30) break;
                    auto cp2 = cp; auto Z2 = Z;
                    swap(cp2[a], cp2[b]); swap(Z2[a], Z2[b]);
                    sc[b] = eval_fast(cp2, Z2, base_w0, lrs);
                }
            });
            for (auto& t : ts) t.join();
            for (int b = a + 1; b < 30; b++) if (sc[b] < best_v) { best_v = sc[b]; best_b = b; }
            if (best_b >= 0) { swap(cp[a], cp[best_b]); swap(Z[a], Z[best_b]); cur = best_v; }
        }
        cout << "  BEST /(" << best_k << "+" << best_m << "*j) after 1-pass ord: " << cur << " (" << showpos << (cur-base) << noshowpos << " B)\n" << flush;
    }

    // === TEST 2: Count update / surprise / unseen gating ===
    cout << "\n=== 2. COUNT UPDATE & UNSEEN-GATING VARIANTS ===\n";
    auto run_fc = [&](const string& name, int mode, double param) {
        double v = eval_float_cnt(cptr, BASE_Z, mode, param);
        cout << "  " << setw(34) << left << name << " -> " << v << " (" << showpos << (v - base) << noshowpos << " B)\n" << flush;
    };
    run_fc("surprise 1+1*|b-p|", 1, 1.0);
    run_fc("surprise 1+2*|b-p|", 1, 2.0);
    run_fc("surprise 1-0.5*|b-p|", 1, -0.5);
    run_fc("pure_surprise |b-p|^0.5", 2, 0.5);
    run_fc("depth4_weight 0.5", 3, 0.5);
    run_fc("depth4_weight 2.0", 3, 2.0);
    run_fc("k0_weight 0.5", 4, 0.5);
    run_fc("k0_weight 2.0", 4, 2.0);
    run_fc("unseen r=1", 5, 0.0);
    run_fc("conf_grad n/(n+1)", 6, 1.0);
    run_fc("conf_grad n/(n+5)", 6, 5.0);
    run_fc("no_w_upd_if_unseen", 7, 0.0);

    // === TEST 3: FULL 9TH-ELEMENT SCAN ===
    // For each candidate 9th element X, test:
    // (a) adding X to ANY of 14 template patterns (d, c+d, c+p3, c+p3+d, V(c)+d, c+V(p3)+d, p3+d, q+d, k+d, c+q+d, c+k, bare, c, c+p2+p3)
    // (b) mutating ANY of the 30 existing contexts by intersecting with X!
    cout << "\n=== 3. FULL 9TH-ELEMENT CANDIDATE SWEEP (best single ADD + best single MUT over 44 combos!) ===\n";
    vector<int> add_templates = {
        0,          // bare X
        729,        // d + X
        1,          // c + X
        730,        // c + d + X
        731,        // V(c) + d + X
        82,         // c + p3 + X
        811,        // c + p3 + d + X
        892,        // c + V(p3) + d + X
        1540,       // c + p3 + V(d) + X
        109,        // c + p2 + p3 + X
        810,        // p3 + d + X
        973,        // c + q + d + X
        2188,       // c + k + X
        2917        // c + d + k + X
    };

    struct XCand { string name; vector<uint8_t> vals; };
    vector<XCand> xcands;
    auto add_xc = [&](const string& name, function<uint8_t(const Dec&)> fn) {
        vector<uint8_t> v(N_DEC);
        for (int i = 0; i < N_DEC; i++) v[i] = fn(D[i]);
        xcands.push_back({name, move(v)});
    };

    add_xc("S.lastIndexOf(c) [-1..3]", [](const Dec& d){ return d.last_idx_c + 1; });
    add_xc("s.includes(c) [0,1]", [](const Dec& d){ return d.has_c; });
    add_xc("c==s[-1] double [0,1]", [](const Dec& d){ return d.dbl_c; });
    add_xc("cnt(c in s) [0,1,2+]", [](const Dec& d){ return d.cnt_c; });
    add_xc("has_double(s) [0,1]", [](const Dec& d){ return d.has_dbl_s; });
    add_xc("end_double(s) p2==p3", [](const Dec& d){ return d.end_dbl_s; });
    add_xc("vc(s) vowel_cnt [0..4]", [](const Dec& d){ return d.vc_s; });
    add_xc("sibOr_bit (sibOr>>ci)&1", [](const Dec& d){ return d.sib_or_bit; });
    add_xc("sib_c_cnt [0..3]", [](const Dec& d){ return d.sib_c_cnt; });
    add_xc("prevSib_bit", [](const Dec& d){ return d.prev_sib_bit; });
    add_xc("prevSib_k [0..5]", [](const Dec& d){ return d.prev_sib_k; });
    add_xc("prevSib_has_s", [](const Dec& d){ return d.prev_sib_has_s; });
    add_xc("q0 first_child [0..26]", [](const Dec& d){ return d.q0; });
    add_xc("V(q0) has_vowel_child", [](const Dec& d){ return d.q0 < 6 ? 1 : (d.q0 == 26 ? 2 : 0); });
    add_xc("kv vowel_child_cnt [0..6]", [](const Dec& d){ return d.kv; });
    add_xc("suf4_flag F[s]/F[s+c]", [](const Dec& d){ return d.suf4_flag; });
    add_xc("pre4_s1c_k [0..4]", [](const Dec& d){ return d.pre4_s1c_k; });
    add_xc("last_word_eq W[d]==c", [](const Dec& d){ return d.lw_eq; });
    add_xc("last_word_ch W[d]", [](const Dec& d){ return d.lw_ch; });
    add_xc("anagram_flag", [](const Dec& d){ return d.anag_flag; });
    add_xc("par_q [0..26]", [](const Dec& d){ return d.pq; });
    add_xc("par_k [0..5]", [](const Dec& d){ return d.pk; });
    add_xc("c_phon4 [0..3]", [](const Dec& d){ return d.c_ph4; });
    add_xc("p3_phon4 [0..3]", [](const Dec& d){ return d.p3_ph4; });
    add_xc("sib_has_es [0..3]", [](const Dec& d){ return d.sib_es; });
    add_xc("run0 [0..4]", [](const Dec& d){ return d.run0; });
    add_xc("par_sib_c (s[:-1]+c)", [](const Dec& d){ return d.par_sib_c; });
    add_xc("prev_b_in_node", [](const Dec& d){ return d.prev_b_node; });
    add_xc("k<2 (via Y[k+4])", [](const Dec& d){ return d.k < 2; });
    add_xc("k<3 (via Y[k+3])", [](const Dec& d){ return d.k < 3; });
    add_xc("k<6 (via Y[k])", [](const Dec& d){ return d.k < 6; });

    for (const auto& xc : xcands) {
        // Test all 14 adds (with 4 Z values) + 30 mutations (keeping Z) in parallel!
        int total_jobs = (int)add_templates.size() + 30;
        vector<double> scores(total_jobs, 1e9);
        vector<int> best_zs(total_jobs, 0);
        atomic<int> nxt(0);
        vector<thread> ts;
        for (int t = 0; t < 8; t++) ts.emplace_back([&]{
            while (true) {
                int job = nxt.fetch_add(1);
                if (job >= total_jobs) break;
                if (job < (int)add_templates.size()) {
                    Col col = build_col_plus_x(add_templates[job], xc.vals);
                    auto cp = cptr; cp.push_back(&col);
                    auto Z = BASE_Z; Z.push_back(0);
                    auto W = base_w0; W.push_back(0.0);
                    auto L = base_lrs; L.push_back(1.0 / 62.0);
                    double bv = 1e9; int bz = 0;
                    for (int z : {20, 45, 65, 90}) {
                        Z.back() = z;
                        double v = eval_fast(cp, Z, W, L);
                        if (v < bv) { bv = v; bz = z; }
                    }
                    scores[job] = bv; best_zs[job] = bz;
                } else {
                    int j = job - (int)add_templates.size();
                    Col col = build_col_plus_x(BASE_CODES[j], xc.vals);
                    auto cp = cptr; cp[j] = &col;
                    scores[job] = eval_fast(cp, BASE_Z, base_w0, base_lrs);
                }
            }
        });
        for (auto& t : ts) t.join();
        double best_add = 1e9; int ba_idx = 0;
        for (int i = 0; i < (int)add_templates.size(); i++) if (scores[i] < best_add) { best_add = scores[i]; ba_idx = i; }
        double best_mut = 1e9; int bm_idx = 0;
        for (int i = 0; i < 30; i++) if (scores[add_templates.size() + i] < best_mut) { best_mut = scores[add_templates.size() + i]; bm_idx = i; }
        cout << "  " << setw(28) << left << xc.name
             << " | best_ADD=" << showpos << setw(6) << setprecision(2) << (best_add - base) << noshowpos
             << " (tpl=" << setw(4) << add_templates[ba_idx] << ",z=" << best_zs[ba_idx] << ")"
             << " | best_MUT=" << showpos << setw(6) << (best_mut - base) << noshowpos
             << " (j=" << setw(2) << bm_idx << ")\n" << flush;
    }

    return 0;
}
