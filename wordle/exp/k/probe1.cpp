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
#include <mutex>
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
    uint8_t f_dbl_pos, f_dbl_rpos, f_dbl_ch, f_dbl_ch_vc, f_dbl_3st, f_dbl_4st;
    uint8_t f_aba_c, f_dbl_now, f_abca_c, f_eq_s0, f_s_search_c, f_s_inc_c, f_end_dbl;
    uint8_t f_any_aba, f_q_eq_p3, f_my_es, f_my_v;
    uint8_t f_dfs_s1c, f_dfs_del1, f_dfs_del2, f_dfs_anydel;
    uint8_t f_sib_or, f_prev_k, f_lw_eq, f_no_vowel;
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

            dec.f_dbl_pos = dpos + 1;
            dec.f_dbl_rpos = (dpos < 0) ? 0 : (dpos + 4 - d + 1);
            dec.f_dbl_ch = dch;
            dec.f_dbl_ch_vc = (dch < 26) ? (dch < 6) : 1;
            int dbl_now = (d > 0 && s[d-1] == c);
            dec.f_dbl_3st = has_dbl_s + dbl_now;
            dec.f_dbl_4st = has_dbl_s + 2 * dbl_now;
            dec.f_aba_c = (d >= 2 && s[d-2] == c);
            dec.f_dbl_now = dbl_now;
            dec.f_abca_c = (d >= 3 && s[d-3] == c);
            dec.f_eq_s0 = (d >= 1 && s[0] == c);
            auto fpos = s.find(c);
            dec.f_s_search_c = (fpos == string::npos) ? 0 : (int)fpos + 1;
            dec.f_s_inc_c = (fpos != string::npos);
            dec.f_end_dbl = end_dbl_s;
            int aba = 0;
            for (int u = 0; u + 2 < (int)sc.size(); u++) if (sc[u] == sc[u+2]) { aba = 1; break; }
            dec.f_any_aba = aba;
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
            int nv = 1;
            for (char ch : sc) if (yidx[(unsigned char)ch] < 6) { nv = 0; break; }
            dec.f_no_vowel = nv;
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
               const vector<int>* extra10 = nullptr, int d9 = 0) {
    int dig[9], tmp = code;
    for (int i = 0; i < 9; i++) { dig[i] = tmp % 3; tmp /= 3; }
    Col col; col.id.resize(N_DEC);
    unordered_map<uint64_t, int> mp; mp.reserve(16384);
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; uint64_t h = 1469598103934665603ULL;
        for (int j = 0; j < 9; j++) {
            uint64_t v = 0;
            if (j == 8 && rep8_ex) {
                v = (dig[8] == 1) ? (*rep8_ex)[i] + 1 : (dig[8] == 2 && rep8_vc ? (*rep8_vc)[i] + 1 : 0);
            } else {
                v = (dig[j] == 1) ? d.el_ex[j] + 1 : (dig[j] == 2 ? d.el_vc[j] + 1 : 0);
            }
            h = (h ^ v) * 1099511628211ULL;
        }
        if (d9 && extra10) {
            uint64_t v = (*extra10)[i] + 1;
            h = (h ^ v) * 1099511628211ULL;
        }
        auto it = mp.find(h);
        int id = (it == mp.end()) ? (mp[h] = (int)mp.size()) : it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size(); return col;
}

struct ModelCfg {
    vector<double> I, a0, a1, w0, lrm, inc1, alpha;
    double eps = 0.03;
    bool pos_pow = false; // false: 1 - r^(-eps), true: r^(+eps) - 1
    double lr_d = 0.0;
    double wd = 0.0;
    double mom = 0.0;
    int temp_mode = 0;
    double temp_lr = 0.002;
};

// Fast lookup-table eval (small LUT_N=256 covers 99% of counts, 15x faster!)
static constexpr int LUT_N = 256;
double eval_fast(const vector<const Col*>& cols, const ModelCfg& cfg) {
    int n = (int)cols.size();
    bool simple = true;
    for (int j = 0; j < n; j++) if (fabs(cfg.inc1[j] - 1.0) > 1e-9 || fabs(cfg.alpha[j] - 1.0) > 1e-9) { simple = false; break; }

    vector<double> ln0, pn0, ln1, pn1;
    double sgn = cfg.pos_pow ? 1.0 : -1.0;
    if (simple) {
        ln0.resize(n * LUT_N); pn0.resize(n * LUT_N);
        ln1.resize(n * LUT_N); pn1.resize(n * LUT_N);
        for (int j = 0; j < n; j++) {
            double Ij = cfg.I[j], a0j = cfg.a0[j], a1j = cfg.a1[j];
            int off = j * LUT_N;
            for (int k = 0; k < LUT_N; k++) {
                double vn = k * Ij + a0j;
                ln0[off + k] = log(vn);
                pn0[off + k] = pow(vn, sgn * cfg.eps);
                double vd = k + a1j;
                ln1[off + k] = log(vd);
                pn1[off + k] = pow(vd, -sgn * cfg.eps);
            }
        }
    }

    vector<vector<int>> icnt;
    vector<vector<double>> dcnt;
    if (simple) { icnt.resize(n); for (int j = 0; j < n; j++) icnt[j].assign(2 * cols[j]->n, 0); }
    else { dcnt.resize(n); for (int j = 0; j < n; j++) dcnt[j].assign(2 * cols[j]->n, 0.0); }

    double wts[10][64], vel[10][64] = {};
    bool init[10] = {};
    double lg[64]; int ix[64];
    double Tpar[32]; for (int i = 0; i < 32; i++) Tpar[i] = (cfg.temp_mode <= 2 ? 1.0 : 0.0);
    double nats = 0.0;

    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; int sk = d.depth * 2 + d.k0;
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = cfg.w0[j]; }
        double* w = wts[sk]; double logt = 0.0;
        if (simple) {
            for (int j = 0; j < n; j++) {
                int k = cols[j]->id[i]; ix[j] = k;
                int n0 = icnt[j][k], n1 = icnt[j][k + 1];
                double ly, pn, pd;
                int off = j * LUT_N;
                if (n0 < LUT_N) { ly = ln0[off + n0]; pn = pn0[off + n0]; }
                else { double v = n0 * cfg.I[j] + cfg.a0[j]; ly = log(v); pn = pow(v, sgn * cfg.eps); }
                if (n1 < LUT_N) { ly -= ln1[off + n1]; pd = pn1[off + n1]; }
                else { double v = n1 + cfg.a1[j]; ly -= log(v); pd = pow(v, -sgn * cfg.eps); }
                lg[j] = cfg.pos_pow ? (pn * pd - 1.0) : (1.0 - pn * pd);
                logt += w[j] * ly;
            }
        } else {
            for (int j = 0; j < n; j++) {
                int k = cols[j]->id[i]; ix[j] = k;
                double n0 = dcnt[j][k], n1 = dcnt[j][k + 1];
                double al = cfg.alpha[j];
                if (al != 1.0) { n0 = pow(n0, al); n1 = pow(n1, al); }
                double r = (n0 * cfg.I[j] + cfg.a0[j]) / (n1 + cfg.a1[j]);
                lg[j] = cfg.pos_pow ? (pow(r, cfg.eps) - 1.0) : (1.0 - pow(r, -cfg.eps));
                logt += w[j] * log(r);
            }
        }
        double raw_logt = logt;
        int tid = (cfg.temp_mode == 1 || cfg.temp_mode == 3) ? sk : d.ci;
        if (cfg.temp_mode == 1 || cfg.temp_mode == 2) logt *= Tpar[tid];
        else if (cfg.temp_mode == 3 || cfg.temp_mode == 4) logt += Tpar[tid];

        double p = 1.0 / (1.0 + exp(logt));
        int b = d.b; nats -= log(b ? p : 1.0 - p);
        double er = (b - p);
        if (cfg.temp_mode == 1 || cfg.temp_mode == 2) Tpar[tid] -= er * raw_logt * cfg.temp_lr;
        else if (cfg.temp_mode == 3 || cfg.temp_mode == 4) Tpar[tid] -= er * cfg.temp_lr;
        double d_adj = cfg.lr_d * (d.depth - 4);
        if (simple) {
            for (int j = 0; j < n; j++) {
                double step = er * lg[j] / (cfg.lrm[j] + d_adj);
                if (cfg.mom > 0.0) { vel[sk][j] = cfg.mom * vel[sk][j] + step; w[j] -= vel[sk][j]; }
                else w[j] -= step;
                if (cfg.wd > 0.0) w[j] *= (1.0 - cfg.wd);
                icnt[j][ix[j] + b]++;
            }
        } else {
            for (int j = 0; j < n; j++) {
                w[j] -= er * lg[j] / (cfg.lrm[j] + d_adj);
                dcnt[j][ix[j] + b] += (b ? cfg.inc1[j] : 1.0);
            }
        }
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

ModelCfg make_base_cfg(const vector<int>& Z, double lr = 7.0, double w0d = 240.0, double a1c = 225.0) {
    int n = (int)Z.size();
    ModelCfg cfg;
    cfg.I.resize(n); cfg.a0.assign(n, 0.2); cfg.a1.resize(n);
    cfg.w0.resize(n); cfg.lrm.resize(n); cfg.inc1.assign(n, 1.0); cfg.alpha.assign(n, 1.0);
    for (int j = 0; j < n; j++) {
        cfg.I[j] = pow(2.0, 1.0 - Z[j] % 8);
        cfg.a1[j] = pow(0.9, Z[j]) * a1c;
        cfg.w0[j] = j / w0d;
        cfg.lrm[j] = lr + j;
    }
    return cfg;
}

int main() {
    ifstream wf("/Users/senokay/Works/git/golfhorse/wordle/wordle.txt");
    string w;
    while (wf >> w) { words.push_back(w); for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l)); }

    ifstream sf("/Users/senokay/Works/git/golfhorse/wordle/exp/k/base_9907.json");
    string js((istreambuf_iterator<char>(sf)), istreambuf_iterator<char>());
    string Y = parse_str(js, "Y");
    vector<int> codes = parse_arr(js, "codes");
    vector<int> Z = parse_arr(js, "Z");
    int n = (int)codes.size();

    build_decisions(Y);
    vector<Col> base_cols_obj(n);
    vector<const Col*> base_cols(n);
    for (int j = 0; j < n; j++) { base_cols_obj[j] = build_col9(codes[j]); base_cols[j] = &base_cols_obj[j]; }

    ModelCfg base_cfg = make_base_cfg(Z);
    double base = eval_fast(base_cols, base_cfg);
    cout << fixed << setprecision(4) << "BASE (9907 replica): " << base << " B (n=" << n << ")" << endl;

    // Skip 2B (already measured); jump directly to Tests 3, 4, 5!

    // TEST 3: 9TH-ELEMENT REPLACEMENTS
    cout << "\n=== 3. 9TH-ELEMENT REPLACEMENTS (Z-RETUNE + 3-MUT) ===" << endl;
    auto extract = [&](function<int(const Dec&)> fn) {
        vector<int> v(N_DEC); for (int i = 0; i < N_DEC; i++) v[i] = fn(D[i]); return v;
    };
    auto test_rep9 = [&](string name, int code_delta, const vector<int>& ex, const vector<int>* vc = nullptr) {
        vector<Col> cols_obj(n); vector<const Col*> cols(n);
        for (int j = 0; j < n; j++) { cols_obj[j] = build_col9(codes[j], &ex, vc); cols[j] = &cols_obj[j]; }
        double init_v = eval_fast(cols, base_cfg);
        auto cfg = base_cfg;
        double cur = init_v;
        vector<int> zcands = {16, 28, 40, 52, 60, 68, 76, 84, 96, 110, 124};
        for (int j = 0; j < n; j++) if ((codes[j] / 6561) % 3 > 0) {
            vector<double> sc(zcands.size());
            run_par((int)zcands.size(), [&](int idx) {
                auto c2 = cfg; c2.I[j] = pow(2.0, 1.0 - zcands[idx] % 8); c2.a1[j] = pow(0.9, zcands[idx]) * 225.0;
                sc[idx] = eval_fast(cols, c2);
            });
            int bi = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[bi] < cur - 0.01) { cur = sc[bi]; cfg.I[j] = pow(2.0, 1.0 - zcands[bi] % 8); cfg.a1[j] = pow(0.9, zcands[bi]) * 225.0; }
        }
        vector<int> cur_codes = codes;
        int extra_T = 0;
        for (int m = 0; m < 3; m++) {
            vector<pair<int,int>> jobs;
            for (int j = 0; j < n; j++) {
                int od = (cur_codes[j] / 6561) % 3;
                if (od == 0) { jobs.push_back({j, 1}); if (vc) jobs.push_back({j, 2}); }
            }
            vector<double> sc(jobs.size(), 1e18);
            run_par((int)jobs.size(), [&](int idx) {
                int j = jobs[idx].first, nd = jobs[idx].second;
                int nc = cur_codes[j] + nd * 6561;
                if (bad_char(nc)) return;
                Col ncol = build_col9(nc, &ex, vc);
                auto cc = cols; cc[j] = &ncol;
                int dt = utf8_len(nc) - utf8_len(cur_codes[j]);
                sc[idx] = eval_fast(cc, cfg) + extra_T + dt;
            });
            int bi = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (bi < (int)jobs.size() && sc[bi] < cur + extra_T - 0.05) {
                int bj = jobs[bi].first, bd = jobs[bi].second;
                int nc = cur_codes[bj] + bd * 6561;
                extra_T += utf8_len(nc) - utf8_len(cur_codes[bj]);
                cur_codes[bj] = nc;
                cols_obj[bj] = build_col9(nc, &ex, vc); cols[bj] = &cols_obj[bj];
                cur = sc[bi] - extra_T;
            } else break;
        }
        cout << "  " << setw(28) << left << name << right << " (code" << showpos << setw(3) << code_delta << noshowpos
             << ") init=" << showpos << (init_v - base) << " z+mut=" << (cur - base)
             << " T+" << noshowpos << extra_T << " NET=" << showpos << (cur - base + extra_T + code_delta) << noshowpos << " B" << endl;
    };
    auto v_dpos = extract([](const Dec& d){ return d.f_dbl_pos; });
    auto v_drpos = extract([](const Dec& d){ return d.f_dbl_rpos; });
    auto v_dch = extract([](const Dec& d){ return d.f_dbl_ch; });
    auto v_dch_vc = extract([](const Dec& d){ return d.f_dbl_ch_vc; });
    auto v_d3 = extract([](const Dec& d){ return d.f_dbl_3st; });
    auto v_d4 = extract([](const Dec& d){ return d.f_dbl_4st; });
    test_rep9("(s+c).search(/(.)\\1/)", +4, v_dpos);
    test_rep9("dbl_rpos (right-aligned)", +8, v_drpos);
    test_rep9("/(.)\\1/.test(s+c)&&RegExp.$1", +11, v_dch, &v_dch_vc);
    test_rep9("/(.)\\1/.test(s)+(c==p3)", +12, v_d3);
    test_rep9("/(.)\\1/.test(s)+2*(c==p3)", +13, v_d4);

    // TEST 4: 10TH-ELEMENT ADDITIONS ON TOP OF 9907
    cout << "\n=== 4. 10TH-ELEMENT ADDITIONS ON TOP OF 9907 (3-MUT GREEDY) ===" << endl;
    vector<tuple<string, int, vector<int>>> cands10 = {
        {"c==s[d+2] (ABA)", +10, extract([](const Dec& d){ return d.f_aba_c; })},
        {"c==s[d+3] (dbl_now)", +10, extract([](const Dec& d){ return d.f_dbl_now; })},
        {"c==s[d+1] (ABCA)", +10, extract([](const Dec& d){ return d.f_abca_c; })},
        {"c==s[0]", +8, extract([](const Dec& d){ return d.f_eq_s0; })},
        {"s.search(c)", +12, extract([](const Dec& d){ return d.f_s_search_c; })},
        {"s.includes(c)", +14, extract([](const Dec& d){ return d.f_s_inc_c; })},
        {"s[d+2]==s[d+3]", +14, extract([](const Dec& d){ return d.f_end_dbl; })},
        {"/(.).\\1/.test(s+c)", +19, extract([](const Dec& d){ return d.f_any_aba; })},
        {"q==s[d+3]", +10, extract([](const Dec& d){ return d.f_q_eq_p3; })},
        {"my_has_es (0..3)", +16, extract([](const Dec& d){ return d.f_my_es; })},
        {"my_has_vowel (0..1)", +14, extract([](const Dec& d){ return d.f_my_v; })},
        {"dfs_pre_s1c (all d)", +16, extract([](const Dec& d){ return d.f_dfs_s1c; })},
        {"dfs_del1 (p0+p2p3+c)", +20, extract([](const Dec& d){ return d.f_dfs_del1; })},
        {"dfs_del2 (p0p1+p3+c)", +20, extract([](const Dec& d){ return d.f_dfs_del2; })},
        {"dfs_any_del", +25, extract([](const Dec& d){ return d.f_dfs_anydel; })},
        {"sibOr_bit", +18, extract([](const Dec& d){ return d.f_sib_or; })},
        {"prev_sib_k", +14, extract([](const Dec& d){ return d.f_prev_k; })},
        {"last_word[d]==c", +14, extract([](const Dec& d){ return d.f_lw_eq; })},
        {"no_vowel(s+c)", +16, extract([](const Dec& d){ return d.f_no_vowel; })},
        {"q2_exact (prev2 ch)", +14, extract([](const Dec& d){ return d.f_q2_exact; })},
        {"qall_exact (all ch)", +12, extract([](const Dec& d){ return d.f_qall_id; })},
    };
    for (auto& tup : cands10) {
        const string& nm = get<0>(tup);
        int cd = get<1>(tup);
        const vector<int>& vec = get<2>(tup);
        vector<Col> cols_obj = base_cols_obj;
        vector<const Col*> cols(n); for (int j = 0; j < n; j++) cols[j] = &cols_obj[j];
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
                sc[j] = eval_fast(cc, base_cfg) + extra_T + dt;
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

    // TEST 5: DUPLICATE CONTEXTS
    cout << "\n=== 5. DUAL-PRIOR / DUPLICATE CONTEXT ADDITION TEST ===" << endl;
    {
        vector<double> sc(n, 1e18); vector<int> best_z(n, 0);
        run_par(n, [&](int j) {
            for (int z : {2, 18, 36, 56, 76, 96, 118}) {
                auto cc = base_cols; cc.push_back(base_cols[j]);
                auto c2 = base_cfg;
                c2.I.push_back(pow(2.0, 1.0 - z % 8));
                c2.a0.push_back(0.2);
                c2.a1.push_back(pow(0.9, z) * 225.0);
                c2.w0.push_back(n / 240.0);
                c2.lrm.push_back(7.0 + n);
                c2.inc1.push_back(1.0);
                c2.alpha.push_back(1.0);
                double v = eval_fast(cc, c2) + utf8_len(codes[j]) + 1;
                if (v < sc[j]) { sc[j] = v; best_z[j] = z; }
            }
        });
        vector<int> idx(n); for (int j = 0; j < n; j++) idx[j] = j;
        sort(idx.begin(), idx.end(), [&](int a, int b){ return sc[a] < sc[b]; });
        for (int k = 0; k < 5; k++) {
            int j = idx[k];
            cout << "  dup j=" << setw(2) << j << " code=" << setw(4) << codes[j] << " z=" << setw(3) << best_z[j]
                 << " obj_delta=" << showpos << (sc[j] - base) << noshowpos << " B" << endl;
        }
    }
    return 0;
}
