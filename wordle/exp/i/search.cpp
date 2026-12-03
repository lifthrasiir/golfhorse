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
#include <chrono>
using namespace std;

// Exact JS decoder layout:
// el = [q, k, d-4?d:'q', ps0, ps1, ps2, ps3, c]  (indices 0..7)
// code = sum_{i=0..7} dig[i] * 3^i
// dig = 0 (exact), 1 (Y.search(x)<6), 2 (ignored)
// Allowed T codes: 0..6560 excluding {10, 13, 34, 92}
// Allowed Z codes: 0..127 excluding {10, 13, 34, 92}

static inline bool bad_char(int c) { return c == 10 || c == 13 || c == 34 || c == 92; }
static inline int utf8_len(int c) { return c < 128 ? 1 : (c < 2048 ? 2 : 3); }

static const int POW3[9] = {1, 3, 9, 27, 81, 243, 729, 2187, 6561};

struct Dec {
    uint8_t el_ex[8]; // packed exact values (0..31)
    uint8_t el_vc[8]; // packed vowel-class values (0 or 1)
    uint8_t depth, k0, ci, b;
};

static vector<string> words;
static unordered_set<string> pre[6];
static string Y_cur = "uioeaywsfhdrnbltcmpgkjvzxq";
static int yidx[128];
static vector<Dec> D;
static int N_DEC = 0;

// Precomputed log & pow tables (exact IEEE-754 double)
static const int MAX_CNT = 32768;
static double LOG_NUM[11][MAX_CNT];
static double LOG_DEN[128][MAX_CNT];
static double POW_NUM[11][MAX_CNT];
static double POW_DEN[128][MAX_CNT];
static double I_VAL[11];
static double A1_VAL[128];
static const double INV_LOG2_144 = 1.0 / log2(144.0);
static const double INV_LN2 = 1.0 / log(2.0);

void init_tables(double ibase = 1.0, double a1c = 227.0, double a0 = 0.2, double eps = 0.1) {
    for (int m = 0; m < 11; m++) {
        I_VAL[m] = pow(2.0, ibase - m);
        for (int n = 0; n < MAX_CNT; n++) {
            double v = n * I_VAL[m] + a0;
            LOG_NUM[m][n] = log(v);
            POW_NUM[m][n] = pow(v, -eps);
        }
    }
    for (int z = 0; z < 128; z++) {
        A1_VAL[z] = pow(0.9, z) * a1c;
        for (int n = 0; n < MAX_CNT; n++) {
            double v = n + A1_VAL[z];
            LOG_DEN[z][n] = log(v);
            POW_DEN[z][n] = pow(v, eps);
        }
    }
}

void build_decisions(const string& Y) {
    Y_cur = Y;
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y[i]] = i;
    D.clear();
    D.reserve(310000);
    function<void(string)> rec = [&](string s) {
        int k = 0, q = -1, d = (int)s.size();
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci];
            string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            Dec dec;
            dec.depth = (uint8_t)d;
            dec.k0 = (uint8_t)(k == 0 ? 1 : 0);
            dec.ci = (uint8_t)ci;
            dec.b = (uint8_t)b;
            // el = [q, k, d-4?d:'q', ps0, ps1, ps2, ps3, c]
            // Exact values:
            // i=0 (q): 26 if undefined, else 0..25 (yidx[q])
            dec.el_ex[0] = (uint8_t)(q < 0 ? 26 : yidx[q]);
            dec.el_vc[0] = (uint8_t)(q < 0 ? 1 : (yidx[q] < 6 ? 1 : 0)); // JS: Y.search(undefined)==0<6 -> 1
            // i=1 (k): 0..25
            dec.el_ex[1] = (uint8_t)k;
            dec.el_vc[1] = 1; // JS: Y.search(k)==-1<6 -> 1
            // i=2 (d-4?d:'q'): 0..4 (distinct!), vc: 1 if d<4, 0 if d==4 (since 'q' has yidx>=6!)
            dec.el_ex[2] = (uint8_t)d;
            dec.el_vc[2] = (uint8_t)(d < 4 ? 1 : 0);
            // i=3..6 (ps0..ps3 = s.padStart(4)): 26 if ' ', else yidx[ch]
            for (int p = 0; p < 4; p++) {
                int sp_idx = p - (4 - d);
                if (sp_idx < 0) {
                    dec.el_ex[3 + p] = 26;
                    dec.el_vc[3 + p] = 1; // JS: Y.search(' ')==-1<6 -> 1
                } else {
                    int ch = (unsigned char)s[sp_idx];
                    dec.el_ex[3 + p] = (uint8_t)yidx[ch];
                    dec.el_vc[3 + p] = (uint8_t)(yidx[ch] < 6 ? 1 : 0);
                }
            }
            // i=7 (c): ci
            dec.el_ex[7] = (uint8_t)ci;
            dec.el_vc[7] = (uint8_t)(ci < 6 ? 1 : 0);
            D.push_back(dec);
            if (b) { if (d < 4) rec(sc); k++; q = c; }
        }
    };
    rec("");
    N_DEC = (int)D.size();
}

struct Col {
    vector<int> id;
    int n = 0;
};

// Fast flat open-addressing hash map for uint64_t -> int
Col build_col(int code) {
    int dig[8];
    int tmp = code;
    for (int i = 0; i < 8; i++) { dig[i] = tmp % 3; tmp /= 3; }

    Col col;
    col.id.resize(N_DEC);
    // Estimate table size: power of 2
    // Use compact open addressing map
    uint32_t cap = 16384;
    // Check how many exact letter fields to pick initial cap
    int ex_cnt = 0;
    for (int i = 0; i < 8; i++) if (dig[i] == 0) ex_cnt++;
    if (ex_cnt >= 4) cap = 131072;
    else if (ex_cnt == 3) cap = 65536;
    else if (ex_cnt <= 1) cap = 2048;

    vector<uint64_t> keys(cap, UINT64_MAX);
    vector<int> vals(cap);
    uint32_t mask = cap - 1;
    int sz = 0;

    auto grow = [&]() {
        uint32_t ncap = cap * 2, nmask = ncap - 1;
        vector<uint64_t> nkeys(ncap, UINT64_MAX);
        vector<int> nvals(ncap);
        for (uint32_t i = 0; i < cap; i++) {
            if (keys[i] != UINT64_MAX) {
                uint64_t h = keys[i] * 11400714819323198485ULL;
                uint32_t pos = (uint32_t)(h >> (64 - __builtin_ctz(ncap)));
                while (nkeys[pos] != UINT64_MAX) pos = (pos + 1) & nmask;
                nkeys[pos] = keys[i];
                nvals[pos] = vals[i];
            }
        }
        keys.swap(nkeys); vals.swap(nvals); cap = ncap; mask = nmask;
    };

    int shift = 64 - __builtin_ctz(cap);
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i];
        uint64_t k = 0;
        for (int j = 0; j < 8; j++) {
            uint64_t v = (dig[j] == 0) ? d.el_ex[j] : (dig[j] == 1 ? d.el_vc[j] : 0);
            k = (k << 5) | v;
        }
        if (sz * 2 >= (int)cap) { grow(); shift = 64 - __builtin_ctz(cap); }
        uint32_t pos = (uint32_t)((k * 11400714819323198485ULL) >> shift);
        while (keys[pos] != UINT64_MAX && keys[pos] != k) pos = (pos + 1) & mask;
        if (keys[pos] == UINT64_MAX) {
            keys[pos] = k;
            vals[pos] = sz * 2;
            col.id[i] = sz * 2;
            sz++;
        } else {
            col.id[i] = vals[pos];
        }
    }
    col.n = sz;
    return col;
}

// Mode: 0 = M1 (no add_wt), 1 = M2c (add_wt on c), 2 = M2kc (add_wt on !k+c)
struct State {
    vector<int> codes;
    vector<int> Z;
    string Y;
    double lr = 59.0;
    double w0d = 266.0;
    double flr_mul = 2.0; // flr = lr * flr_mul
    int mode = 0;

    int tp_bytes() const {
        int b = (int)Z.size();
        for (int c : codes) b += utf8_len(c);
        return b;
    }
};

double eval_state(const vector<const Col*>& cols, const vector<int>& Z, double lr, double w0d, int mode, double flr_mul) {
    int n = (int)cols.size();
    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j]->n, 0);
    int zm[64];
    double w0[64];
    for (int j = 0; j < n; j++) {
        zm[j] = Z[j] % 11;
        w0[j] = j / w0d;
    }
    double wts[10][64];
    bool init[10] = {};
    double wf[52][64];
    if (mode > 0) memset(wf, 0, sizeof(wf));
    double lg[64];
    int ix[64];
    double inv_lr = 1.0 / lr;
    double inv_flr = 1.0 / (lr * flr_mul);
    double nats = 0.0;

    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i];
        int sk = d.depth * 2 + d.k0;
        if (!init[sk]) {
            init[sk] = true;
            for (int j = 0; j < n; j++) wts[sk][j] = w0[j];
        }
        double* w = wts[sk];
        double* w2 = (mode == 1) ? wf[d.ci] : (mode == 2 ? wf[d.k0 * 26 + d.ci] : nullptr);
        double logt = 0.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j]->id[i];
            ix[j] = k;
            int n0 = cnt[j][k], n1 = cnt[j][k + 1];
            int zj = Z[j], zmj = zm[j];
            double ly, pn, pd;
            if (n0 < MAX_CNT) { ly = LOG_NUM[zmj][n0]; pn = POW_NUM[zmj][n0]; }
            else { double v = n0 * I_VAL[zmj] + 0.2; ly = log(v); pn = pow(v, -0.1); }
            if (n1 < MAX_CNT) { ly -= LOG_DEN[zj][n1]; pd = POW_DEN[zj][n1]; }
            else { double v = n1 + A1_VAL[zj]; ly -= log(v); pd = pow(v, 0.1); }
            lg[j] = 1.0 - pn * pd;
            double wj = mode > 0 ? (w[j] + w2[j]) : w[j];
            logt += wj * ly;
        }
        double t = exp(logt);
        double p = 1.0 / (1.0 + t);
        int b = d.b;
        nats -= log(b ? p : 1.0 - p);
        double bp = b - p;
        double er = bp * inv_lr;
        if (mode == 0) {
            for (int j = 0; j < n; j++) {
                w[j] -= er * lg[j];
                cnt[j][ix[j] + b]++;
            }
        } else {
            double fer = bp * inv_flr;
            for (int j = 0; j < n; j++) {
                w[j] -= er * lg[j];
                w2[j] -= fer * lg[j];
                cnt[j][ix[j] + b]++;
            }
        }
    }
    return nats * INV_LN2 * INV_LOG2_144;
}

// Convert old fr.js feature string "[c,q,k,p0,p1,p2,p3]" + dm into our 8-digit code for [q,k,dm,ps0,ps1,ps2,ps3,c]
// Note: in our element order [q, k, d-4?d:'q', ps0, ps1, ps2, ps3, c]:
//   dm=1 (exact depth) -> digit 0
//   dm=2 (is_final)    -> digit 1
//   dm=0 (depth-indep) -> digit 2
int from_old_feat(const string& f, int dm) {
    int dm_dig = (dm == 1 ? 0 : (dm == 2 ? 1 : 2));
    int d[8];
    d[0] = f[1] - '0'; // q
    d[1] = f[2] - '0'; // k
    d[2] = dm_dig;     // d-4?d:'q'
    d[3] = f[3] - '0'; // ps0 (p0 at d=4)
    d[4] = f[4] - '0'; // ps1 (p1 at d=4)
    d[5] = f[5] - '0'; // ps2 (p2 at d=4)
    d[6] = f[6] - '0'; // ps3 (p3 at d=4)
    d[7] = f[0] - '0'; // c
    int code = 0;
    for (int i = 0; i < 8; i++) code += d[i] * POW3[i];
    return code;
}

// Canonicalize k digit (dig[1]==1 is same as dig[1]==2; pick dig[1]=2 unless dig[1]=1 saves a byte or avoids bad_char)
bool is_valid_code(int code) {
    if (code < 0 || code >= 6561 || bad_char(code)) return false;
    int d1 = (code / 3) % 3;
    if (d1 == 1) return false; // redundant with d1==2
    // Avoid all-ignored feature (every dig==2 or d1==2)
    return true;
}

void save_state(const string& path, const State& st, double data_b) {
    ofstream o(path);
    o << "{\n  \"mode\": " << st.mode << ",\n"
      << "  \"data\": " << fixed << setprecision(4) << data_b << ",\n"
      << "  \"tp\": " << st.tp_bytes() << ",\n"
      << "  \"obj\": " << fixed << setprecision(4) << (data_b + st.tp_bytes()) << ",\n"
      << "  \"lr\": " << st.lr << ",\n"
      << "  \"w0d\": " << st.w0d << ",\n"
      << "  \"flr_mul\": " << st.flr_mul << ",\n"
      << "  \"Y\": \"" << st.Y << "\",\n"
      << "  \"codes\": [";
    for (size_t i = 0; i < st.codes.size(); i++) o << (i ? "," : "") << st.codes[i];
    o << "],\n  \"Z\": [";
    for (size_t i = 0; i < st.Z.size(); i++) o << (i ? "," : "") << st.Z[i];
    o << "]\n}\n";
}

int main(int argc, char** argv) {
    int mode = argc > 1 ? atoi(argv[1]) : 0; // 0=M1, 1=M2c, 2=M2kc
    string out_path = argc > 2 ? argv[2] : "wordle/exp/i/st_m0.json";
    int nthreads = argc > 3 ? atoi(argv[3]) : 10;
    int max_rounds = argc > 4 ? atoi(argv[4]) : 8;

    init_tables();
    ifstream f("wordle/wordle.txt");
    string w;
    while (f >> w) { words.push_back(w); for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l)); }
    build_decisions(Y_cur);

    // Initialize from the 29 features + probe3 dm
    vector<string> init_feats = {
        "0222221","0222211","2222200","0121210","2222002","0222220","0221110","0222111","0220100","1220002",
        "1221012","0022200","0121100","0221011","0001010","2222001","0022221","0222000","1221100","0220122",
        "0202101","0021111","1220000","0201120","2220022","0222200","0220010","0022210","0221000"
    };
    string init_dms = "10020211110011011000010010120";
    State st;
    st.mode = mode;
    st.Y = Y_cur;
    st.Z = {3,27,3,48,0,124,80,125,70,22,114,44,69,80,68,69,81,73,83,69,56,58,57,46,80,80,71,56,57};
    for (int j = 0; j < 29; j++) st.codes.push_back(from_old_feat(init_feats[j], init_dms[j] - '0'));
    st.lr = 59.0;
    st.w0d = 266.0;
    st.flr_mul = 2.0;

    // Column cache for active features
    unordered_map<int, Col> cache;
    auto get_col = [&](int code) -> const Col* {
        auto it = cache.find(code);
        if (it != cache.end()) return &it->second;
        auto [it2, _] = cache.emplace(code, build_col(code));
        return &it2->second;
    };
    auto get_cols = [&](const vector<int>& codes) {
        vector<const Col*> out;
        out.reserve(codes.size());
        for (int c : codes) out.push_back(get_col(c));
        return out;
    };

    auto t0 = chrono::steady_clock::now();
    double cur_data = eval_state(get_cols(st.codes), st.Z, st.lr, st.w0d, st.mode, st.flr_mul);
    auto t1 = chrono::steady_clock::now();
    double cur_obj = cur_data + st.tp_bytes();
    cout << "START mode=" << mode << " n=" << st.codes.size()
         << " data=" << fixed << setprecision(3) << cur_data
         << " tp=" << st.tp_bytes() << " obj=" << cur_obj
         << " (" << chrono::duration_cast<chrono::milliseconds>(t1 - t0).count() << " ms/eval)" << endl;
    save_state(out_path, st, cur_data);

    // Parallel job runner
    auto run_par = [&](int njobs, function<void(int)> fn) {
        atomic<int> next_job(0);
        vector<thread> ts;
        for (int t = 0; t < nthreads; t++) {
            ts.emplace_back([&]() {
                while (true) {
                    int idx = next_job.fetch_add(1);
                    if (idx >= njobs) break;
                    fn(idx);
                }
            });
        }
        for (auto& th : ts) th.join();
    };

    // Valid Z values
    vector<int> valid_Z;
    for (int z = 0; z < 128; z++) if (!bad_char(z)) valid_Z.push_back(z);
    // Representative Z values for fast screening
    vector<int> screen_Z = {0, 22, 44, 57, 69, 80, 95, 114, 124};

    // All valid feature codes
    vector<int> all_codes;
    for (int c = 0; c < 6561; c++) if (is_valid_code(c)) all_codes.push_back(c);
    cout << "Candidate space: " << all_codes.size() << " features." << endl;

    for (int round = 1; round <= max_rounds; round++) {
        double round_start = cur_obj;
        cout << "\n========== ROUND " << round << " (obj=" << fixed << setprecision(3) << cur_obj
             << " data=" << cur_data << " tp=" << st.tp_bytes() << " n=" << st.codes.size() << ") ==========" << endl;

        // --- PHASE 1: Greedy Drop ---
        while (st.codes.size() > 5) {
            int n = (int)st.codes.size();
            auto base_cols = get_cols(st.codes);
            vector<double> scores(n, 1e18);
            run_par(n, [&](int j) {
                vector<const Col*> cc; vector<int> zz;
                for (int i = 0; i < n; i++) if (i != j) { cc.push_back(base_cols[i]); zz.push_back(st.Z[i]); }
                double d = eval_state(cc, zz, st.lr, st.w0d, st.mode, st.flr_mul);
                scores[j] = d + st.tp_bytes() - utf8_len(st.codes[j]) - 1;
            });
            int bj = (int)(min_element(scores.begin(), scores.end()) - scores.begin());
            if (scores[bj] < cur_obj - 0.02) {
                cout << "  [DROP] idx=" << bj << " code=" << st.codes[bj] << " obj " << cur_obj << " -> " << scores[bj] << endl;
                st.codes.erase(st.codes.begin() + bj);
                st.Z.erase(st.Z.begin() + bj);
                cur_obj = scores[bj];
                cur_data = cur_obj - st.tp_bytes();
                save_state(out_path, st, cur_data);
            } else break;
        }

        // --- PHASE 2: Single-digit mutations on existing features ---
        for (int pass = 0; pass < 2; pass++) {
            bool any_mut = false;
            int n = (int)st.codes.size();
            unordered_set<int> used(st.codes.begin(), st.codes.end());
            auto base_cols = get_cols(st.codes);

            struct MutCand { int j, ncode, bestz; double obj; };
            vector<pair<int, int>> jobs;
            for (int j = 0; j < n; j++) {
                int c = st.codes[j];
                for (int pos = 0; pos < 8; pos++) {
                    int oldd = (c / POW3[pos]) % 3;
                    for (int nd = 0; nd < 3; nd++) {
                        if (nd == oldd) continue;
                        int nc = c + (nd - oldd) * POW3[pos];
                        if (!is_valid_code(nc) || used.count(nc)) continue;
                        jobs.push_back({j, nc});
                    }
                }
            }
            vector<MutCand> res(jobs.size());
            run_par((int)jobs.size(), [&](int idx) {
                int j = jobs[idx].first, nc = jobs[idx].second;
                Col ncol = build_col(nc);
                vector<const Col*> cc = base_cols;
                cc[j] = &ncol;
                vector<int> zz = st.Z;
                int dt = utf8_len(nc) - utf8_len(st.codes[j]);
                double best = 1e18; int bz = st.Z[j];
                // Try current Z plus 4 neighbors
                int ztry[5] = {st.Z[j], 57, 69, 80, 95};
                for (int t = 0; t < 5; t++) {
                    int z = ztry[t];
                    if (t > 0 && z == st.Z[j]) continue;
                    zz[j] = z;
                    double d = eval_state(cc, zz, st.lr, st.w0d, st.mode, st.flr_mul);
                    double o = d + st.tp_bytes() + dt;
                    if (o < best) { best = o; bz = z; }
                }
                res[idx] = {j, nc, bz, best};
            });
            auto best_it = min_element(res.begin(), res.end(), [](auto& a, auto& b){ return a.obj < b.obj; });
            if (best_it != res.end() && best_it->obj < cur_obj - 0.05) {
                cout << "  [MUT] idx=" << best_it->j << " " << st.codes[best_it->j] << " -> " << best_it->ncode
                     << " z=" << best_it->bestz << " obj " << cur_obj << " -> " << best_it->obj << endl;
                st.codes[best_it->j] = best_it->ncode;
                st.Z[best_it->j] = best_it->bestz;
                cur_obj = best_it->obj;
                cur_data = cur_obj - st.tp_bytes();
                save_state(out_path, st, cur_data);
                any_mut = true;
            }
            if (!any_mut) break;
        }

        // --- PHASE 3: Full Greedy Add Scan over ALL 4,374 features (up to 4 additions per round) ---
        for (int add_step = 0; add_step < 4 && st.codes.size() < 55; add_step++) {
            unordered_set<int> used(st.codes.begin(), st.codes.end());
            vector<int> cands;
            for (int c : all_codes) if (!used.count(c)) cands.push_back(c);
            auto base_cols = get_cols(st.codes);

            // Screen all candidates at j=0 (initial weight 0!) with z=70 and z=95, wait: inserting at pos 0 gives w0=0!
            struct AddRes { int code, z; double obj; };
            vector<AddRes> res(cands.size());
            int n = (int)st.codes.size();
            run_par((int)cands.size(), [&](int idx) {
                int nc = cands[idx];
                Col ncol = build_col(nc);
                // Insert at index 0 so initial weight is 0 (clean signal!)
                vector<const Col*> cc; cc.reserve(n + 1);
                cc.push_back(&ncol);
                for (auto* p : base_cols) cc.push_back(p);
                vector<int> zz; zz.reserve(n + 1);
                zz.push_back(80);
                for (int z : st.Z) zz.push_back(z);
                double bd = eval_state(cc, zz, st.lr, st.w0d, st.mode, st.flr_mul);
                res[idx] = {nc, 80, bd + st.tp_bytes() + utf8_len(nc) + 1};
            });
            sort(res.begin(), res.end(), [](auto& a, auto& b){ return a.obj < b.obj; });
            // Fine-tune top 30 candidates across all screen_Z and best insertion position
            int topK = min(30, (int)res.size());
            double best_obj = cur_obj;
            int best_code = -1, best_z = 70, best_pos = 0;
            mutex mtx;
            run_par(topK, [&](int idx) {
                int nc = res[idx].code;
                Col ncol = build_col(nc);
                for (int pos : {0, n / 2, n}) {
                    vector<const Col*> cc = base_cols;
                    cc.insert(cc.begin() + pos, &ncol);
                    vector<int> zz = st.Z;
                    zz.insert(zz.begin() + pos, 70);
                    for (int z : screen_Z) {
                        zz[pos] = z;
                        double d = eval_state(cc, zz, st.lr, st.w0d, st.mode, st.flr_mul);
                        double o = d + st.tp_bytes() + utf8_len(nc) + 1;
                        lock_guard<mutex> lk(mtx);
                        if (o < best_obj) { best_obj = o; best_code = nc; best_z = z; best_pos = pos; }
                    }
                }
            });
            if (best_code != -1 && best_obj < cur_obj - 0.05) {
                cout << "  [ADD] code=" << best_code << " (len=" << utf8_len(best_code) << ") z=" << best_z
                     << " pos=" << best_pos << " obj " << cur_obj << " -> " << best_obj
                     << " (top5: " << res[0].code << ":" << setprecision(2) << res[0].obj
                     << ", " << res[1].code << ":" << res[1].obj << ")" << setprecision(3) << endl;
                st.codes.insert(st.codes.begin() + best_pos, best_code);
                st.Z.insert(st.Z.begin() + best_pos, best_z);
                cur_obj = best_obj;
                cur_data = cur_obj - st.tp_bytes();
                save_state(out_path, st, cur_data);
            } else {
                cout << "  [ADD] no improvement (best cand " << res[0].code << " obj=" << best_obj << ")" << endl;
                break;
            }
        }

        // --- PHASE 4: Full Z coordinate descent + lr / w0d / flr_mul tune ---
        {
            auto cols = get_cols(st.codes);
            int n = (int)st.codes.size();
            for (int j = 0; j < n; j++) {
                vector<double> sc(valid_Z.size());
                run_par((int)valid_Z.size(), [&](int idx) {
                    vector<int> zz = st.Z;
                    zz[j] = valid_Z[idx];
                    sc[idx] = eval_state(cols, zz, st.lr, st.w0d, st.mode, st.flr_mul);
                });
                int bi = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
                if (sc[bi] < cur_data - 0.01) {
                    st.Z[j] = valid_Z[bi];
                    cur_data = sc[bi];
                    cur_obj = cur_data + st.tp_bytes();
                }
            }
            // Tune lr, w0d, flr_mul
            vector<double> lrs = {30, 35, 40, 45, 50, 55, 59, 65, 72, 80, 90, 105, 120};
            for (double l : lrs) {
                double d = eval_state(cols, st.Z, l, st.w0d, st.mode, st.flr_mul);
                if (d < cur_data - 0.01) { cur_data = d; st.lr = l; cur_obj = cur_data + st.tp_bytes(); }
            }
            // Fine lr around best
            for (double dl : {-4, -2, -1, 1, 2, 4}) {
                double l = st.lr + dl; if (l < 10) continue;
                double d = eval_state(cols, st.Z, l, st.w0d, st.mode, st.flr_mul);
                if (d < cur_data - 0.01) { cur_data = d; st.lr = l; cur_obj = cur_data + st.tp_bytes(); }
            }
            vector<double> w0s = {150, 200, 250, 300, 350, 450, 600, 900};
            for (double w : w0s) {
                double d = eval_state(cols, st.Z, st.lr, w, st.mode, st.flr_mul);
                if (d < cur_data - 0.01) { cur_data = d; st.w0d = w; cur_obj = cur_data + st.tp_bytes(); }
            }
            if (st.mode > 0) {
                for (double fm : {1.0, 1.5, 2.0, 2.5, 3.0, 4.0}) {
                    double d = eval_state(cols, st.Z, st.lr, st.w0d, st.mode, fm);
                    if (d < cur_data - 0.01) { cur_data = d; st.flr_mul = fm; cur_obj = cur_data + st.tp_bytes(); }
                }
            }
            cout << "  [Z/HP] data=" << cur_data << " obj=" << cur_obj
                 << " lr=" << st.lr << " w0d=" << st.w0d << " flr_mul=" << st.flr_mul << endl;
            save_state(out_path, st, cur_data);
        }

        // --- PHASE 5: Context Order Steepest Swap Descent ---
        {
            auto cols = get_cols(st.codes);
            int n = (int)st.codes.size();
            for (int step = 0; step < 15; step++) {
                vector<pair<int, int>> pairs;
                for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) pairs.push_back({a, b});
                vector<double> sc(pairs.size());
                run_par((int)pairs.size(), [&](int idx) {
                    int a = pairs[idx].first, b = pairs[idx].second;
                    auto cc = cols; auto zz = st.Z;
                    swap(cc[a], cc[b]); swap(zz[a], zz[b]);
                    sc[idx] = eval_state(cc, zz, st.lr, st.w0d, st.mode, st.flr_mul);
                });
                int bi = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
                if (sc[bi] < cur_data - 0.03) {
                    int a = pairs[bi].first, b = pairs[bi].second;
                    swap(st.codes[a], st.codes[b]);
                    swap(st.Z[a], st.Z[b]);
                    swap(cols[a], cols[b]);
                    cur_data = sc[bi];
                    cur_obj = cur_data + st.tp_bytes();
                } else break;
            }
            cout << "  [ORD] data=" << cur_data << " obj=" << cur_obj << endl;
            save_state(out_path, st, cur_data);
        }

        // --- PHASE 6: Prune again if any old features became redundant ---
        while (st.codes.size() > 5) {
            int n = (int)st.codes.size();
            auto base_cols = get_cols(st.codes);
            vector<double> scores(n, 1e18);
            run_par(n, [&](int j) {
                vector<const Col*> cc; vector<int> zz;
                for (int i = 0; i < n; i++) if (i != j) { cc.push_back(base_cols[i]); zz.push_back(st.Z[i]); }
                double d = eval_state(cc, zz, st.lr, st.w0d, st.mode, st.flr_mul);
                scores[j] = d + st.tp_bytes() - utf8_len(st.codes[j]) - 1;
            });
            int bj = (int)(min_element(scores.begin(), scores.end()) - scores.begin());
            if (scores[bj] < cur_obj - 0.02) {
                cout << "  [DROP2] idx=" << bj << " code=" << st.codes[bj] << " obj " << cur_obj << " -> " << scores[bj] << endl;
                st.codes.erase(st.codes.begin() + bj);
                st.Z.erase(st.Z.begin() + bj);
                cur_obj = scores[bj];
                cur_data = cur_obj - st.tp_bytes();
                save_state(out_path, st, cur_data);
            } else break;
        }

        // Clear cache periodically if large
        if (cache.size() > 300) cache.clear();
        if (round_start - cur_obj < 0.15) {
            cout << "Converged at round " << round << "!" << endl;
            break;
        }
    }

    cout << "\nFINAL mode=" << mode << " n=" << st.codes.size()
         << " data=" << fixed << setprecision(3) << cur_data
         << " tp=" << st.tp_bytes() << " obj=" << cur_obj << endl;
    return 0;
}
