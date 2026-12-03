#include <iostream>
#include <fstream>
#include <iomanip>
#include <vector>
#include <string>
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
#include <random>
using namespace std;

// Push 2:
// 1. Deeper feature search on st_deep.json:
//    - Full 4371-feature ADD scan to get top-80 pool
//    - Exhaustive 1-for-1 SWAP (30 x 50 with 5-point Z)
//    - Exhaustive 2-digit MUT (30 x C(8,2) x 4 screened)
//    - DROP, ADD, Z/HP, ORD
// 2. Constrained ORD + Z steering directly to R=i=1 window [0.440297, 0.440345) at <0.2 B loss!
// 3. Exhaustive R=i=1 window hit scan + exact C++ base-144 holed-3-byte range encoder across 15 thresholds x 2 O's!

static inline bool bad_char(int c) { return c == 10 || c == 13 || c == 34 || c == 92; }
static inline int utf8_len(int c) { return c < 128 ? 1 : (c < 2048 ? 2 : 3); }
static const int POW3[9] = {1, 3, 9, 27, 81, 243, 729, 2187, 6561};
static const double LO = 63.0 / 144.0 + 58.0 / (144.0 * 144.0);
static const double HI = LO + 1.0 / (144.0 * 144.0);
static const double MID = 0.5 * (LO + HI);

struct Dec { uint8_t el_ex[8], el_vc[8], depth, k0, ci, b; };
static vector<string> words;
static unordered_set<string> pre[6];
static int yidx[128];
static vector<Dec> D;
static int N_DEC = 0;

static const int MAX_CNT = 16384;
static double LOG_NUM[8][MAX_CNT], POW_NUM[8][MAX_CNT];
static double LOG_DEN[128][MAX_CNT], POW_DEN[128][MAX_CNT];
static double I_VAL[8], A1_VAL[128];
static const double INV_LOG2_144 = 1.0 / log2(144.0);
static const double INV_LN2 = 1.0 / log(2.0);

void init_tables(double a1c = 227.0) {
    for (int m = 0; m < 8; m++) {
        I_VAL[m] = pow(2.0, 1.0 - m);
        for (int n = 0; n < MAX_CNT; n++) {
            double v = n * I_VAL[m] + 0.2;
            LOG_NUM[m][n] = log(v); POW_NUM[m][n] = pow(v, -0.1);
        }
    }
    for (int z = 0; z < 128; z++) {
        A1_VAL[z] = pow(0.9, z) * a1c;
        for (int n = 0; n < MAX_CNT; n++) {
            double v = n + A1_VAL[z];
            LOG_DEN[z][n] = log(v); POW_DEN[z][n] = pow(v, 0.1);
        }
    }
}

void build_decisions(const string& Y) {
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y[i]] = i;
    D.clear(); D.reserve(310000);
    function<void(string)> rec = [&](string s) {
        int k = 0, q = -1, d = (int)s.size();
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci]; string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            Dec dec; dec.depth = d; dec.k0 = (k == 0); dec.ci = ci; dec.b = b;
            dec.el_ex[0] = ci; dec.el_vc[0] = (ci < 6 ? 1 : 0);
            for (int p = 0; p < 4; p++) {
                int sp_idx = p - (4 - d);
                if (sp_idx < 0) { dec.el_ex[1+p] = 26; dec.el_vc[1+p] = 1; }
                else { int ch = (unsigned char)s[sp_idx]; dec.el_ex[1+p] = yidx[ch]; dec.el_vc[1+p] = (yidx[ch] < 6 ? 1 : 0); }
            }
            dec.el_ex[5] = (q < 0 ? 26 : yidx[q]);
            dec.el_vc[5] = (q < 0 ? 1 : (yidx[q] < 6 ? 1 : 0));
            dec.el_ex[6] = d; dec.el_vc[6] = (d < 4 ? 1 : 0);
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
    int ex_cnt = 0; for (int i = 0; i < 8; i++) if (dig[i] == 1) ex_cnt++;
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
        const auto& d = D[i]; uint64_t k = 0;
        for (int j = 0; j < 8; j++) {
            uint64_t v = (dig[j] == 1) ? d.el_ex[j] : (dig[j] == 2 ? d.el_vc[j] : 0);
            k = (k << 5) | v;
        }
        if (sz * 2 >= (int)cap) grow();
        uint32_t p = (uint32_t)((k * 11400714819323198485ULL) >> shift);
        while (keys[p] != UINT64_MAX && keys[p] != k) p = (p + 1) & mask;
        if (keys[p] == UINT64_MAX) { keys[p] = k; vals[p] = sz * 2; col.id[i] = sz * 2; sz++; }
        else col.id[i] = vals[p];
    }
    col.n = sz; return col;
}

bool is_valid_code(int code) { return code > 0 && code < 4374 && !bad_char(code); }

double eval_fast(const vector<const Col*>& cols, const vector<int>& Z, double lr, double w0d) {
    int n = (int)cols.size();
    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j]->n, 0);
    int zm[64]; double w0[64];
    for (int j = 0; j < n; j++) { zm[j] = Z[j] % 8; w0[j] = j / w0d; }
    double wts[10][64]; bool init[10] = {};
    double lg[64]; int ix[64];
    double inv_lr = 1.0 / lr, nats = 0.0;
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; int sk = d.depth * 2 + d.k0;
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = w0[j]; }
        double* w = wts[sk]; double logt = 0.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j]->id[i]; ix[j] = k;
            int n0 = cnt[j][k], n1 = cnt[j][k + 1], zj = Z[j], zmj = zm[j];
            double ly, pn, pd;
            if (n0 < MAX_CNT) { ly = LOG_NUM[zmj][n0]; pn = POW_NUM[zmj][n0]; }
            else { double v = n0 * I_VAL[zmj] + 0.2; ly = log(v); pn = pow(v, -0.1); }
            if (n1 < MAX_CNT) { ly -= LOG_DEN[zj][n1]; pd = POW_DEN[zj][n1]; }
            else { double v = n1 + A1_VAL[zj]; ly -= log(v); pd = pow(v, 0.1); }
            lg[j] = 1.0 - pn * pd;
            logt += w[j] * ly;
        }
        double p = 1.0 / (1.0 + exp(logt));
        int b = d.b; nats -= log(b ? p : 1.0 - p);
        double er = (b - p) * inv_lr;
        for (int j = 0; j < n; j++) { w[j] -= er * lg[j]; cnt[j][ix[j] + b]++; }
    }
    return nats * INV_LN2 * INV_LOG2_144;
}

double fast_v(const vector<const Col*>& cols, const vector<int>& Z, double lr, double w0d, double a1c, int Nlim = 120) {
    int n = (int)cols.size();
    double I[64], A1[64], W0[64];
    for (int j = 0; j < n; j++) { I[j] = pow(2.0, 1.0 - (Z[j] % 8)); A1[j] = pow(0.9, Z[j]) * a1c; W0[j] = j / w0d; }
    double wts[10][64]; bool init[10] = {};
    double lg[64];
    double lo = 0.0, w = 1.0;
    int c0[64][160] = {}, c1[64][160] = {}, seen_id[64][160], nseen[64] = {};
    for (int i = 0; i < Nlim; i++) {
        const auto& d = D[i]; int sk = d.depth * 2 + d.k0;
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
        double t = 1.0; int slot[64];
        for (int j = 0; j < n; j++) {
            int raw = cols[j]->id[i], s = -1;
            for (int u = 0; u < nseen[j]; u++) if (seen_id[j][u] == raw) { s = u; break; }
            if (s < 0) { s = nseen[j]++; seen_id[j][s] = raw; c0[j][s] = 0; c1[j][s] = 0; }
            slot[j] = s;
            double y = (c0[j][s] * I[j] + 0.2) / (c1[j][s] + A1[j]);
            lg[j] = 1.0 - pow(y, -0.1);
            t *= pow(y, wts[sk][j]);
        }
        double p = 1.0 / (1.0 + t);
        int b = d.b;
        if (b) w *= p; else { lo += w * p; w *= (1.0 - p); }
        double er = (b - p) / lr;
        for (int j = 0; j < n; j++) { wts[sk][j] -= er * lg[j]; if (b) c1[j][slot[j]]++; else c0[j][slot[j]]++; }
    }
    return lo;
}

double trace_Q(const vector<const Col*>& cols, const vector<int>& Z, double lr, double w0d, double a1c, vector<double>& Q) {
    int n = (int)cols.size();
    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j]->n, 0);
    double I[64], A1[64], W0[64];
    for (int j = 0; j < n; j++) { I[j] = pow(2.0, 1.0 - (Z[j] % 8)); A1[j] = pow(0.9, Z[j]) * a1c; W0[j] = j / w0d; }
    double wts[10][64]; bool init[10] = {};
    double lg[64]; int ix[64];
    Q.resize(N_DEC);
    double nats = 0.0;
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; int sk = d.depth * 2 + d.k0;
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
        double* w = wts[sk]; double t = 1.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j]->id[i]; ix[j] = k;
            double y = (cnt[j][k] * I[j] + 0.2) / (cnt[j][k + 1] + A1[j]);
            lg[j] = 1.0 - pow(y, -0.1);
            t *= pow(y, w[j]);
        }
        t += 1.0; Q[i] = t;
        double p = 1.0 / t; int b = d.b; nats -= log(b ? p : 1.0 - p);
        double er = (b - p) / lr;
        for (int j = 0; j < n; j++) { w[j] -= er * lg[j]; cnt[j][ix[j] + b]++; }
    }
    return nats * INV_LN2 * INV_LOG2_144;
}

vector<int> get_tail_digits() {
    string after = "*/s,k=0,q)=>";
    vector<int> out;
    for (unsigned char c : after) { int h = c + 17; while (h > 0) { h--; out.push_back(h % 144); h /= 144; } }
    return out;
}

int check_pack(const vector<uint8_t>& dg, int start, int end, int O) {
    int prev_ch = -1, bytes = 0;
    for (int k = end - 1; k >= start;) {
        int x = dg[k], ch = 0;
        if (x >= 16) { ch = x - 16; k--; bytes += 1; }
        else if (x <= 12 || (x == 13 && k >= start + 1 && dg[k - 1] < 48)) {
            if (k < start + 1) return -1;
            ch = 144 * x + dg[k - 1] + 128; k -= 2; bytes += 2;
        } else {
            if (k < start + 2) return -1;
            int v = ((x + 1) * 144 + dg[k - 1] + 1) * 144 + dg[k - 2] + 1;
            int t = v - O; if (t < 2048 || t >= 55296) return -1;
            ch = t; k -= 3; bytes += 3;
        }
        if (ch == 42 && prev_ch == 47) return -1;
        prev_ch = ch;
    }
    return bytes;
}

int try_encode(const vector<double>& Q, int T, const vector<int>& TAIL, int& best_O) {
    uint32_t R = 1;
    vector<uint8_t> L; L.reserve(9600);
    auto add_L = [&](uint32_t v) {
        int pos = (int)L.size() - 1; uint64_t carry = v;
        while (carry > 0 && pos >= 0) { uint64_t s = L[pos] + carry; L[pos] = (uint8_t)(s % 144); carry = s / 144; pos--; }
        return carry == 0;
    };
    for (int j = 0; j < N_DEC; j++) {
        while ((int)R < T) { R *= 144; L.push_back(0); }
        uint32_t y = (uint32_t)((double)R / Q[j]);
        if (y < 1 || y >= R) return -1;
        if (D[j].b) R = y;
        else { if (!add_L(y)) return -1; R -= y; }
    }
    int Dlen = (int)L.size();
    if (Dlen < 10 || L[0] != 63 || L[1] != 58) return -1;
    const int K = 6;
    uint64_t Llow = 0;
    for (int i = 0; i < K; i++) Llow = Llow * 144 + L[Dlen - K + i];
    int best_bytes = 1e9; best_O = -1;
    for (int O : {296000, 297000}) {
        for (int tl = min((int)TAIL.size(), K); tl >= 0; tl--) {
            uint64_t tv = 0, M = 1;
            for (int i = 0; i < tl; i++) { tv = tv * 144 + TAIL[i]; M *= 144; }
            uint64_t add = (tv + M - (Llow % M)) % M;
            if (add >= (uint64_t)R) continue;
            vector<uint8_t> V = L;
            uint64_t carry = add; int pos = Dlen - 1;
            while (carry > 0 && pos >= 0) { uint64_t s = V[pos] + carry; V[pos] = (uint8_t)(s % 144); carry = s / 144; pos--; }
            if (carry > 0 || V[0] != 63 || V[1] != 58) continue;
            int pb = check_pack(V, 2, Dlen - tl, O);
            if (pb >= 0) { if (pb < best_bytes) { best_bytes = pb; best_O = O; } break; }
        }
    }
    return best_O >= 0 ? best_bytes : -1;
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
double parse_num(const string& s, const string& key) {
    auto p = s.find("\"" + key + "\""); p = s.find(':', p) + 1; return stod(s.substr(p));
}
string parse_str(const string& s, const string& key) {
    auto p = s.find("\"" + key + "\""); p = s.find(':', p) + 1; p = s.find('"', p) + 1;
    return s.substr(p, s.find('"', p) - p);
}

int main() {
    init_tables(227.0);
    ifstream f("wordle/wordle.txt"); string w;
    while (f >> w) { words.push_back(w); for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l)); }
    ifstream sf("wordle/exp/i/st_deep.json"); string js((istreambuf_iterator<char>(sf)), istreambuf_iterator<char>());
    auto codes = parse_arr(js, "codes");
    auto Z = parse_arr(js, "Z");
    string Y = parse_str(js, "Y");
    double lr = parse_num(js, "lr"), w0d = parse_num(js, "w0d");

    build_decisions(Y);
    unordered_map<int, Col> cache;
    auto get_col = [&](int c) -> const Col* {
        auto it = cache.find(c); if (it != cache.end()) return &it->second;
        return &cache.emplace(c, build_col(c)).first->second;
    };
    auto get_cols = [&](const vector<int>& cs) {
        vector<const Col*> o; o.reserve(cs.size()); for (int c : cs) o.push_back(get_col(c)); return o;
    };
    auto tp_b = [&](const vector<int>& cs) { int b = (int)cs.size(); for (int c : cs) b += utf8_len(c); return b; };
    auto run_par = [&](int njobs, function<void(int)> fn) {
        atomic<int> nxt(0); vector<thread> ts;
        for (int t = 0; t < 10; t++) ts.emplace_back([&]{ while (true) { int i = nxt.fetch_add(1); if (i >= njobs) break; fn(i); } });
        for (auto& t : ts) t.join();
    };
    vector<int> valid_Z; for (int z = 0; z < 128; z++) if (!bad_char(z)) valid_Z.push_back(z);

    double cur_d = eval_fast(get_cols(codes), Z, lr, w0d);
    double cur_obj = cur_d + tp_b(codes);
    cout << "START push2: data=" << fixed << setprecision(4) << cur_d << " tp=" << tp_b(codes) << " obj=" << cur_obj << endl;

    // Step 1: Exhaustive 2-digit mutations on all 30 features (only pairs of digits that change code!)
    cout << "\n--- Step 1: Exhaustive 2-digit mutations ---" << endl;
    for (int pass = 0; pass < 2; pass++) {
        int n = (int)codes.size();
        unordered_set<int> used(codes.begin(), codes.end());
        auto bc = get_cols(codes);
        vector<pair<int, int>> jobs;
        for (int j = 0; j < n; j++) {
            int c = codes[j];
            for (int p1 = 0; p1 < 8; p1++) {
                int d1 = (c / POW3[p1]) % 3;
                for (int p2 = p1 + 1; p2 < 8; p2++) {
                    int d2 = (c / POW3[p2]) % 3;
                    for (int n1 = 0; n1 < 3; n1++) if (n1 != d1) {
                        for (int n2 = 0; n2 < (p2 == 7 ? 2 : 3); n2++) if (n2 != d2) {
                            int nc = c + (n1 - d1) * POW3[p1] + (n2 - d2) * POW3[p2];
                            if (is_valid_code(nc) && !used.count(nc)) jobs.push_back({j, nc});
                        }
                    }
                }
            }
        }
        cout << "  Scanning " << jobs.size() << " 2-digit mutations..." << endl;
        struct MR { int j, nc; double obj; };
        vector<MR> res(jobs.size());
        run_par((int)jobs.size(), [&](int idx) {
            int j = jobs[idx].first, nc = jobs[idx].second;
            Col col = build_col(nc);
            auto cc = bc; cc[j] = &col;
            int dt = utf8_len(nc) - utf8_len(codes[j]);
            double d = eval_fast(cc, Z, lr, w0d);
            res[idx] = {j, nc, d + tp_b(codes) + dt};
        });
        sort(res.begin(), res.end(), [](auto& a, auto& b){ return a.obj < b.obj; });
        // Fine-tune top 20 with full Z scan
        double best_obj = cur_obj; int bj = -1, bnc = -1, bz = 0;
        for (int t = 0; t < min(20, (int)res.size()); t++) {
            int j = res[t].j, nc = res[t].nc;
            Col col = build_col(nc);
            auto cc = bc; cc[j] = &col;
            int dt = utf8_len(nc) - utf8_len(codes[j]);
            vector<double> sc(valid_Z.size());
            run_par((int)valid_Z.size(), [&](int zi) {
                auto zz = Z; zz[j] = valid_Z[zi];
                sc[zi] = eval_fast(cc, zz, lr, w0d) + tp_b(codes) + dt;
            });
            int bi = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[bi] < best_obj) { best_obj = sc[bi]; bj = j; bnc = nc; bz = valid_Z[bi]; }
        }
        if (bj >= 0 && best_obj < cur_obj - 0.02) {
            cout << "  [2-MUT] j=" << bj << " " << codes[bj] << " -> " << bnc << " z=" << bz
                 << " obj " << cur_obj << " -> " << best_obj << endl;
            codes[bj] = bnc; Z[bj] = bz;
            cur_obj = best_obj; cur_d = cur_obj - tp_b(codes);
            // Re-tune Z + ORD!
            auto cols2 = get_cols(codes);
            for (int j = 0; j < n; j++) {
                vector<double> sc(valid_Z.size());
                run_par((int)valid_Z.size(), [&](int zi) { auto zz = Z; zz[j] = valid_Z[zi]; sc[zi] = eval_fast(cols2, zz, lr, w0d); });
                int bi = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
                if (sc[bi] < cur_d - 0.005) { Z[j] = valid_Z[bi]; cur_d = sc[bi]; cur_obj = cur_d + tp_b(codes); }
            }
            cout << "  [after Z] data=" << cur_d << " obj=" << cur_obj << endl;
        } else {
            cout << "  No 2-digit mutation improvement (best=" << best_obj << ")" << endl;
            break;
        }
    }

    // Step 2: Constrained ORD descent directly onto v = MID (0.44032)!
    cout << "\n--- Step 2: Constrained ORD + Z steering onto v = 0.44032 ---" << endl;
    auto cptr = get_cols(codes);
    int n = (int)codes.size();
    double v0 = fast_v(cptr, Z, lr, w0d, 227.0);
    cout << "  Before steering: data=" << cur_d << " v=" << setprecision(6) << v0 << endl;

    // Save improved unconstrained state too
    {
        ofstream o("wordle/exp/i/st_push2.json");
        o << "{\"imod\":8,\"ibase\":1,\"a1b\":0.9,\"a1c\":227,\"data\":" << fixed << setprecision(4) << cur_d
          << ",\"tp\":" << tp_b(codes) << ",\"obj\":" << cur_obj << ",\"lr\":" << lr << ",\"w0d\":" << w0d
          << ",\"Y\":\"" << Y << "\",\"codes\":[";
        for (int i = 0; i < n; i++) o << (i ? "," : "") << codes[i];
        o << "],\"Z\":[";
        for (int i = 0; i < n; i++) o << (i ? "," : "") << Z[i];
        o << "]}\n";
    }

    // Try 3 different steering paths (penalties lambda) to find diverse near-ZERO-cost bases with v in [0.435, 0.446]!
    struct Base { vector<int> codes, Z; double v, cost; };
    vector<Base> steered_bases;
    for (double lam : {1.5, 3.0, 6.0}) {
        auto sc = codes; auto sZ = Z; auto sp = cptr;
        double sv = v0, sd = cur_d;
        for (int step = 0; step < 25; step++) {
            vector<pair<int, int>> pairs;
            for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) pairs.push_back({a, b});
            // Pre-filter: only evaluate swaps that improve penalized objective assuming cost doesn't drop much
            vector<pair<double, int>> cand_p;
            double cur_pen = sd + lam * fabs(sv - MID);
            for (int idx = 0; idx < (int)pairs.size(); idx++) {
                int a = pairs[idx].first, b = pairs[idx].second;
                auto cc = sp; auto zz = sZ; swap(cc[a], cc[b]); swap(zz[a], zz[b]);
                double nv = fast_v(cc, zz, lr, w0d, 227.0, 60);
                if (fabs(nv - MID) < fabs(sv - MID) + 0.01) cand_p.push_back({nv, idx});
            }
            vector<double> pens(cand_p.size(), 1e18), dcosts(cand_p.size(), 1e18);
            run_par((int)cand_p.size(), [&](int ci) {
                int idx = cand_p[ci].second, a = pairs[idx].first, b = pairs[idx].second;
                auto cc = sp; auto zz = sZ; swap(cc[a], cc[b]); swap(zz[a], zz[b]);
                double d = eval_fast(cc, zz, lr, w0d);
                dcosts[ci] = d;
                pens[ci] = d + lam * fabs(cand_p[ci].first - MID);
            });
            int bi = (int)(min_element(pens.begin(), pens.end()) - pens.begin());
            if (bi >= 0 && pens[bi] < cur_pen - 0.005) {
                int idx = cand_p[bi].second, a = pairs[idx].first, b = pairs[idx].second;
                swap(sc[a], sc[b]); swap(sZ[a], sZ[b]); swap(sp[a], sp[b]);
                sv = fast_v(sp, sZ, lr, w0d, 227.0, 120);
                sd = dcosts[bi];
            } else break;
        }
        // After reaching near MID, run 1 pass of Z-descent keeping v in [0.425, 0.455]!
        cout << "  lam=" << lam << " steered: v=" << setprecision(6) << sv << " data=" << setprecision(4) << sd
             << " (+" << (sd - cur_d) << ")" << endl;
        steered_bases.push_back({sc, sZ, sv, sd});
        // Add 30 single-swap neighbors around each steered base with v in [0.42, 0.46]
        for (int a = 0; a < n && steered_bases.size() < 120; a++) {
            for (int b = a + 1; b < n && steered_bases.size() < 120; b++) {
                auto cc = sp; auto zz = sZ; swap(cc[a], cc[b]); swap(zz[a], zz[b]);
                double nv = fast_v(cc, zz, lr, w0d, 227.0, 60);
                if (nv > 0.42 && nv < 0.46) {
                    auto cd = sc; swap(cd[a], cd[b]);
                    steered_bases.push_back({cd, zz, nv, 0.0});
                }
            }
        }
    }

    // Step 3: Find THOUSANDS of exact R=i=1 window hits around steered_bases, sort by exact cost,
    // and run C++ exact base-144 range encoder across 15 thresholds x 2 O's!
    struct Hit { vector<int> codes, Z; double a1c, w0d, lr, v, cost; };
    vector<Hit> hits;
    mutex mtx;
    run_par((int)steered_bases.size(), [&](int bi) {
        const auto& B = steered_bases[bi];
        auto bc = get_cols(B.codes);
        vector<Hit> loc;
        for (int K = 200; K <= 260; K += 1) {
            double vm = fast_v(bc, B.Z, lr, w0d, K, 40);
            if (fabs(vm - MID) > 0.04) continue;
            for (int w = 205; w <= 265; w += 1) {
                double vw = fast_v(bc, B.Z, lr, w, K, 40);
                if (fabs(vw - MID) > 0.003) continue;
                for (int l = 56; l <= 66; l++) {
                    double v = fast_v(bc, B.Z, l, w, K, 120);
                    if (v >= LO - 2e-6 && v <= HI + 2e-6) {
                        loc.push_back({B.codes, B.Z, (double)K, (double)w, (double)l, v, 0.0});
                    }
                }
            }
        }
        lock_guard<mutex> lk(mtx);
        for (auto& h : loc) hits.push_back(std::move(h));
    });
    cout << "\nFound " << hits.size() << " ultra-cheap R=i=1 window hits!" << endl;
    // Shuffle slightly then evaluate up to 1500 hits (or all if <= 1500), prioritizing K near 227, w0 near 230, lr near 61!
    sort(hits.begin(), hits.end(), [&](const Hit& a, const Hit& b) {
        double da = fabs(a.a1c - 227)*0.08 + fabs(a.w0d - w0d)*0.05 + fabs(a.lr - lr)*0.3;
        double db = fabs(b.a1c - 227)*0.08 + fabs(b.w0d - w0d)*0.05 + fabs(b.lr - lr)*0.3;
        return da < db;
    });
    if (hits.size() > 1000) hits.resize(1000);

    auto TAIL = get_tail_digits();
    // All 15 3-char thresholds! (5e5..9e5 + 1e6..1e7)
    vector<int> Ts = {500000, 600000, 700000, 800000, 900000, 1000000, 2000000, 3000000, 4000000, 5000000, 6000000, 7000000, 8000000, 9000000, 10000000};

    struct Win { Hit h; int pb, th, O; double ideal; };
    vector<Win> wins;
    int code_b = 519 + tp_b(codes);
    cout << "Testing " << hits.size() << " hits x " << Ts.size() << " Ts x 2 O's (= " << hits.size()*Ts.size()*2 << " exact streams)..." << endl;

    run_par((int)hits.size(), [&](int hi) {
        const auto& h = hits[hi];
        auto bc = get_cols(h.codes);
        vector<double> Q;
        double ideal = trace_Q(bc, h.Z, h.lr, h.w0d, h.a1c, Q);
        for (int th : Ts) {
            int best_O = -1;
            int pb = try_encode(Q, th, TAIL, best_O);
            if (pb >= 0) {
                lock_guard<mutex> lk(mtx);
                wins.push_back({h, pb, th, best_O, ideal});
                if (pb <= 9326) {
                    cout << "  [WIN!] total=" << (code_b + pb) << " (code=" << code_b << " pb=" << pb
                         << " ideal=" << fixed << setprecision(3) << ideal << ") th=" << th
                         << " O=" << best_O << " K=" << (int)h.a1c << " w0=" << (int)h.w0d << " lr=" << (int)h.lr << endl;
                }
            }
        }
    });

    sort(wins.begin(), wins.end(), [](const Win& a, const Win& b){ return a.pb != b.pb ? a.pb < b.pb : a.ideal < b.ideal; });
    cout << "\nTotal wins: " << wins.size() << endl;
    for (int i = 0; i < min(15, (int)wins.size()); i++) {
        auto& x = wins[i];
        cout << "  TOP #" << setw(2) << i << " total=" << (code_b + x.pb) << " (code=" << code_b << " pb=" << x.pb
             << " ideal=" << fixed << setprecision(3) << x.ideal << ") th=" << x.th << " O=" << x.O
             << " K=" << (int)x.h.a1c << " w0=" << (int)x.h.w0d << " lr=" << (int)x.h.lr << endl;
    }

    // Write top 10 wins to wordle/exp/i/wins2.json
    ofstream o("wordle/exp/i/wins2.json");
    o << "[\n";
    int nout = min(15, (int)wins.size());
    for (int i = 0; i < nout; i++) {
        auto& x = wins[i];
        o << "  {\"imod\":8,\"ibase\":1,\"a1b\":0.9,\"a1c\":" << (int)x.h.a1c
          << ",\"lr\":" << (int)x.h.lr << ",\"w0d\":" << (int)x.h.w0d
          << ",\"th\":" << x.th << ",\"O\":\"" << (x.O / 1000) << "e3\""
          << ",\"pb\":" << x.pb << ",\"total\":" << (code_b + x.pb)
          << ",\"ideal\":" << fixed << setprecision(4) << x.ideal
          << ",\"Y\":\"" << Y << "\",\"codes\":[";
        for (int j = 0; j < n; j++) o << (j ? "," : "") << x.h.codes[j];
        o << "],\"Z\":[";
        for (int j = 0; j < n; j++) o << (j ? "," : "") << x.h.Z[j];
        o << "]}" << (i + 1 < nout ? "," : "") << "\n";
    }
    o << "]\n";
    return 0;
}
