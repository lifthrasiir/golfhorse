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
using namespace std;

// Exact replica of wordle/exp/i/best.st.json (9,927 B entry, ideal 9325.6383 B)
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
static const int BASE_IMOD = 8;
static const double BASE_IBASE = 1.0, BASE_A1B = 0.9, BASE_A1C = 225.0;
static const double BASE_LR = 62.0, BASE_W0D = 252.0, BASE_A0 = 0.2;
static const double INV_LOG2_144 = 1.0 / log2(144.0);

struct Dec {
    string s;
    uint8_t el_ex[8], el_vc[8];
    uint8_t depth, k0, k, ci, b;
    int q; // -1 if none, else char
    int q0; // first child char (-1 if none)
    int q_prev2; // second-to-last child char (-1 if none)
    uint32_t sib_mask; // children of current node so far (in Y order)
    int kv; // vowel children so far
    int kc; // consonant children so far
    // Parent / sibling-subtree causal info
    int pk, pq; // parent's k and q
    uint32_t par_sib_mask; // parent's children so far before s[-1]
    uint32_t sib_or_mask; // bitwise OR of child masks of earlier siblings of s under same parent
    uint32_t prev_sib_mask; // child mask of immediately preceding sibling of s under same parent
    int prev_sib_k; // child count of immediately preceding sibling of s
    int sib_has_c_cnt; // how many earlier siblings of s had c as a child
    // Cross-word causal info (strictly from words/nodes emitted BEFORE this decision!)
    string last_word; // last emitted 5-letter word ("" if none)
    int suf4_s_cnt; // how many emitted words had w[1..4] == s (at d==4)
    int suf4_sc_cnt; // how many emitted words had w[1..4] == s+c (at d==3)
    int suf3_s_cnt; // emitted words ending in s[-3:]
    int suf3_sc_cnt; // emitted words ending in (s+c)[-3:]
    int mid3_sc_cnt; // emitted words with w[1..3] == s+c (at d==2)
    int pre4_s1c_k; // child count k of already-visited depth-4 node s[1:]+c (-1 if not visited)
    uint32_t pre4_s1c_mask; // child mask of already-visited depth-4 node s[1:]+c
    int pre3_s1_k; // child count k of already-visited depth-3 node s[1:] (-1 if not visited)
    int pre4_del3_k; // child count k of already-visited node s[0..2]+c (-1 if not visited)
    int transp_last2; // at d==4, was s[0..2]+c+s[3] already emitted? (0/1/2 if not possible)
    int transp_any; // at d==4, was any adjacent transposition of s+c already emitted?
    int anagram_cnt; // at d==4, how many anagrams of s+c already emitted?
    int del1_word_cnt; // at d==4, how many emitted words share 4 letters in same order? (Hamming-1)
    int same_stem3_words; // emitted words starting with s[0..2]
    int prev_b; // previous decision bit
    int run0; // consecutive 0s in this node since last child
};

static vector<string> words;
static unordered_set<string> pre[6];
static int yidx[128];
static vector<Dec> D;

void build_decisions() {
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y_STR[i]] = i;
    D.clear(); D.reserve(310000);

    unordered_map<string, int> suf4_cnt, suf3_cnt, mid3_cnt, anag_cnt;
    unordered_map<string, int> node_k;
    unordered_map<string, uint32_t> node_mask;
    unordered_set<string> emitted;
    string last_word = "";
    int prev_b = 0;

    function<pair<int, uint32_t>(string, int, int, uint32_t, uint32_t, uint32_t, int)> rec =
        [&](string s, int pk, int pq, uint32_t par_sib_mask, uint32_t sib_or_mask, uint32_t prev_sib_mask, int prev_sib_k) -> pair<int, uint32_t> {
        int k = 0, q = -1, q0 = -1, q2 = -1, d = (int)s.size();
        uint32_t my_mask = 0;
        int kv = 0, kc = 0, run0 = 0;
        uint32_t child_sib_or = 0;
        uint32_t child_prev_mask = 0;
        int child_prev_k = 0;
        int child_has_cnt[26] = {};

        // Wait: sib_has_c_cnt needs counts from parent's earlier children, pass array?
        // Actually we can look up from node_mask for earlier siblings of s!
        for (int ci = 0; ci < 26; ci++) {
            char c = Y_STR[ci];
            string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;

            Dec dec;
            dec.s = s; dec.depth = d; dec.k0 = (k == 0); dec.k = k; dec.ci = ci; dec.b = b;
            dec.q = q; dec.q0 = q0; dec.q_prev2 = q2;
            dec.sib_mask = my_mask; dec.kv = kv; dec.kc = kc;
            dec.pk = pk; dec.pq = pq; dec.par_sib_mask = par_sib_mask;
            dec.sib_or_mask = sib_or_mask; dec.prev_sib_mask = prev_sib_mask; dec.prev_sib_k = prev_sib_k;
            dec.last_word = last_word;
            dec.prev_b = prev_b; dec.run0 = run0;

            // Standard 8 elements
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

            // Causal cross-word features
            dec.suf4_s_cnt = (d == 4 && suf4_cnt.count(s)) ? suf4_cnt[s] : 0;
            dec.suf4_sc_cnt = (d == 3 && suf4_cnt.count(sc)) ? suf4_cnt[sc] : 0;
            dec.suf3_s_cnt = (d >= 3 && suf3_cnt.count(s.substr(d-3))) ? suf3_cnt[s.substr(d-3)] : 0;
            dec.suf3_sc_cnt = (d >= 2 && suf3_cnt.count(sc.substr(d-2))) ? suf3_cnt[sc.substr(d-2)] : 0;
            dec.mid3_sc_cnt = (d == 2 && mid3_cnt.count(sc)) ? mid3_cnt[sc] : 0;

            if (d == 4) {
                string s1c = s.substr(1) + c;
                auto it = node_k.find(s1c);
                dec.pre4_s1c_k = (it != node_k.end()) ? it->second : -1;
                dec.pre4_s1c_mask = (it != node_k.end()) ? node_mask[s1c] : 0;
                string s1 = s.substr(1);
                auto it3 = node_k.find(s1);
                dec.pre3_s1_k = (it3 != node_k.end()) ? it3->second : -1;
                string del3 = s.substr(0, 3) + c;
                auto it4 = node_k.find(del3);
                dec.pre4_del3_k = (it4 != node_k.end()) ? it4->second : -1;

                // Transposition of last two letters: s[0..2] + c + s[3]
                string tr = s.substr(0, 3) + c + s[3];
                dec.transp_last2 = emitted.count(tr) ? 1 : 0;
                // Any adjacent transposition of s+c
                int ta = dec.transp_last2;
                for (int p = 0; p < 3; p++) {
                    string t2 = sc; swap(t2[p], t2[p+1]);
                    if (emitted.count(t2)) ta |= (1 << (p+1));
                }
                dec.transp_any = ta;
                // Anagram
                string sorted = sc; sort(sorted.begin(), sorted.end());
                dec.anagram_cnt = anag_cnt.count(sorted) ? anag_cnt[sorted] : 0;
            } else {
                dec.pre4_s1c_k = -1; dec.pre4_s1c_mask = 0;
                dec.pre3_s1_k = (d == 3 && node_k.count(s.substr(1))) ? node_k[s.substr(1)] : -1;
                dec.pre4_del3_k = -1;
                dec.transp_last2 = 0; dec.transp_any = 0; dec.anagram_cnt = 0;
            }

            D.push_back(dec);
            prev_b = b;

            if (b) {
                my_mask |= (1u << ci);
                if (ci < 6) kv++; else kc++;
                run0 = 0;
                if (d < 4) {
                    auto res = rec(sc, k, q, my_mask, child_sib_or, child_prev_mask, child_prev_k);
                    child_sib_or |= res.second;
                    child_prev_mask = res.second;
                    child_prev_k = res.first;
                } else {
                    emitted.insert(sc);
                    last_word = sc;
                    suf4_cnt[sc.substr(1)]++;
                    suf3_cnt[sc.substr(2)]++;
                    mid3_cnt[sc.substr(1, 3)]++;
                    string sorted = sc; sort(sorted.begin(), sorted.end());
                    anag_cnt[sorted]++;
                }
                if (q0 < 0) q0 = c;
                q2 = q; q = c; k++;
            } else {
                run0++;
            }
        }
        node_k[s] = k;
        node_mask[s] = my_mask;
        return {k, my_mask};
    };
    rec("", 0, -1, 0, 0, 0, 0);
}

struct Col { vector<int> id; int n = 0; };

Col build_base_col(int code) {
    int dig[8], tmp = code;
    for (int i = 0; i < 8; i++) { dig[i] = tmp % 3; tmp /= 3; }
    Col col; col.id.resize(D.size());
    unordered_map<uint64_t, int> mp;
    mp.reserve(8192);
    for (size_t i = 0; i < D.size(); i++) {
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

Col make_col(function<string(const Dec&)> fn) {
    Col col; col.id.resize(D.size());
    unordered_map<string, int> mp;
    mp.reserve(8192);
    for (size_t i = 0; i < D.size(); i++) {
        string k = fn(D[i]);
        auto it = mp.find(k);
        int id = (it == mp.end()) ? (mp[k] = (int)mp.size()) : it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size();
    return col;
}

double eval_model(const vector<Col>& cols, const vector<int>& Z, const vector<double>& W0, bool breakdown = false) {
    int n = (int)cols.size();
    vector<vector<double>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j].n, 0.0);
    vector<double> I(n), A1(n);
    for (int j = 0; j < n; j++) {
        I[j] = pow(2.0, BASE_IBASE - (Z[j] % BASE_IMOD));
        A1[j] = pow(BASE_A1B, Z[j]) * BASE_A1C;
    }
    double wts[10][64]; bool init[10] = {};
    double lg[64]; int ix[64];
    double bits = 0.0;
    double depth_bits[5] = {}, k0_bits[2] = {}, b_bits[2] = {}, ci_bits[26] = {};
    int depth_cnt[5] = {};

    for (size_t i = 0; i < D.size(); i++) {
        int sk = D[i].depth * 2 + D[i].k0;
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
        double t = 1.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j].id[i]; ix[j] = k;
            double y = (cnt[j][k] * I[j] + BASE_A0) / (cnt[j][k + 1] + A1[j]);
            lg[j] = 1.0 - pow(y, -0.1);
            t *= pow(y, wts[sk][j]);
        }
        double p = 1.0 / (1.0 + t);
        int b = D[i].b;
        double db = -log2(b ? p : 1.0 - p);
        bits += db;
        if (breakdown) {
            depth_bits[D[i].depth] += db;
            depth_cnt[D[i].depth]++;
            k0_bits[D[i].k0] += db;
            b_bits[b] += db;
            ci_bits[D[i].ci] += db;
        }
        double er = (b - p) / BASE_LR;
        for (int j = 0; j < n; j++) {
            wts[sk][j] -= er * lg[j];
            cnt[j][ix[j] + b] += 1.0;
        }
    }
    if (breakdown) {
        cout << "Breakdown (B @ base 144):\n";
        for (int d = 0; d < 5; d++)
            cout << "  depth " << d << ": " << fixed << setprecision(2) << depth_bits[d]*INV_LOG2_144 << " B (" << depth_cnt[d] << " decs)\n";
        cout << "  k==0: " << k0_bits[1]*INV_LOG2_144 << " B, k>0: " << k0_bits[0]*INV_LOG2_144 << " B\n";
        cout << "  b==0: " << b_bits[0]*INV_LOG2_144 << " B, b==1: " << b_bits[1]*INV_LOG2_144 << " B\n";
        cout << "  by letter c:\n   ";
        for (int ci = 0; ci < 26; ci++)
            cout << " " << Y_STR[ci] << ":" << setprecision(0) << ci_bits[ci]*INV_LOG2_144;
        cout << "\n" << setprecision(2);
    }
    return bits * INV_LOG2_144;
}

int main() {
    ifstream f("/Users/senokay/Works/git/golfhorse/wordle/wordle.txt");
    string w;
    while (f >> w) {
        words.push_back(w);
        for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l));
    }
    build_decisions();
    cout << "Loaded " << words.size() << " words, " << D.size() << " decisions.\n";

    vector<Col> base_cols;
    vector<double> base_w0;
    for (int j = 0; j < (int)BASE_CODES.size(); j++) {
        base_cols.push_back(build_base_col(BASE_CODES[j]));
        base_w0.push_back(j / BASE_W0D);
    }
    double base = eval_model(base_cols, BASE_Z, base_w0, true);
    cout << "Baseline exact ideal: " << fixed << setprecision(4) << base << " B\n\n";

    // Print decoded base contexts
    const char* ENAME[8] = {"c", "p0", "p1", "p2", "p3", "q", "d", "k"};
    cout << "Current 30 contexts:\n";
    for (int j = 0; j < (int)BASE_CODES.size(); j++) {
        int tmp = BASE_CODES[j];
        cout << "  j=" << setw(2) << j << " code=" << setw(4) << BASE_CODES[j] << " z=" << setw(3) << BASE_Z[j] << " :";
        for (int e = 0; e < 8; e++) {
            int dg = tmp % 3; tmp /= 3;
            if (dg == 1) cout << " " << ENAME[e];
            else if (dg == 2) cout << " V(" << ENAME[e] << ")";
        }
        cout << "\n";
    }
    cout << "\n=== TESTING NEW OUT-OF-FAMILY CONTEXTS (single add, W0=0, sweep Z) ===\n";

    auto test_ctx = [&](const string& name, function<string(const Dec&)> fn) {
        vector<Col> cols = base_cols;
        cols.push_back(make_col(fn));
        vector<int> Z = BASE_Z; Z.push_back(0);
        vector<double> W0 = base_w0; W0.push_back(0.0);
        double bv = 1e9; int bz = 0;
        for (int z : {10, 20, 30, 40, 50, 60, 70, 80, 95, 110}) {
            Z.back() = z;
            double v = eval_model(cols, Z, W0);
            if (v < bv) { bv = v; bz = z; }
        }
        cout << "  " << setw(42) << left << name << " -> " << fixed << setprecision(2) << bv
             << " (delta " << showpos << (bv - base) << noshowpos << " B, z=" << bz << ", n=" << cols.back().n << ")\n" << flush;
    };

    // 1. Cross-word suffix/stem memory!
    test_ctx("suf4_s_bool (d==4, c, F[s]>0)", [](const Dec& d){
        return to_string(d.depth) + (char)Y_STR[d.ci] + (d.suf4_s_cnt > 0 ? "1" : "0");
    });
    test_ctx("suf4_s_bool_noc (d==4, F[s]>0)", [](const Dec& d){
        return to_string(d.depth) + (d.suf4_s_cnt > 0 ? "1" : "0");
    });
    test_ctx("suf4_s_cnt (d==4, c, min(F[s],3))", [](const Dec& d){
        return to_string(d.depth) + (char)Y_STR[d.ci] + to_string(min(d.suf4_s_cnt, 3));
    });
    test_ctx("suf4_sc_bool (d==3, F[s+c]>0)", [](const Dec& d){
        return to_string(d.depth) + (d.suf4_sc_cnt > 0 ? "1" : "0");
    });
    test_ctx("suf4_sc_c (d==3, c, F[s+c]>0)", [](const Dec& d){
        return to_string(d.depth) + (char)Y_STR[d.ci] + (d.suf4_sc_cnt > 0 ? "1" : "0");
    });
    test_ctx("suf4_BOTH (d, c, F[s]>0|F[s+c]>0)", [](const Dec& d){
        int v = d.depth == 4 ? (d.suf4_s_cnt > 0) : (d.depth == 3 ? (d.suf4_sc_cnt > 0) : 0);
        return to_string(d.depth) + (char)Y_STR[d.ci] + to_string(v);
    });
    test_ctx("suf4_BOTH_noc (d, F[s]>0|F[s+c]>0)", [](const Dec& d){
        int v = d.depth == 4 ? (d.suf4_s_cnt > 0) : (d.depth == 3 ? (d.suf4_sc_cnt > 0) : 0);
        return to_string(d.depth) + to_string(v);
    });
    test_ctx("suf3_s_c (d, c, suf3(s)>0)", [](const Dec& d){
        return to_string(d.depth) + (char)Y_STR[d.ci] + to_string(min(d.suf3_s_cnt, 3));
    });
    test_ctx("suf3_sc_c (d, c, suf3(s+c)>0)", [](const Dec& d){
        return to_string(d.depth) + (char)Y_STR[d.ci] + to_string(min(d.suf3_sc_cnt, 3));
    });
    test_ctx("mid3_sc (d==2, mid3(s+c)>0)", [](const Dec& d){
        return to_string(d.depth) + to_string(min(d.mid3_sc_cnt, 3));
    });

    // 2. Prefix-node child count k memory (pre4_s1c_k, pre3_s1_k, pre4_del3_k)
    test_ctx("pre4_s1c_k (d==4, clamp(k(s[1:]+c)))", [](const Dec& d){
        int v = d.pre4_s1c_k < 0 ? 0 : (d.pre4_s1c_k == 0 ? 1 : (d.pre4_s1c_k == 1 ? 2 : 3));
        return to_string(d.depth) + to_string(v);
    });
    test_ctx("pre4_s1c_k_c (d==4, c, k(s[1:]+c))", [](const Dec& d){
        int v = d.pre4_s1c_k < 0 ? 0 : min(d.pre4_s1c_k + 1, 4);
        return to_string(d.depth) + (char)Y_STR[d.ci] + to_string(v);
    });
    test_ctx("pre4_s1c_has_s (d==4, s[1:]+c+'s')", [](const Dec& d){
        int v = d.pre4_s1c_k < 0 ? 0 : (((d.pre4_s1c_mask >> yidx['s']) & 1) ? 2 : 1);
        return to_string(d.depth) + to_string(v);
    });
    test_ctx("pre3_s1_k (d, k(s[1:]))", [](const Dec& d){
        int v = d.pre3_s1_k < 0 ? 0 : min(d.pre3_s1_k + 1, 5);
        return to_string(d.depth) + (char)Y_STR[d.ci] + to_string(v);
    });
    test_ctx("pre4_del3_k (d==4, k(s[0..2]+c))", [](const Dec& d){
        int v = d.pre4_del3_k < 0 ? 0 : min(d.pre4_del3_k + 1, 4);
        return to_string(d.depth) + to_string(v);
    });

    // 3. Transpositions & Anagrams
    test_ctx("transp_last2 (d==4, s012+c+s3 emitted)", [](const Dec& d){
        return to_string(d.depth) + to_string(d.transp_last2);
    });
    test_ctx("transp_last2_c (d==4, c, transp2)", [](const Dec& d){
        return to_string(d.depth) + (char)Y_STR[d.ci] + to_string(d.transp_last2);
    });
    test_ctx("transp_any (d==4, any adj transp)", [](const Dec& d){
        return to_string(d.depth) + to_string(d.transp_any > 0);
    });
    test_ctx("anagram_bool (d==4, anag(s+c)>0)", [](const Dec& d){
        return to_string(d.depth) + to_string(d.anagram_cnt > 0);
    });
    test_ctx("anagram_cnt (d==4, min(anag,3))", [](const Dec& d){
        return to_string(d.depth) + to_string(min(d.anagram_cnt, 3));
    });
    test_ctx("anagram_c (d==4, c, anag>0)", [](const Dec& d){
        return to_string(d.depth) + (char)Y_STR[d.ci] + to_string(d.anagram_cnt > 0);
    });

    // 4. Sibling-subtree masks (sibOr, prevSibMask, prevSibK, kv/kc, q0, q2)
    test_ctx("sibOr_bit (d, c, (sibOr>>ci)&1)", [](const Dec& d){
        return to_string(d.depth) + (char)Y_STR[d.ci] + to_string((d.sib_or_mask >> d.ci) & 1);
    });
    test_ctx("sibOr_bit_noc (d, (sibOr>>ci)&1)", [](const Dec& d){
        return to_string(d.depth) + to_string((d.sib_or_mask >> d.ci) & 1);
    });
    test_ctx("prevSib_bit (d, c, (prevSib>>ci)&1)", [](const Dec& d){
        return to_string(d.depth) + (char)Y_STR[d.ci] + to_string((d.prev_sib_mask >> d.ci) & 1);
    });
    test_ctx("prevSib_k (d, min(prevSibK, 5))", [](const Dec& d){
        return to_string(d.depth) + to_string(min(d.prev_sib_k, 5));
    });
    test_ctx("prevSib_k_c (d, c, min(prevSibK, 4))", [](const Dec& d){
        return to_string(d.depth) + (char)Y_STR[d.ci] + to_string(min(d.prev_sib_k, 4));
    });
    test_ctx("kv_kc (d, c, kv, kc>0)", [](const Dec& d){
        return to_string(d.depth) + (char)Y_STR[d.ci] + to_string(d.kv) + to_string(d.kc > 0);
    });
    test_ctx("vmask6 (d, c, sib_mask&63)", [](const Dec& d){
        return to_string(d.depth) + (char)Y_STR[d.ci] + to_string(d.sib_mask & 63);
    });
    test_ctx("q0_first_child (d, c, q0)", [](const Dec& d){
        return to_string(d.depth) + (char)Y_STR[d.ci] + (d.q0 < 0 ? string("_") : string(1, (char)d.q0));
    });
    test_ctx("q_and_q2 (d, c, q, q2)", [](const Dec& d){
        return to_string(d.depth) + (char)Y_STR[d.ci] + (d.q < 0 ? '_' : (char)d.q) + (d.q_prev2 < 0 ? '_' : (char)d.q_prev2);
    });
    test_ctx("par_k (d, c, min(pk,4))", [](const Dec& d){
        return to_string(d.depth) + (char)Y_STR[d.ci] + to_string(min(d.pk, 4));
    });
    test_ctx("par_q (d, c, pq)", [](const Dec& d){
        return to_string(d.depth) + (char)Y_STR[d.ci] + (d.pq < 0 ? '_' : (char)d.pq);
    });
    test_ctx("run0 (d, ci>5, min(run0,5))", [](const Dec& d){
        return to_string(d.depth) + to_string(d.ci > 5) + to_string(min(d.run0, 5));
    });
    test_ctx("last_word_col (d, c, W[d])", [](const Dec& d){
        char wch = d.last_word.size() == 5 ? d.last_word[d.depth] : '_';
        return to_string(d.depth) + (char)Y_STR[d.ci] + wch;
    });
    test_ctx("last_word_eq (d, W[d]==c)", [](const Dec& d){
        int eq = (d.last_word.size() == 5 && d.last_word[d.depth] == Y_STR[d.ci]);
        return to_string(d.depth) + to_string(eq);
    });

    // 5. Repeat / equality / letter-free structural features
    test_ctx("double_noc (d, V(c), s[-1]==c)", [](const Dec& d){
        int eq = (d.depth > 0 && d.s.back() == Y_STR[d.ci]);
        return to_string(d.depth) + to_string(d.ci < 6) + to_string(eq);
    });
    test_ctx("in_s_noc (d, V(c), s.has(c))", [](const Dec& d){
        int has = (d.s.find(Y_STR[d.ci]) != string::npos);
        return to_string(d.depth) + to_string(d.ci < 6) + to_string(has);
    });
    test_ctx("s_indexOf_c (d, V(c), s.indexOf(c))", [](const Dec& d){
        auto pos = d.s.find(Y_STR[d.ci]);
        int p = (pos == string::npos) ? -1 : (int)pos;
        return to_string(d.depth) + to_string(d.ci < 6) + to_string(p);
    });
    test_ctx("c_cnt_in_s (d, V(c), count(c in s))", [](const Dec& d){
        int cnt = 0; for (char ch : d.s) if (ch == Y_STR[d.ci]) cnt++;
        return to_string(d.depth) + to_string(d.ci < 6) + to_string(cnt);
    });
    test_ctx("s_has_double (d, c, has_double(s))", [](const Dec& d){
        int hd = 0; for (int i = 1; i < (int)d.s.size(); i++) if (d.s[i] == d.s[i-1]) hd = 1;
        return to_string(d.depth) + (char)Y_STR[d.ci] + to_string(hd);
    });
    test_ctx("s_end_double_c (d, c, s[-2]==s[-1])", [](const Dec& d){
        int hd = (d.depth >= 2 && d.s[d.depth-1] == d.s[d.depth-2]);
        return to_string(d.depth) + (char)Y_STR[d.ci] + to_string(hd);
    });
    test_ctx("distinct_cnt (d, c, unique(s))", [](const Dec& d){
        uint32_t m = 0; for (char ch : d.s) m |= (1u << (ch - 'a'));
        return to_string(d.depth) + (char)Y_STR[d.ci] + to_string(__builtin_popcount(m));
    });

    return 0;
}
