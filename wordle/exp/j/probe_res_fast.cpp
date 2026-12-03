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
    1621,101,108,235,1540,36,628,109,1675,961,
    889,4039,112,110,85,124,2779,82,937,1108,
    1135,352,118,122,2377,1213,932,1347,877,22
};
static const vector<int> BASE_Z = {
    20,11,2,29,106,2,44,77,124,74,
    74,67,68,84,57,58,48,102,75,57,
    75,40,71,49,41,59,67,67,63,76
};
static const double INV_LOG2_144 = 1.0 / log2(144.0);
static const double INV_LN2 = 1.0 / log(2.0);

struct Dec { uint8_t el_ex[8], el_vc[8], depth, k0, k, ci, b; string s; };
static vector<string> words;
static unordered_set<string> pre[6];
static int yidx[128];
static vector<Dec> D;
static int N_DEC = 0;

void build_decisions() {
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y_STR[i]] = i;
    D.clear(); D.reserve(310000);
    function<void(string)> rec = [&](string s) {
        int k = 0, q = -1, d = (int)s.size();
        for (int ci = 0; ci < 26; ci++) {
            char c = Y_STR[ci]; string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            Dec dec{}; dec.s = s; dec.depth = d; dec.k0 = (k == 0); dec.k = k; dec.ci = ci; dec.b = b;
            dec.el_ex[0] = ci; dec.el_vc[0] = (ci < 6);
            for (int p = 0; p < 4; p++) {
                int sp_idx = p - (4 - d);
                if (sp_idx < 0) { dec.el_ex[1+p] = 26; dec.el_vc[1+p] = 1; }
                else { int ch = (unsigned char)s[sp_idx]; dec.el_ex[1+p] = yidx[ch]; dec.el_vc[1+p] = (yidx[ch] < 6); }
            }
            dec.el_ex[5] = (q < 0 ? 26 : yidx[q]);
            dec.el_vc[5] = (q < 0 ? 1 : (yidx[q] < 6));
            if (d < 4) { dec.el_ex[6] = d; dec.el_vc[6] = 1; }
            else { dec.el_ex[6] = 4 + ci; dec.el_vc[6] = (ci < 6); }
            dec.el_ex[7] = k; dec.el_vc[7] = 1;
            D.push_back(dec);
            if (b) { if (d < 4) rec(sc); k++; q = c; }
        }
    };
    rec(""); N_DEC = (int)D.size();
}

struct Col { vector<int> id; int n = 0; };
Col build_col(int code) {
    int dig[8], tmp = code;
    for (int i = 0; i < 8; i++) { dig[i] = tmp % 3; tmp /= 3; }
    Col col; col.id.resize(N_DEC);
    unordered_map<uint64_t, int> mp; mp.reserve(16384);
    for (int i = 0; i < N_DEC; i++) {
        uint64_t h = 0;
        for (int e = 0; e < 8; e++) {
            uint64_t v = (dig[e] == 0) ? 0 : (dig[e] == 1 ? (D[i].el_ex[e] + 1) : (D[i].el_vc[e] + 1));
            h = h * 41 + v;
        }
        auto it = mp.find(h);
        int id = (it == mp.end()) ? (mp[h] = (int)mp.size()) : it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size(); return col;
}

static const int MC = 1024;
static double LN0[128][MC], PN0[128][MC], LN1[128][MC], PN1[128][MC], IV[128], A1V[128];
void init_tbl() {
    for (int z = 0; z < 128; z++) {
        IV[z] = pow(2.0, 1.0 - (z % 8)); A1V[z] = pow(0.9, z) * 225.0;
        for (int c = 0; c < MC; c++) {
            double v0 = c * IV[z] + 0.2; LN0[z][c] = log(v0); PN0[z][c] = pow(v0, -0.1);
            double v1 = c + A1V[z]; LN1[z][c] = log(v1); PN1[z][c] = pow(v1, 0.1);
        }
    }
}

double eval_lr(const vector<const Col*>& cols, const vector<int>& Z, const vector<double>& W0,
               function<double(int,int,int)> div_fn, vector<double>* out_p = nullptr) {
    int n = (int)cols.size();
    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j]->n, 0);
    double wts[10][64]; bool init[10] = {};
    double lg[64]; int ix[64];
    double inv_lr[10][64];
    for (int d = 0; d < 5; d++)
        for (int k0 = 0; k0 < 2; k0++)
            for (int j = 0; j < n; j++)
                inv_lr[d*2+k0][j] = 1.0 / div_fn(j, d - 4, k0);
    if (out_p) out_p->resize(N_DEC);
    double nats = 0.0;
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; int sk = d.depth * 2 + d.k0;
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
        if (out_p) (*out_p)[i] = p;
        int b = d.b; nats -= log(b ? p : 1.0 - p);
        double er = b - p;
        double* il = inv_lr[sk];
        for (int j = 0; j < n; j++) { w[j] -= er * lg[j] * il[j]; cnt[j][ix[j] + b]++; }
    }
    return nats * INV_LN2 * INV_LOG2_144;
}

int main() {
    ifstream f("/Users/senokay/Works/git/golfhorse/wordle/wordle.txt");
    string w; while (f >> w) { words.push_back(w); for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l)); }
    build_decisions(); init_tbl();
    vector<Col> base_cols; vector<const Col*> cptr; vector<double> W0(30);
    for (int j = 0; j < 30; j++) { base_cols.push_back(build_col(BASE_CODES[j])); W0[j] = j / 230.0; }
    for (auto& c : base_cols) cptr.push_back(&c);
    vector<double> P;
    double base = eval_lr(cptr, BASE_Z, W0, [](int,int,int){ return 57.0; }, &P);
    cout << "Base: " << fixed << setprecision(3) << base << " B\n\n";

    // Instant residual diagnostic!
    cout << "=== 1. CALIBRATION BY PREDICTED p BUCKET ===\n";
    double b_sum[10] = {}, p_sum[10] = {}, cnt_b[10] = {}, ce_b[10] = {};
    for (int i = 0; i < N_DEC; i++) {
        int bk = min(9, (int)(P[i] * 10));
        b_sum[bk] += D[i].b; p_sum[bk] += P[i]; cnt_b[bk]++;
        ce_b[bk] += -log2(D[i].b ? P[i] : 1.0 - P[i]);
    }
    for (int bk = 0; bk < 10; bk++) {
        double mb = b_sum[bk] / max(1.0, cnt_b[bk]), mp = p_sum[bk] / max(1.0, cnt_b[bk]);
        cout << "  p in [0." << bk << ",0." << bk+1 << "): n=" << setw(6) << (int)cnt_b[bk]
             << " mean_p=" << setprecision(4) << mp << " mean_b=" << mb
             << " diff=" << showpos << (mb - mp) << noshowpos
             << " cost=" << setprecision(1) << ce_b[bk]*INV_LOG2_144 << " B\n";
    }

    // Instant residual KL upper-bound across 25 diverse feature ideas!
    cout << "\n=== 2. RESIDUAL KL UPPER BOUND (25 OUT-OF-FAMILY FEATURES!) ===\n";
    auto check_feat = [&](const string& name, function<int(const Dec&)> fn) {
        unordered_map<int, array<double, 3>> mp;
        for (int i = 0; i < N_DEC; i++) {
            int k = fn(D[i]);
            mp[k][0]++; mp[k][1] += D[i].b; mp[k][2] += P[i];
        }
        double gain_bits = 0.0;
        for (auto& [k, v] : mp) {
            double n = v[0], sb = v[1], sp = v[2];
            if (n < 10) continue;
            double pb = clamp(sb / n, 1e-6, 1 - 1e-6);
            double pp = clamp(sp / n, 1e-6, 1 - 1e-6);
            gain_bits += n * (pb * log2(pb / pp) + (1 - pb) * log2((1 - pb) / (1 - pp)));
        }
        cout << "  " << setw(36) << left << name << ": " << setw(6) << setprecision(2) << (gain_bits * INV_LOG2_144) << " B (" << mp.size() << " bkts)\n";
    };

    check_feat("(d, c, /(.)\\1/.test(s+c)) [ref]", [](const Dec& d){
        string sc = d.s + Y_STR[d.ci]; int h = 0; for (int i=0;i+1<(int)sc.size();i++) if (sc[i]==sc[i+1]) h=1;
        return (d.depth * 26 + d.ci) * 2 + h;
    });
    check_feat("(d, c, c==s[d+3]) [ref]", [](const Dec& d){
        return (d.depth * 26 + d.ci) * 2 + (d.depth > 0 && d.s.back() == Y_STR[d.ci]);
    });
    check_feat("(d, c, last_vowel(s))", [](const Dec& d){
        int lv = 6; for (int i=(int)d.s.size()-1;i>=0;i--) { int y=yidx[(unsigned char)d.s[i]]; if (y<6){lv=y;break;} }
        return (d.depth * 26 + d.ci) * 7 + lv;
    });
    check_feat("(d, c, first_vowel(s))", [](const Dec& d){
        int fv = 6; for (int i=0;i<(int)d.s.size();i++) { int y=yidx[(unsigned char)d.s[i]]; if (y<6){fv=y;break;} }
        return (d.depth * 26 + d.ci) * 7 + fv;
    });
    check_feat("(d, c, vowel_pair(s)) [v1,v2]", [](const Dec& d){
        int v1=6, v2=6;
        for (char ch : d.s) { int y=yidx[(unsigned char)ch]; if (y<6) { if (v1==6) v1=y; else { v2=y; break; } } }
        return (d.depth * 26 + d.ci) * 49 + v1*7 + v2;
    });
    check_feat("(d, c, last_consonant(s))", [](const Dec& d){
        int lc = 26; for (int i=(int)d.s.size()-1;i>=0;i--) { int y=yidx[(unsigned char)d.s[i]]; if (y>=6){lc=y;break;} }
        return (d.depth * 26 + d.ci) * 27 + lc;
    });
    check_feat("(d, c, first_consonant(s))", [](const Dec& d){
        int fc = 26; for (int i=0;i<(int)d.s.size();i++) { int y=yidx[(unsigned char)d.s[i]]; if (y>=6){fc=y;break;} }
        return (d.depth * 26 + d.ci) * 27 + fc;
    });
    check_feat("(d, c, V_cnt(s))", [](const Dec& d){
        int vc = 0; for (char ch : d.s) if (yidx[(unsigned char)ch] < 6) vc++;
        return (d.depth * 26 + d.ci) * 5 + vc;
    });
    check_feat("(d, c, VC_transitions(s+c))", [](const Dec& d){
        int tr=0, pr=-1; string sc=d.s+Y_STR[d.ci];
        for (char ch : sc) { int v=(yidx[(unsigned char)ch]<6); if (pr>=0 && v!=pr) tr++; pr=v; }
        return (d.depth * 26 + d.ci) * 5 + tr;
    });
    check_feat("(d, c, trail_C_len(s))", [](const Dec& d){
        int tc=0; for (int i=(int)d.s.size()-1;i>=0;i--) { if (yidx[(unsigned char)d.s[i]]>=6) tc++; else break; }
        return (d.depth * 26 + d.ci) * 5 + tc;
    });
    check_feat("(d, c, q==p3)", [](const Dec& d){ return (d.depth * 26 + d.ci) * 2 + (d.el_ex[5] == d.el_ex[4]); });
    check_feat("(d, c, q_in_s)", [](const Dec& d){
        int qch = d.el_ex[5]; int has = 0;
        if (qch < 26) for (char ch : d.s) if (ch == Y_STR[qch]) has = 1;
        return (d.depth * 26 + d.ci) * 2 + has;
    });
    check_feat("(d, c, s_is_digraph_end)", [](const Dec& d){
        int e = 0;
        if (d.depth >= 2) {
            string t = d.s.substr(d.depth-2);
            if (t=="ch"||t=="sh"||t=="th"||t=="ph"||t=="wh"||t=="gh"||t=="ck"||t=="ng"||t=="qu") e = 1;
        }
        return (d.depth * 26 + d.ci) * 2 + e;
    });
    check_feat("(d, c, s_has_y)", [](const Dec& d){ return (d.depth * 26 + d.ci) * 2 + (d.s.find('y') != string::npos); });
    check_feat("(d, c, s_has_rare_qxzj)", [](const Dec& d){
        int r=0; for (char ch : d.s) if (ch=='q'||ch=='x'||ch=='z'||ch=='j') r=1;
        return (d.depth * 26 + d.ci) * 2 + r;
    });
    check_feat("(d, c, s_has_h)", [](const Dec& d){ return (d.depth * 26 + d.ci) * 2 + (d.s.find('h') != string::npos); });
    check_feat("(d, c, s_has_s)", [](const Dec& d){ return (d.depth * 26 + d.ci) * 2 + (d.s.find('s') != string::npos); });
    check_feat("(d, c, s_has_e)", [](const Dec& d){ return (d.depth * 26 + d.ci) * 2 + (d.s.find('e') != string::npos); });
    check_feat("(d, c, s_is_sorted_pair p2<p3)", [](const Dec& d){
        int a = d.depth>=2 && d.s[d.depth-2] < d.s[d.depth-1];
        return (d.depth * 26 + d.ci) * 2 + a;
    });
    check_feat("(d, c, !k, ci_bucket)", [](const Dec& d){ return (d.depth * 2 + d.k0) * 26 + d.ci; });
    check_feat("(d, p3, last_vowel(s))", [](const Dec& d){
        int lv = 6; for (int i=(int)d.s.size()-1;i>=0;i--) { int y=yidx[(unsigned char)d.s[i]]; if (y<6){lv=y;break;} }
        return (d.depth * 27 + d.el_ex[4]) * 7 + lv;
    });
    check_feat("(d, c, V(p0..p3), last_vowel)", [](const Dec& d){
        int lv = 6; for (int i=(int)d.s.size()-1;i>=0;i--) { int y=yidx[(unsigned char)d.s[i]]; if (y<6){lv=y;break;} }
        int vm = d.el_vc[1] | (d.el_vc[2]<<1) | (d.el_vc[3]<<2) | (d.el_vc[4]<<3);
        return ((d.depth * 26 + d.ci) * 16 + vm) * 7 + lv;
    });
    check_feat("(d, c, c_eq_any_s)", [](const Dec& d){
        return (d.depth * 26 + d.ci) * 2 + (d.s.find(Y_STR[d.ci]) != string::npos);
    });
    check_feat("(d, c, s_len_unique)", [](const Dec& d){
        uint32_t m=0; for (char ch : d.s) m |= (1u<<(ch-'a'));
        return (d.depth * 26 + d.ci) * 5 + __builtin_popcount(m);
    });
    check_feat("(d, c, s_c_len_unique)", [](const Dec& d){
        uint32_t m = 1u<<(Y_STR[d.ci]-'a'); for (char ch : d.s) m |= (1u<<(ch-'a'));
        return (d.depth * 26 + d.ci) * 6 + __builtin_popcount(m);
    });

    // Quick init check on /(a+j+d)/b and /(a+j)/b (NO order loop, instant!)
    cout << "\n=== 3. INSTANT INIT CHECK ON /(a+j)/b & /(a+j+d)/b ===\n";
    for (auto [name, cd, fn] : vector<tuple<string,int,function<double(int,int,int)>>>{
        {"/(6+j)/4",     +5, [](int j,int,int){ return (6+j)*4.0; }},
        {"/(5+j)/4",     +5, [](int j,int,int){ return (5+j)*4.0; }},
        {"/(4+j)/5",     +5, [](int j,int,int){ return (4+j)*5.0; }},
        {"/(5+j)/5",     +5, [](int j,int,int){ return (5+j)*5.0; }},
        {"/(3+j)/6",     +5, [](int j,int,int){ return (3+j)*6.0; }},
        {"/(6+j+d)/4",   +7, [](int j,int d,int){ return (6+j+d)*4.0; }},
        {"/(9+j+d)/3",   +7, [](int j,int d,int){ return (9+j+d)*3.0; }},
        {"/(6+j-d)/4",   +7, [](int j,int d,int){ return (6+j-d)*4.0; }},
        {"/(9+j-d)/3",   +7, [](int j,int d,int){ return (9+j-d)*3.0; }},
        {"/(6+j+!k)/4",  +8, [](int j,int,int k0){ return (6+j+k0)*4.0; }},
        {"/(6+j-!k)/4",  +8, [](int j,int,int k0){ return (6+j-k0)*4.0; }},
        {"/(9+j+d*2)/3", +9, [](int j,int d,int){ return (9+j+d*2)*3.0; }},
    }) {
        double v = eval_lr(cptr, BASE_Z, W0, fn);
        cout << "  " << setw(14) << left << name << " (code+" << cd << ") init=" << showpos << setprecision(2) << (v - base) << noshowpos << " B\n";
    }
    return 0;
}
