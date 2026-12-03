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
Col build_col(int code, const vector<int>* xvals = nullptr) {
    int dig[8], tmp = code;
    for (int i = 0; i < 8; i++) { dig[i] = tmp % 3; tmp /= 3; }
    Col col; col.id.resize(N_DEC);
    unordered_map<uint64_t, int> mp; mp.reserve(16384);
    for (int i = 0; i < N_DEC; i++) {
        uint64_t h = xvals ? (uint64_t)((*xvals)[i] + 10) : 0;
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
    build_decisions();
    init_tbl();
    vector<Col> base_cols; vector<const Col*> cptr;
    vector<double> W0(30);
    for (int j = 0; j < 30; j++) { base_cols.push_back(build_col(BASE_CODES[j])); W0[j] = j / 230.0; }
    for (auto& c : base_cols) cptr.push_back(&c);
    double base = eval_lr(cptr, BASE_Z, W0, [](int,int,int){ return 57.0; });
    cout << "st_d1.json Base: " << fixed << setprecision(3) << base << " B\n\n";

    cout << "=== 1. ULTRA-SHORT PER-J LR SWEEP (1-pass ord) ===\n";
    struct Spec { string js; int cd; function<double(int,int,int)> fn; };
    vector<Spec> specs = {
        {"/++j/4",      +3, [](int j,int,int){ return (j+1)*4.0; }},
        {"/++j/5",      +3, [](int j,int,int){ return (j+1)*5.0; }},
        {"/++j/6",      +3, [](int j,int,int){ return (j+1)*6.0; }},
        {"/++j/7",      +3, [](int j,int,int){ return (j+1)*7.0; }},
        {"/++j/8",      +3, [](int j,int,int){ return (j+1)*8.0; }},
        {"/++j/9",      +3, [](int j,int,int){ return (j+1)*9.0; }},
        {"/(5+j)/4",    +5, [](int j,int,int){ return (5+j)*4.0; }},
        {"/(4+j)/5",    +5, [](int j,int,int){ return (4+j)*5.0; }},
        {"/(5+j)/5",    +5, [](int j,int,int){ return (5+j)*5.0; }},
        {"/(3+j)/6",    +5, [](int j,int,int){ return (3+j)*6.0; }},
        {"/(4+j)/6",    +5, [](int j,int,int){ return (4+j)*6.0; }},
        {"/(2+j)/7",    +5, [](int j,int,int){ return (2+j)*7.0; }},
        {"/(6+j+d)/4",  +7, [](int j,int d,int){ return (6+j+d)*4.0; }},
        {"/(9+j+d)/3",  +7, [](int j,int d,int){ return (9+j+d)*3.0; }},
        {"/(6+j-d)/4",  +7, [](int j,int d,int){ return (6+j-d)*4.0; }},
        {"/(6+j+!k)/4", +8, [](int j,int,int k0){ return (6+j+k0)*4.0; }},
        {"/(6+j-!k)/4", +8, [](int j,int,int k0){ return (6+j-k0)*4.0; }},
    };
    for (const auto& sp : specs) {
        auto cp = cptr; auto Z = BASE_Z;
        double init_v = eval_lr(cp, Z, W0, sp.fn);
        double cur = init_v;
        for (int a = 0; a < 30; a++) {
            vector<double> sc(30, 1e9); atomic<int> nxt(a+1); vector<thread> ts;
            for (int t = 0; t < 8; t++) ts.emplace_back([&]{
                while (true) {
                    int b = nxt.fetch_add(1); if (b >= 30) break;
                    auto cp2 = cp; auto Z2 = Z; swap(cp2[a], cp2[b]); swap(Z2[a], Z2[b]);
                    sc[b] = eval_lr(cp2, Z2, W0, sp.fn);
                }
            });
            for (auto& t : ts) t.join();
            int bb = -1; double bv = cur;
            for (int b = a+1; b < 30; b++) if (sc[b] < bv) { bv = sc[b]; bb = b; }
            if (bb >= 0) { swap(cp[a], cp[bb]); swap(Z[a], Z[bb]); cur = bv; }
        }
        cout << "  " << setw(13) << left << sp.js << " (code+" << sp.cd << ")"
             << " init=" << showpos << setw(6) << setprecision(2) << (init_v - base)
             << " ord=" << setw(6) << (cur - base)
             << " NET=" << setw(6) << (cur - base + sp.cd) << noshowpos << " B\n" << flush;
    }

    // 2. RESIDUAL DIAGNOSTIC on st_d1.json!
    cout << "\n=== 2. SYSTEMATIC RESIDUAL DIAGNOSTIC (WHERE IS BIAS/ENTROPY HIDING?) ===\n";
    vector<double> P;
    eval_lr(cptr, BASE_Z, W0, [](int,int,int){ return 57.0; }, &P);

    // Check calibration by log-odds bucket
    cout << "  Calibration by predicted p bucket (sum(b-p), bits lost if shifted):\n";
    double b_sum[10] = {}, p_sum[10] = {}, cnt_b[10] = {}, ce_b[10] = {};
    for (int i = 0; i < N_DEC; i++) {
        int bk = min(9, (int)(P[i] * 10));
        b_sum[bk] += D[i].b; p_sum[bk] += P[i]; cnt_b[bk]++;
        ce_b[bk] += -log2(D[i].b ? P[i] : 1.0 - P[i]);
    }
    for (int bk = 0; bk < 10; bk++) {
        double mean_b = b_sum[bk] / max(1.0, cnt_b[bk]);
        double mean_p = p_sum[bk] / max(1.0, cnt_b[bk]);
        cout << "    p in [0." << bk << ",0." << bk+1 << "): n=" << setw(6) << (int)cnt_b[bk]
             << " mean_p=" << setprecision(4) << mean_p << " mean_b=" << mean_b
             << " diff=" << showpos << (mean_b - mean_p) << noshowpos
             << " cost=" << setprecision(1) << ce_b[bk]*INV_LOG2_144 << " B\n";
    }

    // Check residual correlation with candidate structural properties of (s, c)!
    auto check_feat = [&](const string& name, function<int(const Dec&)> fn) {
        unordered_map<int, array<double, 3>> mp; // n, sum_b, sum_p
        for (int i = 0; i < N_DEC; i++) {
            int k = fn(D[i]);
            mp[k][0]++; mp[k][1] += D[i].b; mp[k][2] += P[i];
        }
        // Compute KL-divergence-like potential gain from exact bias correction per bucket
        double gain_bits = 0.0;
        for (auto& [k, v] : mp) {
            double n = v[0], sb = v[1], sp = v[2];
            if (n < 5) continue;
            double pb = clamp(sb / n, 1e-6, 1 - 1e-6);
            double pp = clamp(sp / n, 1e-6, 1 - 1e-6);
            gain_bits += n * (pb * log2(pb / pp) + (1 - pb) * log2((1 - pb) / (1 - pp)));
        }
        cout << "    residual_KL " << setw(34) << left << name << ": " << setprecision(2) << (gain_bits * INV_LOG2_144) << " B (" << mp.size() << " buckets)\n";
    };
    cout << "  Residual KL upper-bound (pure bias per bucket on top of st_d1.json):\n";
    check_feat("d, /(.)\\1/.test(s+c)", [](const Dec& d){
        string sc = d.s + Y_STR[d.ci]; int h = 0;
        for (int i=0;i+1<(int)sc.size();i++) if (sc[i]==sc[i+1]) h=1;
        return d.depth * 2 + h;
    });
    check_feat("d, c, /(.)\\1/.test(s+c)", [](const Dec& d){
        string sc = d.s + Y_STR[d.ci]; int h = 0;
        for (int i=0;i+1<(int)sc.size();i++) if (sc[i]==sc[i+1]) h=1;
        return (d.depth * 26 + d.ci) * 2 + h;
    });
    check_feat("d, !k, ci", [](const Dec& d){ return (d.depth * 2 + d.k0) * 26 + d.ci; });
    check_feat("d, k, V(c)", [](const Dec& d){ return (d.depth * 26 + min((int)d.k, 10)) * 2 + (d.ci < 6); });
    check_feat("d, c, q_eq_p3", [](const Dec& d){ return (d.depth * 26 + d.ci) * 2 + (d.el_ex[5] == d.el_ex[4]); });
    check_feat("d, c, V_cnt(s+c)", [](const Dec& d){
        int vc = (d.ci < 6); for (char ch : d.s) if (yidx[(unsigned char)ch] < 6) vc++;
        return (d.depth * 26 + d.ci) * 6 + vc;
    });
    check_feat("d, c, s_is_plural_stem_end", [](const Dec& d){
        // ends in s,x,z,ch,sh
        int e = 0;
        if (d.depth >= 1 && (d.s.back()=='s'||d.s.back()=='x'||d.s.back()=='z')) e = 1;
        if (d.depth >= 2 && d.s.back()=='h' && (d.s[d.depth-2]=='c'||d.s[d.depth-2]=='s')) e = 2;
        return (d.depth * 26 + d.ci) * 3 + e;
    });
    check_feat("d, c, last_vowel(s)", [](const Dec& d){
        int lv = 6;
        for (int i = (int)d.s.size()-1; i >= 0; i--) { int y = yidx[(unsigned char)d.s[i]]; if (y < 6) { lv = y; break; } }
        return (d.depth * 26 + d.ci) * 7 + lv;
    });
    check_feat("d, c, first_vowel(s)", [](const Dec& d){
        int fv = 6;
        for (int i = 0; i < (int)d.s.size(); i++) { int y = yidx[(unsigned char)d.s[i]]; if (y < 6) { fv = y; break; } }
        return (d.depth * 26 + d.ci) * 7 + fv;
    });
    check_feat("d, c, last_consonant(s)", [](const Dec& d){
        int lc = 26;
        for (int i = (int)d.s.size()-1; i >= 0; i--) { int y = yidx[(unsigned char)d.s[i]]; if (y >= 6) { lc = y; break; } }
        return (d.depth * 26 + d.ci) * 27 + lc;
    });
    check_feat("d, c, first_letter s[0]", [](const Dec& d){
        int f0 = d.depth > 0 ? yidx[(unsigned char)d.s[0]] : 26;
        return (d.depth * 26 + d.ci) * 27 + f0;
    });
    check_feat("d, c, VC_transitions(s+c)", [](const Dec& d){
        int tr = 0, prev = -1;
        string sc = d.s + Y_STR[d.ci];
        for (char ch : sc) { int v = (yidx[(unsigned char)ch] < 6); if (prev >= 0 && v != prev) tr++; prev = v; }
        return (d.depth * 26 + d.ci) * 5 + tr;
    });
    check_feat("d, c, s_has_q_x_z_j", [](const Dec& d){
        int r = 0; for (char ch : d.s) if (ch=='q'||ch=='x'||ch=='z'||ch=='j') r = 1;
        return (d.depth * 26 + d.ci) * 2 + r;
    });

    return 0;
}
