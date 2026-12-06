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
#include <chrono>
using namespace std;

static inline bool bad_char(int c) { return c == 10 || c == 13 || c == 34 || c == 92; }
static inline int utf8_len(int c) { return c < 128 ? 1 : (c < 2048 ? 2 : 3); }
static const double INV_LOG2_144 = 1.0 / log2(144.0);
static const double INV_LN2 = 1.0 / log(2.0);
static const int NTHREADS = 3;
static const int MAX_CNT = 16384;

struct Dec {
    uint8_t el_ex[9], el_vc[9];
    uint8_t depth, k0, ci, b, k;
    int q;
    uint8_t f_dbl_pos, f_dbl_rpos, f_dbl_ch, f_dbl_ch_vc, f_dbl_3st, f_dbl_bin;
    uint8_t f_aba_c, f_dbl_now, f_abca_c, f_eq_s0, f_s_search_c, f_s_inc_c, f_s_match_c, f_s_match_vc, f_end_dbl;
    uint8_t f_any_aba, f_any_rep, f_any_gap1, f_q_eq_p3, f_my_es, f_my_v;
    uint8_t f_dfs_s1c, f_dfs_del1, f_dfs_del2, f_dfs_anydel;
    uint8_t f_sib_or, f_prev_k, f_lw_eq, f_no_vowel, f_vcnt, f_last_v, f_trail_c;
    int f_qall_id, f_q2_exact;
};

static vector<string> words;
static unordered_set<string> pre[6];
static string Y_STR;
static int yidx[128];
static vector<Dec> D;
static int N_DEC = 0;

void build_decisions(const string& Y) {
    Y_STR = Y;
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y[i]] = i;
    D.clear(); D.reserve(310000);
    unordered_set<string> visited;
    unordered_map<string, int> qall_mp;
    string last_word = "";

    function<pair<int, uint32_t>(string, uint32_t, int)> rec =
        [&](string s, uint32_t sib_or_mask, int prev_sib_k) -> pair<int, uint32_t> {
        int k = 0, q = -1, qprev = -1, d = (int)s.size();
        uint32_t my_mask = 0, child_sib_or = 0;
        int child_prev_k = 0;
        string qall = "";
        int has_dbl_s = 0;
        for (int u = 0; u + 1 < d; u++) if (s[u] == s[u+1]) has_dbl_s = 1;
        int end_dbl_s = (d >= 2 && s[d-1] == s[d-2]);
        int vcnt_s = 0, last_v_s = 6, trail_c_s = 0;
        for (int u = 0; u < d; u++) {
            int yi = yidx[(unsigned char)s[u]];
            if (yi < 6) { vcnt_s++; last_v_s = yi; trail_c_s = 0; }
            else trail_c_s++;
        }

        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci];
            string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;

            Dec dec{};
            dec.depth = d; dec.k0 = (k == 0); dec.ci = ci; dec.b = b; dec.k = k; dec.q = q;
            dec.el_ex[0] = ci; dec.el_vc[0] = (ci < 6);
            for (int p = 0; p < 4; p++) {
                int sp_idx = p - (4 - d);
                if (sp_idx < 0) { dec.el_ex[1+p] = 26; dec.el_vc[1+p] = 1; }
                else { int ch = (unsigned char)s[sp_idx]; dec.el_ex[1+p] = yidx[ch]; dec.el_vc[1+p] = (yidx[ch] < 6); }
            }
            dec.el_ex[5] = (q < 0 ? 26 : yidx[q]);
            dec.el_vc[5] = (q < 0 ? 1 : (yidx[q] < 6));
            dec.el_ex[6] = (d == 4) ? (4 + ci) : d;
            dec.el_vc[6] = (d == 4) ? (ci < 6) : 1;
            dec.el_ex[7] = k; dec.el_vc[7] = 1;

            int dpos = -1, dch = 26;
            for (int u = 0; u + 1 < (int)sc.size(); u++) if (sc[u] == sc[u+1]) { dpos = u; dch = yidx[(unsigned char)sc[u]]; break; }
            dec.el_ex[8] = (dpos >= 0); dec.el_vc[8] = 1;
            dec.f_dbl_bin = (dpos >= 0);
            dec.f_dbl_pos = dpos + 1;
            dec.f_dbl_rpos = (dpos < 0) ? 0 : (dpos + 4 - d + 1);
            dec.f_dbl_ch = dch;
            dec.f_dbl_ch_vc = (dch < 26) ? (dch < 6) : 1;
            int dbl_now = (d > 0 && s[d-1] == c);
            dec.f_dbl_3st = has_dbl_s ? 2 : (dbl_now ? 1 : 0);
            dec.f_aba_c = (d >= 2 && s[d-2] == c);
            dec.f_dbl_now = dbl_now;
            dec.f_abca_c = (d >= 3 && s[d-3] == c);
            dec.f_eq_s0 = (d >= 1 && s[0] == c);
            auto fpos = s.find(c);
            dec.f_s_search_c = (fpos == string::npos) ? 0 : (int)fpos + 1;
            dec.f_s_inc_c = (fpos != string::npos);
            dec.f_s_match_c = (fpos != string::npos) ? ci + 1 : 0;
            dec.f_s_match_vc = (fpos != string::npos) ? (ci < 6) : 1;
            dec.f_end_dbl = end_dbl_s;
            int aba = 0, gap1 = 0, anyrep = 0;
            for (int u = 0; u < (int)sc.size(); u++) {
                for (int w = u + 1; w < (int)sc.size(); w++) if (sc[u] == sc[w]) {
                    anyrep = 1;
                    if (w - u == 2) aba = 1;
                    if (w - u <= 2) gap1 = 1;
                }
            }
            dec.f_any_aba = aba;
            dec.f_any_gap1 = gap1;
            dec.f_any_rep = anyrep;
            dec.f_q_eq_p3 = (d > 0 && q >= 0 && q == s[d-1]);
            dec.f_my_es = (((my_mask >> yidx['e']) & 1) << 1) | ((my_mask >> yidx['s']) & 1);
            dec.f_my_v = (my_mask & 63) != 0;

            int s1c = (d >= 1 && visited.count(sc.substr(1)));
            int del1 = (d >= 2 && visited.count(sc.substr(0, 1) + sc.substr(2)));
            int del2 = (d >= 3 && visited.count(sc.substr(0, 2) + sc.substr(3)));
            dec.f_dfs_s1c = s1c; dec.f_dfs_del1 = del1; dec.f_dfs_del2 = del2;
            dec.f_dfs_anydel = (s1c || del1 || del2);
            dec.f_sib_or = (sib_or_mask >> ci) & 1;
            dec.f_prev_k = min(prev_sib_k, 6);
            dec.f_lw_eq = (last_word.size() == 5 && last_word[d] == c);
            int nv = (vcnt_s == 0 && ci >= 6);
            dec.f_no_vowel = nv;
            dec.f_vcnt = vcnt_s;
            dec.f_last_v = last_v_s;
            dec.f_trail_c = trail_c_s;
            dec.f_q2_exact = (qprev < 0 ? 26 : yidx[qprev]) * 27 + (q < 0 ? 26 : yidx[q]);
            auto itq = qall_mp.find(qall);
            if (itq == qall_mp.end()) { int id = (int)qall_mp.size(); qall_mp[qall] = id; dec.f_qall_id = id; }
            else dec.f_qall_id = itq->second;

            D.push_back(dec);
            if (b) {
                visited.insert(sc);
                my_mask |= (1u << ci);
                qall.push_back(c);
                if (d < 4) {
                    auto res = rec(sc, child_sib_or, child_prev_k);
                    child_sib_or |= res.second;
                    child_prev_k = res.first;
                } else {
                    last_word = sc;
                }
                qprev = q; q = c; k++;
            }
        }
        return {k, my_mask};
    };
    rec("", 0, 0);
    N_DEC = (int)D.size();
}

struct Col { vector<int> id; int n = 0; };

Col build_col9(int code, const vector<int>* rep8_ex = nullptr, const vector<int>* rep8_vc = nullptr,
               const vector<int>* extra10 = nullptr, int d9 = 0,
               function<int(int)> cls_override = nullptr) {
    int dig[9], tmp = code;
    for (int i = 0; i < 9; i++) { dig[i] = tmp % 3; tmp /= 3; }
    Col col; col.id.resize(N_DEC);
    int ex_cnt = 0; for (int i = 0; i < 9; i++) if (dig[i] == 1) ex_cnt++;
    uint32_t cap = (ex_cnt >= 4) ? 131072 : (ex_cnt == 3 ? 65536 : (ex_cnt <= 1 ? 2048 : 16384));
    vector<uint64_t> keys(cap, UINT64_MAX); vector<int> vals(cap);
    uint32_t mask = cap - 1; int sz = 0, shift = 64 - __builtin_ctz(cap);
    auto grow = [&]() {
        uint32_t ncap = cap * 2, nmask = ncap - 1; int nsh = 64 - __builtin_ctz(ncap);
        vector<uint64_t> nk(ncap, UINT64_MAX); vector<int> nv(ncap);
        for (uint32_t i = 0; i < cap; i++) if (keys[i] != UINT64_MAX) {
            uint32_t p = (uint32_t)((keys[i] * 11400714819323198485ULL) >> nsh);
            while (nk[p] != UINT64_MAX) p = (p + 1) & nmask;
            nk[p] = keys[i]; nv[p] = vals[i];
        }
        keys.swap(nk); vals.swap(nv); cap = ncap; mask = nmask; shift = nsh;
    };
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; uint64_t h = 1469598103934665603ULL;
        for (int j = 0; j < 9; j++) {
            uint64_t v = 0;
            if (j == 8 && rep8_ex) {
                v = (dig[8] == 1) ? (*rep8_ex)[i] + 1 : (dig[8] == 2 && rep8_vc ? (*rep8_vc)[i] + 1 : 0);
            } else if (dig[j] == 2 && cls_override) {
                int raw = -1;
                if (j == 0) raw = d.el_ex[0];
                else if (j >= 1 && j <= 4) raw = (d.el_ex[j] < 26 ? (int)d.el_ex[j] : -1);
                else if (j == 5) raw = (d.el_ex[5] < 26 ? (int)d.el_ex[5] : -1);
                else if (j == 6) raw = (d.depth == 4 ? (int)d.ci : -1);
                else raw = -1;
                v = (uint64_t)(cls_override(raw) + 10);
            } else {
                v = (dig[j] == 1) ? d.el_ex[j] + 1 : (dig[j] == 2 ? d.el_vc[j] + 1 : 0);
            }
            h = (h ^ v) * 1099511628211ULL;
        }
        if (d9 && extra10) {
            uint64_t v = (*extra10)[i] + 1;
            h = (h ^ v) * 1099511628211ULL;
        }
        if (sz * 2 >= (int)cap) grow();
        uint32_t p = (uint32_t)((h * 11400714819323198485ULL) >> shift);
        while (keys[p] != UINT64_MAX && keys[p] != h) p = (p + 1) & mask;
        if (keys[p] == UINT64_MAX) { keys[p] = h; vals[p] = sz * 2; col.id[i] = sz * 2; sz++; }
        else col.id[i] = vals[p];
    }
    col.n = sz; return col;
}

// Fast precomputed tables for a given (I, a0, a1, eps, pos_pow) family indexed by z in [0..127]
struct ZTables {
    double ln0[128][MAX_CNT], pn0[128][MAX_CNT];
    double ln1[128][MAX_CNT], pn1[128][MAX_CNT];
    double Iv[128], a0v[128], a1v[128];
    double eps; bool pos_pow;
    void build(function<double(int)> fI, function<double(int)> fa0, function<double(int)> fa1, double e, bool pp) {
        eps = e; pos_pow = pp;
        double sgn = pp ? 1.0 : -1.0;
        for (int z = 0; z < 128; z++) {
            Iv[z] = fI(z); a0v[z] = fa0(z); a1v[z] = fa1(z);
            double I = Iv[z], a0 = a0v[z], a1 = a1v[z];
            for (int k = 0; k < MAX_CNT; k++) {
                double vn = k * I + a0;
                ln0[z][k] = log(vn);
                pn0[z][k] = pow(vn, sgn * eps);
                double vd = k + a1;
                ln1[z][k] = log(vd);
                pn1[z][k] = pow(vd, -sgn * eps);
            }
        }
    }
};

static ZTables ZT;

double eval_zt(const vector<const Col*>& cols, const vector<int>& Z, const vector<double>& w0,
               const vector<double>& lrm, double lr_d = 0.0, double t_gamma = 1.0, double t_off = 1.0) {
    int n = (int)cols.size();
    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j]->n, 0);
    double wts[10][64]; bool init[10] = {};
    double lg[64]; int ix[64];
    double inv_lr[64];
    for (int j = 0; j < n; j++) inv_lr[j] = 1.0 / lrm[j];
    double sgn = ZT.pos_pow ? 1.0 : -1.0;
    double nats = 0.0;
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; int sk = d.depth * 2 + d.k0;
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = w0[j]; }
        double* w = wts[sk]; double logt = 0.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j]->id[i]; ix[j] = k;
            int n0 = cnt[j][k], n1 = cnt[j][k + 1], z = Z[j];
            double ly, pn, pd;
            if (n0 < MAX_CNT) { ly = ZT.ln0[z][n0]; pn = ZT.pn0[z][n0]; }
            else { double v = n0 * ZT.Iv[z] + ZT.a0v[z]; ly = log(v); pn = pow(v, sgn * ZT.eps); }
            if (n1 < MAX_CNT) { ly -= ZT.ln1[z][n1]; pd = ZT.pn1[z][n1]; }
            else { double v = n1 + ZT.a1v[z]; ly -= log(v); pd = pow(v, -sgn * ZT.eps); }
            lg[j] = ZT.pos_pow ? (pn * pd - 1.0) : (1.0 - pn * pd);
            logt += w[j] * ly;
        }
        double p = 1.0 / (t_off + exp(t_gamma * logt));
        int b = d.b; nats -= log(b ? p : 1.0 - p);
        double er = b - p;
        if (lr_d == 0.0) {
            for (int j = 0; j < n; j++) { w[j] -= er * lg[j] * inv_lr[j]; cnt[j][ix[j] + b]++; }
        } else {
            double da = lr_d * (d.depth - 4);
            for (int j = 0; j < n; j++) { w[j] -= er * lg[j] / (lrm[j] + da); cnt[j][ix[j] + b]++; }
        }
    }
    return nats * INV_LN2 * INV_LOG2_144;
}

// Per-j custom a0 table eval (for testing a0(j))
double eval_custom_a0(const vector<const Col*>& cols, const vector<int>& Z, const vector<double>& a0j,
                      const vector<double>& w0, const vector<double>& lrm) {
    int n = (int)cols.size();
    vector<vector<double>> ln0(n, vector<double>(MAX_CNT)), pn0(n, vector<double>(MAX_CNT));
    double sgn = ZT.pos_pow ? 1.0 : -1.0;
    for (int j = 0; j < n; j++) {
        double I = ZT.Iv[Z[j]], a0 = a0j[j];
        for (int k = 0; k < MAX_CNT; k++) {
            double v = k * I + a0;
            ln0[j][k] = log(v); pn0[j][k] = pow(v, sgn * ZT.eps);
        }
    }
    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j]->n, 0);
    double wts[10][64]; bool init[10] = {};
    double lg[64]; int ix[64];
    double inv_lr[64]; for (int j = 0; j < n; j++) inv_lr[j] = 1.0 / lrm[j];
    double nats = 0.0;
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; int sk = d.depth * 2 + d.k0;
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = w0[j]; }
        double* w = wts[sk]; double logt = 0.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j]->id[i]; ix[j] = k;
            int n0 = cnt[j][k], n1 = cnt[j][k + 1], z = Z[j];
            double ly, pn, pd;
            if (n0 < MAX_CNT) { ly = ln0[j][n0]; pn = pn0[j][n0]; }
            else { double v = n0 * ZT.Iv[z] + a0j[j]; ly = log(v); pn = pow(v, sgn * ZT.eps); }
            if (n1 < MAX_CNT) { ly -= ZT.ln1[z][n1]; pd = ZT.pn1[z][n1]; }
            else { double v = n1 + ZT.a1v[z]; ly -= log(v); pd = pow(v, -sgn * ZT.eps); }
            lg[j] = ZT.pos_pow ? (pn * pd - 1.0) : (1.0 - pn * pd);
            logt += w[j] * ly;
        }
        double p = 1.0 / (1.0 + exp(logt));
        int b = d.b; nats -= log(b ? p : 1.0 - p);
        double er = b - p;
        for (int j = 0; j < n; j++) { w[j] -= er * lg[j] * inv_lr[j]; cnt[j][ix[j] + b]++; }
    }
    return nats * INV_LN2 * INV_LOG2_144;
}

vector<int> parse_arr(const string& s, const string& key) {
    auto p = s.find("\"" + key + "\""); p = s.find('[', p) + 1; auto q = s.find(']', p);
    string sub = s.substr(p, q - p); vector<int> out; size_t i = 0;
    while (i < sub.size()) {
        while (i < sub.size() && !isdigit(sub[i]) && sub[i] != '-') i++;
        if (i >= sub.size()) break; size_t j = i;
        while (j < sub.size() && (isdigit(sub[j]) || sub[j] == '-')) j++;
        out.push_back(stoi(sub.substr(i, j - i))); i = j;
    }
    return out;
}
string parse_str(const string& s, const string& key) {
    auto p = s.find("\"" + key + "\""); p = s.find(':', p) + 1; p = s.find('"', p) + 1;
    return s.substr(p, s.find('"', p) - p);
}

void run_par(int njobs, function<void(int)> fn) {
    atomic<int> nxt(0); vector<thread> ts;
    for (int t = 0; t < NTHREADS; t++) ts.emplace_back([&]{ while (true) { int i = nxt.fetch_add(1); if (i >= njobs) break; fn(i); } });
    for (auto& t : ts) t.join();
}

// Fast ordering: try reverse + 2 passes of strided swaps (~180 evals total, ~2s)
double opt_order(vector<const Col*>& cols, vector<int>& Z, const vector<double>& w0, const vector<double>& lrm, double lr_d = 0.0, int max_passes = 2) {
    int n = (int)cols.size();
    double cur = eval_zt(cols, Z, w0, lrm, lr_d);
    // Try reverse
    {
        auto c2 = cols; auto z2 = Z;
        reverse(c2.begin(), c2.end()); reverse(z2.begin(), z2.end());
        double vr = eval_zt(c2, z2, w0, lrm, lr_d);
        if (vr < cur) { cur = vr; cols = c2; Z = z2; }
    }
    vector<pair<int,int>> pairs;
    for (int gap : {1, 2, 4, 8, 15})
        for (int a = 0; a + gap < n; a++) pairs.push_back({a, a + gap});
    for (int step = 0; step < max_passes; step++) {
        vector<double> sc(pairs.size());
        run_par((int)pairs.size(), [&](int idx) {
            auto c2 = cols; auto z2 = Z;
            swap(c2[pairs[idx].first], c2[pairs[idx].second]);
            swap(z2[pairs[idx].first], z2[pairs[idx].second]);
            sc[idx] = eval_zt(c2, z2, w0, lrm, lr_d);
        });
        // Greedily apply top non-overlapping improvements? Just take best 1 per pass, up to 4 passes
        int bi = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
        if (sc[bi] < cur - 0.03) {
            cur = sc[bi];
            swap(cols[pairs[bi].first], cols[pairs[bi].second]);
            swap(Z[pairs[bi].first], Z[pairs[bi].second]);
        } else break;
    }
    return cur;
}

// Fast Z coordinate descent using current ZT
double opt_Z(const vector<const Col*>& cols, vector<int>& Z, const vector<double>& w0, const vector<double>& lrm, int min_z = 1, bool full = false) {
    int n = (int)cols.size();
    double cur = eval_zt(cols, Z, w0, lrm);
    vector<int> zall;
    if (full) {
        for (int z = min_z; z < 128; z++) if (!bad_char(z)) zall.push_back(z);
    }
    for (int j = 0; j < n; j++) {
        vector<int> zc;
        if (full) zc = zall;
        else {
            int base_z = Z[j];
            for (int dz : {-16, -8, -4, -2, -1, 1, 2, 4, 8, 16}) {
                int z = base_z + dz;
                if (z >= min_z && z < 128 && !bad_char(z)) zc.push_back(z);
            }
            for (int z : {2, 24, 48, 72, 96})
                if (z >= min_z && !bad_char(z)) zc.push_back(z);
            sort(zc.begin(), zc.end()); zc.erase(unique(zc.begin(), zc.end()), zc.end());
        }
        vector<double> sc(zc.size());
        run_par((int)zc.size(), [&](int idx) {
            auto z2 = Z; z2[j] = zc[idx];
            sc[idx] = eval_zt(cols, z2, w0, lrm);
        });
        int bi = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
        if (sc[bi] < cur - 0.005) { cur = sc[bi]; Z[j] = zc[bi]; }
    }
    return cur;
}

int main() {
    auto t0 = chrono::steady_clock::now();
    ifstream wf("/Users/senokay/Works/git/golfhorse/wordle/wordle.txt");
    string w;
    while (wf >> w) { words.push_back(w); for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l)); }

    ifstream sf("/Users/senokay/Works/git/golfhorse/wordle/exp/k/base_9907.json");
    string js((istreambuf_iterator<char>(sf)), istreambuf_iterator<char>());
    string Y = parse_str(js, "Y");
    vector<int> codes = parse_arr(js, "codes");
    vector<int> Z0 = parse_arr(js, "Z");
    int n = (int)codes.size();

    build_decisions(Y);
    vector<Col> base_cols_obj(n);
    vector<const Col*> base_cols(n);
    for (int j = 0; j < n; j++) { base_cols_obj[j] = build_col9(codes[j]); base_cols[j] = &base_cols_obj[j]; }

    auto fI_base = [](int z){ return pow(2.0, 1.0 - z % 8); };
    auto fa0_base = [](int z){ (void)z; return 0.2; };
    auto fa1_base = [](int z){ return pow(0.9, z) * 225.0; };
    ZT.build(fI_base, fa0_base, fa1_base, 0.03, false);

    vector<double> w0_base(n), lr_base(n);
    for (int j = 0; j < n; j++) { w0_base[j] = j / 240.0; lr_base[j] = 7.0 + j; }
    double base = eval_zt(base_cols, Z0, w0_base, lr_base);
    auto dt_ms = chrono::duration_cast<chrono::milliseconds>(chrono::steady_clock::now() - t0).count();
    cout << fixed << setprecision(4) << "BASE (9907 replica): " << base << " B (n=" << n << ", setup+1eval=" << dt_ms << "ms)" << endl;

    // 1. REMAINING GRADIENT + LR + ORDER SWEEP
    cout << "\n=== 1B. REMAINING GRADIENT + LR + ORDER + W0 SWEEP ===" << endl;
    struct GradTest { string nm; int cd; double eps; bool pp; double lra; double lrb; double lrd; double w0d; int w0_mode; };
    // w0_mode: 0: j/w0d, 1: const w0d, 2: z/w0d
    vector<GradTest> gtests = {
        {"(F[j]**.1-1)/6/++j",    -2, 0.1,   true,  6.0,  6.0, 0.0, 240.0, 0},
        {"(F[j]**.02-1)/(5+j+d)", +1, 0.02,  true,  5.0,  1.0, 1.0, 240.0, 0},
        {"(F[j]**.02-1)/(6+j+d)", +1, 0.02,  true,  6.0,  1.0, 1.0, 240.0, 0},
        {"(F[j]**.02-1)/(35-j)",   0, 0.02,  true, 35.0, -1.0, 0.0, 240.0, 0},
        {"(F[j]**.02-1)/(32-j)",   0, 0.02,  true, 32.0, -1.0, 0.0, 240.0, 0},
        {"(F[j]**.02-1)/(3+j) w0=j/99", -2, 0.02, true, 3.0, 1.0, 0.0, 99.0, 0},
        {"(F[j]**.02-1)/(3+j) w0=z/999",-1, 0.02, true, 3.0, 1.0, 0.0, 999.0, 2},
        {"(F[j]**.02-1)/(3+j) w0=z/6e2",-1, 0.02, true, 3.0, 1.0, 0.0, 600.0, 2},
        {"(F[j]**.02-1)/(3+j) w0=.05",  -3, 0.02, true, 3.0, 1.0, 0.0, 0.05, 1},
    };
    for (auto& g : gtests) {
        ZT.build(fI_base, fa0_base, fa1_base, g.eps, g.pp);
        auto cols = base_cols; auto Z = Z0;
        vector<double> w0(n), lrm(n);
        for (int j = 0; j < n; j++) {
            lrm[j] = g.lra + g.lrb * j;
            if (g.w0_mode == 0) w0[j] = j / g.w0d;
            else if (g.w0_mode == 1) w0[j] = g.w0d;
            else w0[j] = Z[j] / g.w0d;
        }
        double v_init = eval_zt(cols, Z, w0, lrm, g.lrd);
        double v_ord = opt_order(cols, Z, w0, lrm, g.lrd, 2);
        if (g.w0_mode == 2) {
            for (int j = 0; j < n; j++) w0[j] = Z[j] / g.w0d;
            v_ord = eval_zt(cols, Z, w0, lrm, g.lrd);
        }
        cout << "  " << setw(28) << left << g.nm << right << " (code" << showpos << setw(3) << g.cd << noshowpos
             << ") init=" << showpos << setw(7) << (v_init - base)
             << " ord=" << setw(7) << (v_ord - base)
             << " NET=" << setw(7) << (v_ord - base + g.cd) << noshowpos << " B" << endl;
    }

    // 2. I, a1, a0 FORMULA SWEEP WITH ANALYTICAL REMAP + FAST Z-RETUNE
    cout << "\n=== 2. I / a1 / a0 FORMULAS (REMAP + FAST Z-RETUNE) ===" << endl;
    struct PTest { string nm; int cd; function<double(int)> fI, fa0, fa1; int minz; };
    vector<PTest> ptests = {
        {".5**(z%8) *203",       -1, [](int z){return pow(0.5, z%8);}, [](int){return 0.2;}, [](int z){return pow(0.9, z)*203.0;}, 0},
        {".5**(z%8) *225",       -1, [](int z){return pow(0.5, z%8);}, [](int){return 0.2;}, [](int z){return pow(0.9, z)*225.0;}, 0},
        {".5**(z%7) *203",       -1, [](int z){return pow(0.5, z%7);}, [](int){return 0.2;}, [](int z){return pow(0.9, z)*203.0;}, 0},
        {".5**(z%6) *203",       -1, [](int z){return pow(0.5, z%6);}, [](int){return 0.2;}, [](int z){return pow(0.9, z)*203.0;}, 0},
        {"2**(1-z%7) *225",       0, [](int z){return pow(2.0, 1.0-z%7);}, [](int){return 0.2;}, [](int z){return pow(0.9, z)*225.0;}, 0},
        {"2**(1-z%6) *225",       0, [](int z){return pow(2.0, 1.0-z%6);}, [](int){return 0.2;}, [](int z){return pow(0.9, z)*225.0;}, 0},
        {"2**(1-z%9) *225",       0, [](int z){return pow(2.0, 1.0-z%9);}, [](int){return 0.2;}, [](int z){return pow(0.9, z)*225.0;}, 0},
        {"a1=.9**z*99",          -1, fI_base, fa0_base, [](int z){return pow(0.9, z)*99.0;}, 0},
        {"a1=.89**z*225",        +1, fI_base, fa0_base, [](int z){return pow(0.89, z)*225.0;}, 0},
        {"a1=.91**z*225",        +1, fI_base, fa0_base, [](int z){return pow(0.91, z)*225.0;}, 0},
        {"a1=.92**z*225",        +1, fI_base, fa0_base, [](int z){return pow(0.92, z)*225.0;}, 0},
        {"a0=1/z",               +1, fI_base, [](int z){return 1.0/max(1,z);}, fa1_base, 1},
        {"a0=2/z",               +1, fI_base, [](int z){return 2.0/max(1,z);}, fa1_base, 1},
        {"a0=4/z",               +1, fI_base, [](int z){return 4.0/max(1,z);}, fa1_base, 1},
        {"a0=6/z",               +1, fI_base, [](int z){return 6.0/max(1,z);}, fa1_base, 1},
        {"a0=8/z",               +1, fI_base, [](int z){return 8.0/max(1,z);}, fa1_base, 1},
        {"a0=9/z",               +1, fI_base, [](int z){return 9.0/max(1,z);}, fa1_base, 1},
        {"a0=z/3e2",             +3, fI_base, [](int z){return z/300.0;}, fa1_base, 1},
        {"a0=.9**z*4",           +4, fI_base, [](int z){return pow(0.9, z)*4.0;}, fa1_base, 0},
        {"(n0+.2)*I",            +2, fI_base, [](int z){return 0.2*pow(2.0, 1.0-z%8);}, fa1_base, 0},
        {"(n0+.3)*I",            +2, fI_base, [](int z){return 0.3*pow(2.0, 1.0-z%8);}, fa1_base, 0},
        {"-~F[e+0]*.5**(z%8)",   -4, [](int z){return pow(0.5, z%8);}, [](int z){return pow(0.5, z%8);}, [](int z){return pow(0.9, z)*203.0;}, 0},
        {"a0=.15",               +1, fI_base, [](int){return 0.15;}, fa1_base, 0},
        {"a0=.25",               +1, fI_base, [](int){return 0.25;}, fa1_base, 0},
        {"a0=.3",                 0, fI_base, [](int){return 0.3;}, fa1_base, 0},
    };
    for (auto& pt : ptests) {
        ZT.build(pt.fI, pt.fa0, pt.fa1, 0.03, false);
        auto Z = Z0;
        for (int j = 0; j < n; j++) {
            double ti = log(fI_base(Z0[j])), ta = log(fa1_base(Z0[j]));
            double bd = 1e18; int bz = max(pt.minz, Z0[j]);
            for (int z = pt.minz; z < 128; z++) if (!bad_char(z)) {
                double d = 2.0 * pow(log(pt.fI(z)) - ti, 2) + pow(log(pt.fa1(z)) - ta, 2);
                if (d < bd) { bd = d; bz = z; }
            }
            Z[j] = bz;
        }
        double v0 = eval_zt(base_cols, Z, w0_base, lr_base);
        double v1 = (v0 - base < 25.0) ? opt_Z(base_cols, Z, w0_base, lr_base, pt.minz, false) : v0;
        cout << "  " << setw(22) << left << pt.nm << right << " (code" << showpos << setw(3) << pt.cd << noshowpos
             << ") remap=" << showpos << setw(7) << (v0 - base)
             << " ztune=" << setw(7) << (v1 - base)
             << " NET=" << setw(7) << (v1 - base + pt.cd) << noshowpos << " B" << endl;
    }

    // 2B. a0(j) tests & oracle inspection
    ZT.build(fI_base, fa0_base, fa1_base, 0.03, false);
    cout << "\n=== 2B. a0(j) FORMULAS & CALIBRATION ===" << endl;
    for (auto [nm, cd, fn] : vector<tuple<string, int, function<double(int)>>>{
        {"a0=(j+1)/99", +5, [](int j){return (j+1)/99.0;}},
        {"a0=1/(3+j)",  +4, [](int j){return 1.0/(3+j);}},
        {"a0=2/(3+j)",  +4, [](int j){return 2.0/(3+j);}},
        {"a0=3/(3+j)",  +4, [](int j){return 3.0/(3+j);}},
        {"a0=5/(7+j)",  +4, [](int j){return 5.0/(7+j);}},
        {"a0=4/(7+j)",  +4, [](int j){return 4.0/(7+j);}},
    }) {
        vector<double> a0j(n); for (int j = 0; j < n; j++) a0j[j] = fn(j);
        double v = eval_custom_a0(base_cols, Z0, a0j, w0_base, lr_base);
        cout << "  " << setw(16) << left << nm << right << " (code" << showpos << setw(3) << cd << noshowpos
             << ") init=" << showpos << setw(7) << (v - base) << noshowpos << " B" << endl;
    }
    for (double tg : {0.96, 0.98, 1.02, 1.04, 1.06}) {
        double v = eval_zt(base_cols, Z0, w0_base, lr_base, 0.0, tg, 1.0);
        cout << "  t_gamma=" << tg << ": " << showpos << (v - base) << noshowpos << " B" << endl;
    }
    for (double to : {0.95, 0.98, 1.02, 1.05, 1.08}) {
        double v = eval_zt(base_cols, Z0, w0_base, lr_base, 0.0, 1.0, to);
        cout << "  t_off=" << to << ": " << showpos << (v - base) << noshowpos << " B" << endl;
    }

    // 3. CLASS FUNCTION VARIANTS (Y.search(x)<6 replacements)
    cout << "\n=== 3. CLASS FUNCTION VARIANTS (WITH Z-RETUNE) ===" << endl;
    for (auto [nm, cd, fn] : vector<tuple<string, int, function<int(int)>>>{
        {"Y.search(x)<5",  0, [](int r){return r < 5;}},
        {"Y.search(x)<7",  0, [](int r){return r < 7;}},
        {"Y.search(x)<8",  0, [](int r){return r < 8;}},
        {"Y.search(x)<9",  0, [](int r){return r < 9;}},
        {"Y.search(x)>>3",+1, [](int r){return r >> 3;}},
        {"Y.search(x)>>4",+1, [](int r){return r >> 4;}},
        {"Y.search(x)/6|0",+2,[](int r){return r / 6;}},
        {"Y.search(x)/8|0",+2,[](int r){return r / 8;}},
        {"Y.search(x)/9|0",+2,[](int r){return r / 9;}},
    }) {
        vector<Col> co(n); vector<const Col*> cp(n);
        for (int j = 0; j < n; j++) { co[j] = build_col9(codes[j], nullptr, nullptr, nullptr, 0, fn); cp[j] = &co[j]; }
        auto Z = Z0;
        double v0 = eval_zt(cp, Z, w0_base, lr_base);
        double v1 = opt_Z(cp, Z, w0_base, lr_base);
        cout << "  " << setw(18) << left << nm << right << " (code" << showpos << setw(3) << cd << noshowpos
             << ") init=" << showpos << setw(7) << (v0 - base)
             << " ztuned=" << setw(7) << (v1 - base)
             << " NET=" << setw(7) << (v1 - base + cd) << noshowpos << " B" << endl;
    }

    // 4. 9TH-ELEMENT REPLACEMENTS
    cout << "\n=== 4. 9TH-ELEMENT REPLACEMENTS (Z-RETUNE + 4-MUT) ===" << endl;
    auto extract = [&](function<int(const Dec&)> fn) {
        vector<int> v(N_DEC); for (int i = 0; i < N_DEC; i++) v[i] = fn(D[i]); return v;
    };
    auto test_rep9 = [&](string name, int code_delta, const vector<int>& ex, const vector<int>* vc = nullptr) {
        vector<Col> cols_obj(n); vector<const Col*> cols(n);
        for (int j = 0; j < n; j++) { cols_obj[j] = build_col9(codes[j], &ex, vc); cols[j] = &cols_obj[j]; }
        auto Z = Z0;
        double init_v = eval_zt(cols, Z, w0_base, lr_base);
        double cur = opt_Z(cols, Z, w0_base, lr_base);
        vector<int> cur_codes = codes;
        int extra_T = 0;
        for (int m = 0; m < 4; m++) {
            vector<pair<int,int>> jobs;
            for (int j = 0; j < n; j++) {
                int od = (cur_codes[j] / 6561) % 3;
                if (od != 1) jobs.push_back({j, 1});
                if (vc && od != 2) jobs.push_back({j, 2});
                if (od != 0) jobs.push_back({j, 0});
            }
            vector<double> sc(jobs.size(), 1e18);
            run_par((int)jobs.size(), [&](int idx) {
                int j = jobs[idx].first, nd = jobs[idx].second;
                int od = (cur_codes[j] / 6561) % 3;
                int nc = cur_codes[j] + (nd - od) * 6561;
                if (nc <= 0 || bad_char(nc)) return;
                Col ncol = build_col9(nc, &ex, vc);
                auto cc = cols; cc[j] = &ncol;
                int dt = utf8_len(nc) - utf8_len(cur_codes[j]);
                sc[idx] = eval_zt(cc, Z, w0_base, lr_base) + extra_T + dt;
            });
            int bi = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (bi < (int)jobs.size() && sc[bi] < cur + extra_T - 0.05) {
                int bj = jobs[bi].first, bd = jobs[bi].second;
                int od = (cur_codes[bj] / 6561) % 3;
                int nc = cur_codes[bj] + (bd - od) * 6561;
                extra_T += utf8_len(nc) - utf8_len(cur_codes[bj]);
                cur_codes[bj] = nc;
                cols_obj[bj] = build_col9(nc, &ex, vc); cols[bj] = &cols_obj[bj];
                cur = sc[bi] - extra_T;
            } else break;
        }
        cur = opt_Z(cols, Z, w0_base, lr_base);
        cout << "  " << setw(30) << left << name << right << " (code" << showpos << setw(3) << code_delta << noshowpos
             << ") init=" << showpos << setw(7) << (init_v - base) << " z+mut=" << setw(7) << (cur - base)
             << " T" << setw(3) << extra_T << " NET=" << setw(7) << (cur - base + extra_T + code_delta) << noshowpos << " B" << endl;
    };
    auto v_dpos = extract([](const Dec& d){ return d.f_dbl_pos; });
    auto v_dbin = extract([](const Dec& d){ return d.f_dbl_bin; });
    auto v_drpos = extract([](const Dec& d){ return d.f_dbl_rpos; });
    auto v_dch = extract([](const Dec& d){ return d.f_dbl_ch; });
    auto v_dch_vc = extract([](const Dec& d){ return d.f_dbl_ch_vc; });
    auto v_d3 = extract([](const Dec& d){ return d.f_dbl_3st; });
    auto v_gap1 = extract([](const Dec& d){ return d.f_any_gap1; });
    auto v_anyrep = extract([](const Dec& d){ return d.f_any_rep; });
    test_rep9("(s+c).search(/(.)\\1/)", +4, v_dpos);
    test_rep9("Y[(s+c).search(/(.)\\1/)+6]", +9, v_dpos, &v_dbin);
    test_rep9("dbl_rpos", +8, v_drpos);
    test_rep9("/(.)\\1/.test(s+c)&&RegExp.$1", +11, v_dch, &v_dch_vc);
    test_rep9("3st (no/in_s/now)", +10, v_d3);
    test_rep9("3st + dig2=has_dbl", +14, v_d3, &v_dbin);
    test_rep9("/(.).?\\1/.test(s+c)", +2, v_gap1);
    test_rep9("/(.).*\\1/.test(s+c)", +2, v_anyrep);

    // 5. 10TH-ELEMENT ADDITIONS ON TOP OF 9907
    cout << "\n=== 5. 10TH-ELEMENT ADDITIONS ON TOP OF 9907 (3-MUT + Z) ===" << endl;
    vector<tuple<string, int, vector<int>>> cands10 = {
        {"c==s[d+3] (dbl_now)", +10, extract([](const Dec& d){ return d.f_dbl_now; })},
        {"c==s[d+2] (ABA)",     +10, extract([](const Dec& d){ return d.f_aba_c; })},
        {"c==s[d+1] (ABCA)",    +10, extract([](const Dec& d){ return d.f_abca_c; })},
        {"c==s[0]",              +8, extract([](const Dec& d){ return d.f_eq_s0; })},
        {"s.search(c)",         +12, extract([](const Dec& d){ return d.f_s_search_c; })},
        {"s.includes(c)",       +14, extract([](const Dec& d){ return d.f_s_inc_c; })},
        {"s[d+2]==s[d+3]",      +14, extract([](const Dec& d){ return d.f_end_dbl; })},
        {"/(.).\\1/.test(s+c)", +19, extract([](const Dec& d){ return d.f_any_aba; })},
        {"q==s[d+3]",           +10, extract([](const Dec& d){ return d.f_q_eq_p3; })},
        {"my_has_es (0..3)",    +16, extract([](const Dec& d){ return d.f_my_es; })},
        {"my_has_vowel (0..1)", +14, extract([](const Dec& d){ return d.f_my_v; })},
        {"dfs_pre_s1c (all d)", +16, extract([](const Dec& d){ return d.f_dfs_s1c; })},
        {"dfs_del1 (p0+p2p3c)", +20, extract([](const Dec& d){ return d.f_dfs_del1; })},
        {"dfs_del2 (p0p1p3c)",  +20, extract([](const Dec& d){ return d.f_dfs_del2; })},
        {"dfs_any_del",         +25, extract([](const Dec& d){ return d.f_dfs_anydel; })},
        {"sibOr_bit",           +18, extract([](const Dec& d){ return d.f_sib_or; })},
        {"prev_sib_k",          +14, extract([](const Dec& d){ return d.f_prev_k; })},
        {"last_word[d]==c",     +14, extract([](const Dec& d){ return d.f_lw_eq; })},
        {"no_vowel(s+c)",       +20, extract([](const Dec& d){ return d.f_no_vowel; })},
        {"V_cnt(s)",            +22, extract([](const Dec& d){ return d.f_vcnt; })},
        {"last_vowel(s)",       +25, extract([](const Dec& d){ return d.f_last_v; })},
        {"trail_C_len(s)",      +25, extract([](const Dec& d){ return d.f_trail_c; })},
        {"q2_exact",            +14, extract([](const Dec& d){ return d.f_q2_exact; })},
        {"qall_exact",          +12, extract([](const Dec& d){ return d.f_qall_id; })},
    };
    for (auto& tup : cands10) {
        const string& nm = get<0>(tup);
        int cd = get<1>(tup);
        const vector<int>& vec = get<2>(tup);
        vector<Col> cols_obj = base_cols_obj;
        vector<const Col*> cols(n); for (int j = 0; j < n; j++) cols[j] = &cols_obj[j];
        auto Z = Z0;
        vector<int> d9(n, 0);
        double cur = base; int extra_T = 0; int nmut = 0;
        string muts = "";
        for (int step = 0; step < 3; step++) {
            vector<double> sc(n, 1e18);
            run_par(n, [&](int j) {
                if (d9[j]) return;
                Col ncol = build_col9(codes[j], nullptr, nullptr, &vec, 1);
                auto cc = cols; cc[j] = &ncol;
                int dt = 3 - utf8_len(codes[j]);
                sc[j] = eval_zt(cc, Z, w0_base, lr_base) + extra_T + dt;
            });
            int bj = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[bj] < cur + extra_T - 0.05) {
                int dt = 3 - utf8_len(codes[bj]);
                extra_T += dt; d9[bj] = 1;
                cols_obj[bj] = build_col9(codes[bj], nullptr, nullptr, &vec, 1);
                cols[bj] = &cols_obj[bj];
                cur = sc[bj] - extra_T; nmut++;
                muts += " j" + to_string(bj);
            } else break;
        }
        cout << "  " << setw(22) << left << nm << right << " (code+" << setw(2) << cd << ", T+" << extra_T
             << ") data=" << showpos << setw(7) << (cur - base) << " NET=" << setw(7) << (cur - base + extra_T + cd)
             << noshowpos << " B (" << nmut << "m:" << muts << ")" << endl;
    }

    auto tot_s = chrono::duration_cast<chrono::seconds>(chrono::steady_clock::now() - t0).count();
    cout << "\nDONE in " << tot_s << "s" << endl;
    return 0;
}
