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
#include <random>
#include <chrono>
using namespace std;

// Exact JS decoder layout (winning [,x,V] map!):
// el = [c, ps0, ps1, ps2, ps3, q, d-4?d:'q', k]  (indices 0..7)
// dig = 0 (ignored), 1 (exact), 2 (Y.search(x)<6)
// dig[7] (k) is only 0 or 1 (2 is redundant with 0 -> every code < 4374!)
// code = sum_{i=0..7} dig[i] * 3^i

static inline bool bad_char(int c) { return c == 10 || c == 13 || c == 34 || c == 92; }
static inline int utf8_len(int c) { return c < 128 ? 1 : (c < 2048 ? 2 : 3); }
static const int POW3[9] = {1, 3, 9, 27, 81, 243, 729, 2187, 6561};

struct Dec {
    uint8_t el_ex[9];
    uint8_t el_vc[9];
    uint8_t depth, k0, ci, b;
};

static vector<string> words;
static unordered_set<string> pre[6];
static string Y_cur;
static int yidx[128];
static vector<Dec> D;
static int DMODE = 0;
static double EPS = getenv("EPS") ? atof(getenv("EPS")) : 0.1;
static int FEAT = getenv("FEAT") ? atoi(getenv("FEAT")) : 1;
static double A0 = getenv("A0") ? atof(getenv("A0")) : 0.2;
static char CLS_OP = 0, CLS_L = 0; // 0: vowel (Y.search<6); '>' or '<': x OP 'L'
static int vc_let(int ch) { return CLS_OP==0 ? (yidx[ch] < 6) : CLS_OP=='>' ? (ch > CLS_L) : (ch < CLS_L); }
static int vc_pad() { return CLS_OP==0 ? 1 : CLS_OP=='<'; }
static int vc_qu() { return CLS_OP==0 ? 1 : 0; }
static int vc_d(int d) { return CLS_OP==0 ? (d<4) : d<4 ? 0 : vc_let('q'); }
static int N_DEC = 0;

static const int MAX_CNT = 16384;
static double LOG_NUM[16][MAX_CNT], POW_NUM[16][MAX_CNT];
static double LOG_DEN[128][MAX_CNT], POW_DEN[128][MAX_CNT];
static double I_VAL[16], A1_VAL[128];
static int G_IMOD = 8;
static double G_IBASE = 1.0, G_A1B = 0.9, G_A1C = 227.0;
static const double INV_LOG2_144 = 1.0 / log2(144.0);
static const double INV_LN2 = 1.0 / log(2.0);

void init_tables(int imod, double ibase, double a1b, double a1c) {
    G_IMOD = imod; G_IBASE = ibase; G_A1B = a1b; G_A1C = a1c;
    for (int m = 0; m < imod; m++) {
        I_VAL[m] = pow(2.0, ibase - m);
        for (int n = 0; n < MAX_CNT; n++) {
            double v = n * I_VAL[m] + A0;
            LOG_NUM[m][n] = log(v);
            POW_NUM[m][n] = pow(v, -EPS);
        }
    }
    for (int z = 0; z < 128; z++) {
        A1_VAL[z] = getenv("A1F") && atoi(getenv("A1F")) == 1 ? (z ? a1c * pow(z, -a1b) : 1e300) : pow(a1b, z) * a1c;
        for (int n = 0; n < MAX_CNT; n++) {
            double v = n + A1_VAL[z];
            LOG_DEN[z][n] = log(v);
            POW_DEN[z][n] = pow(v, EPS);
        }
    }
}

void build_decisions(const string& Y) {
    Y_cur = Y;
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y[i]] = i;
    D.clear(); D.reserve(310000);
    function<void(string)> rec = [&](string s) {
        int k = 0, q = -1, d = (int)s.size();
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci]; string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            Dec dec; dec.depth = d; dec.k0 = (k == 0); dec.ci = ci; dec.b = b;
            // el = [c, ps0, ps1, ps2, ps3, q, d-4?d:'q', k]
            dec.el_ex[0] = ci;
            dec.el_vc[0] = vc_let((unsigned char)c);
            for (int p = 0; p < 4; p++) {
                int sp_idx = p - (4 - d);
                if (sp_idx < 0) { dec.el_ex[1+p] = 26; dec.el_vc[1+p] = vc_pad(); }
                else { int ch = (unsigned char)s[sp_idx]; dec.el_ex[1+p] = yidx[ch]; dec.el_vc[1+p] = vc_let(ch); }
            }
            dec.el_ex[5] = (q < 0 ? 26 : yidx[q]);
            dec.el_vc[5] = (q < 0 ? vc_qu() : vc_let(q));
            dec.el_ex[6] = d;
            dec.el_vc[6] = vc_d(d);
            if (DMODE == 3) dec.el_vc[6] = 1;
            if (d == 4 && DMODE == 1) { dec.el_ex[6] = 4 + ci; dec.el_vc[6] = vc_let((unsigned char)c); }
            if (d == 4 && DMODE == 2) { dec.el_ex[6] = q < 0 ? 31 : 4 + yidx[q]; dec.el_vc[6] = q < 0 ? 1 : vc_let(q); }
            dec.el_ex[7] = k;
            dec.el_vc[7] = 1;
            { int v = -1; // FEAT 1: s.search(c) (left index), 2: right-aligned padded lastIndexOf, 3: s.match(c) (present)
              if (FEAT == 1) { auto f = s.find(c); v = f == string::npos ? -1 : (int)f; }
              else if (FEAT == 2) { auto f = s.rfind(c); v = f == string::npos ? -1 : (int)f + 4 - d; }
              else if (FEAT == 4) { auto f = s.find(c); v = f == string::npos ? -1 : (int)f + 4 - d; }
              else if (FEAT == 5) { v = d > 0 && s[d-1] == c; }
              else if (FEAT == 6 || FEAT == 7) { string t = s + c; v = -1; for (int u = 0; u + 1 < (int)t.size(); u++) if (t[u] == t[u+1]) { v = u; break; } if (FEAT == 6) v = v >= 0; }
              else if (FEAT == 8 || FEAT == 11) { string t = s + c; v = 0; int gap = FEAT == 8 ? 2 : 9; for (int u = 0; u < (int)t.size(); u++) for (int w = u + 1; w < (int)t.size() && w <= u + gap; w++) if (t[u] == t[w]) v = 1; }
              else { v = s.find(c) != string::npos; }
              dec.el_ex[8] = v + 1; dec.el_vc[8] = 1; }
            D.push_back(dec);
            if (b) { if (d < 4) rec(sc); k++; q = c; }
        }
    };
    rec(""); N_DEC = (int)D.size();
}

struct Col { vector<int> id; int n = 0; };

Col build_col(int code) {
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
        const auto& d = D[i]; uint64_t k = 0;
        for (int j = 0; j < 9; j++) {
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

bool is_valid_code(int code) {
    if (code <= 0 || code >= 13122 || (code / 2187) % 3 == 2 || bad_char(code)) return false;
    // dig[7] is always 0 or 1 since code < 4374 = 2 * 2187
    return true;
}

double eval_state(const vector<const Col*>& cols, const vector<int>& Z, double lr, double w0d) {
    int n = (int)cols.size();
    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j]->n, 0);
    int zm[64]; double w0[64];
    for (int j = 0; j < n; j++) { zm[j] = Z[j] % G_IMOD; w0[j] = j / w0d; }
    double wts[10][64]; bool init[10] = {};
    double lg[64]; int ix[64];
    double inv_lr = 1.0 / lr, nats = 0.0;
    static double LRA = getenv("LRA") ? atof(getenv("LRA")) : -1, LRB = getenv("LRB") ? atof(getenv("LRB")) : 1;
    double ilj[64]; for (int j = 0; j < n; j++) ilj[j] = LRA < 0 ? 1.0 : lr / (LRA + LRB * (getenv("LRZ") ? Z[j] : j));
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; int sk = d.depth * 2 + d.k0;
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = w0[j]; }
        double* w = wts[sk]; double logt = 0.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j]->id[i]; ix[j] = k;
            int n0 = cnt[j][k], n1 = cnt[j][k + 1], zj = Z[j], zmj = zm[j];
            double ly, pn, pd;
            if (n0 < MAX_CNT) { ly = LOG_NUM[zmj][n0]; pn = POW_NUM[zmj][n0]; }
            else { double v = n0 * I_VAL[zmj] + A0; ly = log(v); pn = pow(v, -EPS); }
            if (n1 < MAX_CNT) { ly -= LOG_DEN[zj][n1]; pd = POW_DEN[zj][n1]; }
            else { double v = n1 + A1_VAL[zj]; ly -= log(v); pd = pow(v, EPS); }
            lg[j] = 1.0 - pn * pd;
            logt += w[j] * ly;
        }
        double p = 1.0 / (1.0 + exp(logt));
        int b = d.b; nats -= log(b ? p : 1.0 - p);
        double er = (b - p) * inv_lr;
        for (int j = 0; j < n; j++) { w[j] -= er * ilj[j] * lg[j]; cnt[j][ix[j] + b]++; }
    }
    return nats * INV_LN2 * INV_LOG2_144;
}

struct State {
    vector<int> codes, Z;
    string Y;
    double lr = 59.0, w0d = 250.0;
    int tp_bytes() const {
        int b = (int)Z.size();
        for (int c : codes) b += utf8_len(c);
        return b;
    }
};

void save_state(const string& path, const State& st, double data_b) {
    ofstream o(path);
    o << "{\n  \"layout\": \"c,ps,q,dm,k_comma\",\n"
      << "  \"imod\": " << G_IMOD << ",\n"
      << "  \"ibase\": " << G_IBASE << ",\n"
      << "  \"a1b\": " << G_A1B << ",\n"
      << "  \"a1c\": " << G_A1C << ",\n"
      << "  \"data\": " << fixed << setprecision(4) << data_b << ",\n"
      << "  \"tp\": " << st.tp_bytes() << ",\n"
      << "  \"obj\": " << fixed << setprecision(4) << (data_b + st.tp_bytes()) << ",\n"
      << "  \"lr\": " << st.lr << ",\n"
      << "  \"w0d\": " << st.w0d << ",\n"
      << "  \"Y\": \"" << st.Y << "\",\n"
      << "  \"codes\": [";
    for (size_t i = 0; i < st.codes.size(); i++) o << (i ? "," : "") << st.codes[i];
    o << "],\n  \"Z\": [";
    for (size_t i = 0; i < st.Z.size(); i++) o << (i ? "," : "") << st.Z[i];
    o << "]\n}\n";
}

// Convert old search.cpp code ([q,k,dm,ps0..3,c] with 0:ex,1:vc,2:ig) -> new code ([c,ps0..3,q,dm,k] with 0:ig,1:ex,2:vc)
int convert_old_code(int old_c) {
    int od[8]; int t = old_c;
    for (int i = 0; i < 8; i++) { od[i] = t % 3; t /= 3; }
    // old idx: 0=q, 1=k, 2=dm, 3=ps0, 4=ps1, 5=ps2, 6=ps3, 7=c
    // new idx: 0=c(7), 1=ps0(3), 2=ps1(4), 3=ps2(5), 4=ps3(6), 5=q(0), 6=dm(2), 7=k(1)
    int perm[8] = {7, 3, 4, 5, 6, 0, 2, 1};
    int mapd[3] = {1, 2, 0}; // 0:ex->1, 1:vc->2, 2:ig->0
    int nc = 0;
    for (int i = 0; i < 8; i++) {
        int v = mapd[od[perm[i]]];
        if (i == 7 && v == 2) v = 0; // k vc -> ig
        nc += v * POW3[i];
    }
    return nc;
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
double parse_num(const string& s, const string& key, double def) {
    auto p = s.find("\"" + key + "\""); if (p == string::npos) return def;
    p = s.find(':', p) + 1; return stod(s.substr(p));
}
string parse_str(const string& s, const string& key) {
    auto p = s.find("\"" + key + "\""); p = s.find(':', p) + 1; p = s.find('"', p) + 1;
    return s.substr(p, s.find('"', p) - p);
}

int main(int argc, char** argv) {
    // Usage: ./deep in.json out.json imod ibase a1b a1c max_rounds sa_iters [Y_override]
    string in_path = argc > 1 ? argv[1] : "wordle/exp/i/st_m0_r2.json";
    string out_path = argc > 2 ? argv[2] : "wordle/exp/i/st_deep.json";
    int imod = argc > 3 ? atoi(argv[3]) : 8;
    double ibase = argc > 4 ? atof(argv[4]) : 1.0;
    double a1b = argc > 5 ? atof(argv[5]) : 0.9;
    double a1c = argc > 6 ? atof(argv[6]) : 227.0;
    int max_rounds = argc > 7 ? atoi(argv[7]) : 5;
    int sa_iters = argc > 8 ? atoi(argv[8]) : 250; // batches of 10 = 2500 evals
    string Y_ov = argc > 9 ? argv[9] : "";

    init_tables(imod, ibase, a1b, a1c);
    if (getenv("DMODE")) DMODE = atoi(getenv("DMODE"));
    if (getenv("CLS") && *getenv("CLS")) { CLS_OP = getenv("CLS")[0]; CLS_L = getenv("CLS")[1]; }
    ifstream f(getenv("WL") ? getenv("WL") : "wordle/wordle.txt"); string w;
    while (f >> w) { words.push_back(w); for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l)); }

    ifstream sf(in_path); string js((istreambuf_iterator<char>(sf)), istreambuf_iterator<char>());
    State st;
    st.Y = Y_ov.empty() ? parse_str(js, "Y") : Y_ov;
    st.lr = parse_num(js, "lr", 59.0);
    st.w0d = parse_num(js, "w0d", 250.0);
    auto raw_codes = parse_arr(js, "codes");
    auto raw_Z = parse_arr(js, "Z");
    bool is_new = (js.find("c,ps,q,dm,k_comma") != string::npos);
    if (is_new) {
        st.codes = raw_codes; st.Z = raw_Z;
    } else {
        for (int c : raw_codes) st.codes.push_back(convert_old_code(c));
        // Remap Z from old (imod=11, ib=1, a1b=0.9, a1c=227) to new formula!
        for (int oz : raw_Z) {
            double ti = log(pow(2.0, 1.0 - oz % 11)), ta = log(pow(0.9, oz) * 227.0);
            double bd = 1e18; int bz = 50;
            for (int z = 0; z < 128; z++) if (!bad_char(z)) {
                double d = pow(log(I_VAL[z % imod]) - ti, 2) + pow(log(A1_VAL[z]) - ta, 2);
                if (d < bd) { bd = d; bz = z; }
            }
            st.Z.push_back(bz);
        }
    }

    if (getenv("REMAP")) {
        for (auto& oz : st.Z) {
            double ti = log(pow(2.0, 1.0 - oz % 8)), ta = log(pow(0.9, oz) * 225.0);
            double bd = 1e18; int bz = 50;
            for (int z = 1; z < 128; z++) if (!bad_char(z)) {
                double d = pow(log(I_VAL[z % imod]) - ti, 2) + pow(log(A1_VAL[z]) - ta, 2);
                if (d < bd) { bd = d; bz = z; }
            }
            oz = bz;
        }
    }
    build_decisions(st.Y);
    unordered_map<int, Col> cache;
    auto get_col = [&](int code) -> const Col* {
        auto it = cache.find(code); if (it != cache.end()) return &it->second;
        return &cache.emplace(code, build_col(code)).first->second;
    };
    auto get_cols = [&](const vector<int>& codes) {
        vector<const Col*> out; out.reserve(codes.size());
        for (int c : codes) out.push_back(get_col(c));
        return out;
    };

    auto run_par = [&](int njobs, function<void(int)> fn) {
        atomic<int> nxt(0); vector<thread> ts;
        for (int t = 0; t < 10; t++) ts.emplace_back([&]{ while (true) { int i = nxt.fetch_add(1); if (i >= njobs) break; fn(i); } });
        for (auto& t : ts) t.join();
    };

    vector<int> valid_Z; for (int z = (getenv("A1F") && atoi(getenv("A1F")) == 1); z < 128; z++) if (!bad_char(z)) valid_Z.push_back(z);
    vector<int> screen_Z = {0, 16, 32, 48, 57, 68, 80, 96, 112, 124};
    vector<int> all_codes; for (int c = 1; c < 13122; c++) if (is_valid_code(c)) all_codes.push_back(c);

    double cur_data = eval_state(get_cols(st.codes), st.Z, st.lr, st.w0d);
    double cur_obj = cur_data + st.tp_bytes();
    cout << "START n=" << st.codes.size() << " imod=" << imod << " ib=" << ibase << " a1c=" << a1c
         << " data=" << fixed << setprecision(3) << cur_data << " tp=" << st.tp_bytes()
         << " obj=" << cur_obj << " Y=" << st.Y << endl;
    save_state(out_path, st, cur_data);
    if (getenv("NOTUNE")) return 0;

    // Helper: Z + HP coordinate descent
    auto tune_zhp = [&]() {
        auto cols = get_cols(st.codes);
        int n = (int)st.codes.size();
        for (int j = 0; j < n; j++) {
            vector<double> sc(valid_Z.size());
            run_par((int)valid_Z.size(), [&](int idx) {
                auto zz = st.Z; zz[j] = valid_Z[idx];
                sc[idx] = eval_state(cols, zz, st.lr, st.w0d);
            });
            int bi = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[bi] < cur_data - 0.005) { st.Z[j] = valid_Z[bi]; cur_data = sc[bi]; cur_obj = cur_data + st.tp_bytes(); }
        }
        for (double dl : {-6, -3, -2, -1, 1, 2, 3, 6}) {
            double l = st.lr + dl; if (l < 20) continue;
            double d = eval_state(cols, st.Z, l, st.w0d);
            if (d < cur_data - 0.005) { cur_data = d; st.lr = l; cur_obj = cur_data + st.tp_bytes(); }
        }
        for (double w : {160.0, 200.0, 230.0, 260.0, 300.0, 350.0, 420.0}) {
            double d = eval_state(cols, st.Z, st.lr, w);
            if (d < cur_data - 0.005) { cur_data = d; st.w0d = w; cur_obj = cur_data + st.tp_bytes(); }
        }
    };

    if (getenv("MUT2")) {
        for (int pass = 0; pass < 20; pass++) {
            int n = (int)st.codes.size();
            unordered_set<int> used(st.codes.begin(), st.codes.end());
            auto base_cols = get_cols(st.codes);
            vector<pair<int, int>> jobs;
            for (int j = 0; j < n; j++) {
                int c = st.codes[j];
                for (int p1 = 0; p1 < 9; p1++) for (int p2 = p1 + 1; p2 < 9; p2++) {
                    int o1 = (c / POW3[p1]) % 3, o2 = (c / POW3[p2]) % 3;
                    for (int n1 = 0; n1 < 3; n1++) for (int n2 = 0; n2 < 3; n2++) {
                        if (n1 == o1 || n2 == o2 || (p1 >= 7 && n1 == 2) || (p2 >= 7 && n2 == 2)) continue;
                        int nc = c + (n1 - o1) * POW3[p1] + (n2 - o2) * POW3[p2];
                        if (!is_valid_code(nc) || used.count(nc)) continue;
                        jobs.push_back({j, nc});
                    }
                }
            }
            vector<double> res(jobs.size());
            run_par((int)jobs.size(), [&](int idx) {
                int j = jobs[idx].first, nc = jobs[idx].second;
                Col ncol = build_col(nc); auto cc = base_cols; cc[j] = &ncol;
                res[idx] = eval_state(cc, st.Z, st.lr, st.w0d) + st.tp_bytes() + utf8_len(nc) - utf8_len(st.codes[j]);
            });
            int bi = (int)(min_element(res.begin(), res.end()) - res.begin());
            if (res[bi] < cur_obj - 0.03) {
                cout << "  [MUT2] j=" << jobs[bi].first << " " << st.codes[jobs[bi].first] << " -> " << jobs[bi].second << " obj " << cur_obj << " -> " << res[bi] << endl;
                st.codes[jobs[bi].first] = jobs[bi].second; cur_obj = res[bi]; cur_data = cur_obj - st.tp_bytes();
                save_state(out_path, st, cur_data);
            } else { cout << "  [MUT2] none (best " << res[bi] << ")" << endl; break; }
        }
        return 0;
    }
    // Initial Z tune for the new formula!
    tune_zhp();
    cout << "  [INIT Z/HP] data=" << cur_data << " tp=" << st.tp_bytes() << " obj=" << cur_obj
         << " lr=" << st.lr << " w0d=" << st.w0d << endl;
    save_state(out_path, st, cur_data);

    vector<int> top_pool; // top candidate codes from full scan

    for (int round = 1; round <= max_rounds; round++) {
        double rstart = cur_obj;
        cout << "\n========== ROUND " << round << " (obj=" << cur_obj << " data=" << cur_data << " tp=" << st.tp_bytes() << " n=" << st.codes.size() << ") ==========" << endl;

        // 1. DROP
        while (st.codes.size() > 8) {
            int n = (int)st.codes.size();
            auto base_cols = get_cols(st.codes);
            vector<double> sc(n);
            run_par(n, [&](int j) {
                vector<const Col*> cc; vector<int> zz;
                for (int i = 0; i < n; i++) if (i != j) { cc.push_back(base_cols[i]); zz.push_back(st.Z[i]); }
                sc[j] = eval_state(cc, zz, st.lr, st.w0d) + st.tp_bytes() - utf8_len(st.codes[j]) - 1;
            });
            int bj = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[bj] < cur_obj - 0.01) {
                cout << "  [DROP] j=" << bj << " code=" << st.codes[bj] << " obj " << cur_obj << " -> " << sc[bj] << endl;
                st.codes.erase(st.codes.begin() + bj); st.Z.erase(st.Z.begin() + bj);
                cur_obj = sc[bj]; cur_data = cur_obj - st.tp_bytes();
                save_state(out_path, st, cur_data);
            } else break;
        }

        // 2. MUT (single-digit mutations, up to 3 passes)
        for (int pass = 0; pass < 3; pass++) {
            int n = (int)st.codes.size();
            unordered_set<int> used(st.codes.begin(), st.codes.end());
            auto base_cols = get_cols(st.codes);
            vector<pair<int, int>> jobs;
            for (int j = 0; j < n; j++) {
                int c = st.codes[j];
                for (int pos = 0; pos < 9; pos++) {
                    int od = (c / POW3[pos]) % 3;
                    for (int nd = 0; nd < 3; nd++) {
                        if (nd == od || (pos >= 7 && nd == 2)) continue;
                        int nc = c + (nd - od) * POW3[pos];
                        if (!is_valid_code(nc) || used.count(nc)) continue;
                        jobs.push_back({j, nc});
                    }
                }
            }
            struct MR { int j, nc, bz; double obj; };
            vector<MR> res(jobs.size());
            run_par((int)jobs.size(), [&](int idx) {
                int j = jobs[idx].first, nc = jobs[idx].second;
                Col ncol = build_col(nc);
                auto cc = base_cols; cc[j] = &ncol;
                auto zz = st.Z;
                int dt = utf8_len(nc) - utf8_len(st.codes[j]);
                double best = 1e18; int bz = st.Z[j];
                int ztry[4] = {st.Z[j], 56, 72, 88};
                for (int t = 0; t < 4; t++) {
                    if (t > 0 && ztry[t] == st.Z[j]) continue;
                    zz[j] = ztry[t];
                    double o = eval_state(cc, zz, st.lr, st.w0d) + st.tp_bytes() + dt;
                    if (o < best) { best = o; bz = ztry[t]; }
                }
                res[idx] = {j, nc, bz, best};
            });
            auto bi = min_element(res.begin(), res.end(), [](auto& a, auto& b){ return a.obj < b.obj; });
            if (bi != res.end() && bi->obj < cur_obj - 0.03) {
                cout << "  [MUT] j=" << bi->j << " " << st.codes[bi->j] << " -> " << bi->nc << " z=" << bi->bz
                     << " obj " << cur_obj << " -> " << bi->obj << endl;
                st.codes[bi->j] = bi->nc; st.Z[bi->j] = bi->bz;
                cur_obj = bi->obj; cur_data = cur_obj - st.tp_bytes();
                save_state(out_path, st, cur_data);
            } else break;
        }

        // 3. FULL ADD SCAN (once per round, saves top 200 for fast 2nd add + 1-for-1 SWAP!)
        {
            unordered_set<int> used(st.codes.begin(), st.codes.end());
            vector<int> cands;
            for (int c : all_codes) if (!used.count(c)) cands.push_back(c);
            auto base_cols = get_cols(st.codes);
            int n = (int)st.codes.size();
            struct AR { int code; double obj; };
            vector<AR> res(cands.size());
            run_par((int)cands.size(), [&](int idx) {
                int nc = cands[idx];
                Col ncol = build_col(nc);
                vector<const Col*> cc; cc.reserve(n + 1); cc.push_back(&ncol);
                for (auto* p : base_cols) cc.push_back(p);
                vector<int> zz; zz.reserve(n + 1); zz.push_back(72);
                for (int z : st.Z) zz.push_back(z);
                double d = eval_state(cc, zz, st.lr, st.w0d);
                res[idx] = {nc, d + st.tp_bytes() + utf8_len(nc) + 1};
            });
            sort(res.begin(), res.end(), [](auto& a, auto& b){ return a.obj < b.obj; });
            top_pool.clear();
            for (int i = 0; i < min(120, (int)res.size()); i++) top_pool.push_back(res[i].code);

            // Try adding up to 2 from top 30
            for (int as = 0; as < 2 && st.codes.size() < 45; as++) {
                unordered_set<int> u2(st.codes.begin(), st.codes.end());
                auto bc = get_cols(st.codes); int nn = (int)st.codes.size();
                vector<int> pool; for (int c : top_pool) if (!u2.count(c) && pool.size() < 30) pool.push_back(c);
                double best_obj = cur_obj; int bc_code = -1, bc_z = 72, bc_pos = 0;
                mutex mtx;
                run_par((int)pool.size(), [&](int idx) {
                    int nc = pool[idx]; Col ncol = build_col(nc);
                    for (int pos : {0, nn / 2, nn}) {
                        auto cc = bc; cc.insert(cc.begin() + pos, &ncol);
                        auto zz = st.Z; zz.insert(zz.begin() + pos, 72);
                        for (int z : screen_Z) {
                            zz[pos] = z;
                            double o = eval_state(cc, zz, st.lr, st.w0d) + st.tp_bytes() + utf8_len(nc) + 1;
                            lock_guard<mutex> lk(mtx);
                            if (o < best_obj) { best_obj = o; bc_code = nc; bc_z = z; bc_pos = pos; }
                        }
                    }
                });
                if (bc_code != -1 && best_obj < cur_obj - 0.03) {
                    cout << "  [ADD] code=" << bc_code << " (L" << utf8_len(bc_code) << ") z=" << bc_z << " pos=" << bc_pos
                         << " obj " << cur_obj << " -> " << best_obj << endl;
                    st.codes.insert(st.codes.begin() + bc_pos, bc_code);
                    st.Z.insert(st.Z.begin() + bc_pos, bc_z);
                    cur_obj = best_obj; cur_data = cur_obj - st.tp_bytes();
                    save_state(out_path, st, cur_data);
                } else {
                    cout << "  [ADD] none (best " << res[0].code << " obj=" << best_obj << ")" << endl;
                    break;
                }
            }

            // 1-for-1 SWAP: try replacing each existing feature with top 25 from top_pool!
            for (int sp = 0; sp < 2; sp++) {
                unordered_set<int> u2(st.codes.begin(), st.codes.end());
                auto bc = get_cols(st.codes); int nn = (int)st.codes.size();
                vector<int> pool; for (int c : top_pool) if (!u2.count(c) && pool.size() < 25) pool.push_back(c);
                vector<Col> pcols(pool.size());
                for (size_t i = 0; i < pool.size(); i++) pcols[i] = build_col(pool[i]);
                vector<pair<int, int>> jobs;
                for (int j = 0; j < nn; j++) for (int pi = 0; pi < (int)pool.size(); pi++) jobs.push_back({j, pi});
                struct SR { int j, nc, bz; double obj; };
                vector<SR> sres(jobs.size());
                run_par((int)jobs.size(), [&](int idx) {
                    int j = jobs[idx].first, pi = jobs[idx].second, nc = pool[pi];
                    auto cc = bc; cc[j] = &pcols[pi];
                    auto zz = st.Z; int dt = utf8_len(nc) - utf8_len(st.codes[j]);
                    double best = 1e18; int bz = 72;
                    for (int z : {st.Z[j], 64, 80}) {
                        zz[j] = z;
                        double o = eval_state(cc, zz, st.lr, st.w0d) + st.tp_bytes() + dt;
                        if (o < best) { best = o; bz = z; }
                    }
                    sres[idx] = {j, nc, bz, best};
                });
                auto bi = min_element(sres.begin(), sres.end(), [](auto& a, auto& b){ return a.obj < b.obj; });
                if (bi != sres.end() && bi->obj < cur_obj - 0.03) {
                    cout << "  [SWAP] j=" << bi->j << " " << st.codes[bi->j] << " -> " << bi->nc << " z=" << bi->bz
                         << " obj " << cur_obj << " -> " << bi->obj << endl;
                    st.codes[bi->j] = bi->nc; st.Z[bi->j] = bi->bz;
                    cur_obj = bi->obj; cur_data = cur_obj - st.tp_bytes();
                    save_state(out_path, st, cur_data);
                } else break;
            }
        }

        // 4. Z + HP
        tune_zhp();
        cout << "  [Z/HP] data=" << cur_data << " tp=" << st.tp_bytes() << " obj=" << cur_obj
             << " lr=" << st.lr << " w0d=" << st.w0d << endl;
        save_state(out_path, st, cur_data);

        // 5. ORD steepest swap (up to 8 steps)
        {
            auto cols = get_cols(st.codes); int n = (int)st.codes.size();
            for (int step = 0; step < 8; step++) {
                vector<pair<int, int>> pairs;
                for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) pairs.push_back({a, b});
                vector<double> sc(pairs.size());
                run_par((int)pairs.size(), [&](int idx) {
                    int a = pairs[idx].first, b = pairs[idx].second;
                    auto cc = cols; auto zz = st.Z; swap(cc[a], cc[b]); swap(zz[a], zz[b]);
                    sc[idx] = eval_state(cc, zz, st.lr, st.w0d);
                });
                int bi = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
                if (sc[bi] < cur_data - 0.02) {
                    int a = pairs[bi].first, b = pairs[bi].second;
                    swap(st.codes[a], st.codes[b]); swap(st.Z[a], st.Z[b]); swap(cols[a], cols[b]);
                    cur_data = sc[bi]; cur_obj = cur_data + st.tp_bytes();
                } else break;
            }
            cout << "  [ORD] data=" << cur_data << " obj=" << cur_obj << endl;
            save_state(out_path, st, cur_data);
        }

        if (cache.size() > 300) cache.clear();
        if (rstart - cur_obj < 0.08) {
            cout << "Joint search converged at round " << round << "!" << endl;
            break;
        }
    }

    // === SIMULATED ANNEALING PHASE ===
    if (sa_iters > 0) {
        cout << "\n========== SA PHASE (" << sa_iters << " batches x 10 = " << sa_iters*10 << " evals) ==========" << endl;
        State best_st = st;
        double best_obj = cur_obj, best_data = cur_data;
        State cur_st = st;
        double sa_obj = cur_obj;
        mt19937 rng(getenv("SEED") ? atoi(getenv("SEED")) : 20261203);

        for (int it = 0; it < sa_iters; it++) {
            double frac = (double)it / max(1, sa_iters - 1);
            double temp = (getenv("T0") ? atof(getenv("T0")) : 0.25) * pow(0.08, frac); // 0.25 -> 0.02
            // Generate 10 candidates
            vector<State> cands(10, cur_st);
            for (int k = 0; k < 10; k++) {
                auto& s = cands[k];
                int nmoves = 1 + (rng() % 3 == 0 ? 1 : 0);
                for (int m = 0; m < nmoves; m++) {
                    int mv = rng() % 100;
                    int n = (int)s.codes.size();
                    unordered_set<int> used(s.codes.begin(), s.codes.end());
                    if (mv < 25) { // digit mut
                        int j = rng() % n, pos = rng() % 9;
                        int od = (s.codes[j] / POW3[pos]) % 3;
                        int nd = rng() % (pos >= 7 ? 2 : 3);
                        int nc = s.codes[j] + (nd - od) * POW3[pos];
                        if (nd != od && is_valid_code(nc) && !used.count(nc)) s.codes[j] = nc;
                    } else if (mv < 50) { // Z step
                        int j = rng() % n;
                        int dz = (int)(rng() % 17) - 8;
                        int nz = max(0, min(127, s.Z[j] + dz));
                        if (!bad_char(nz)) s.Z[j] = nz;
                    } else if (mv < 70) { // order swap
                        int a = rng() % n, b = rng() % n;
                        swap(s.codes[a], s.codes[b]); swap(s.Z[a], s.Z[b]);
                    } else if (mv < 82 && !top_pool.empty()) { // swap feature with top_pool
                        int j = rng() % n, nc = top_pool[rng() % top_pool.size()];
                        if (!used.count(nc)) { s.codes[j] = nc; s.Z[j] = valid_Z[rng() % valid_Z.size()]; }
                    } else if (mv < 90) { // add or drop
                        if ((rng() & 1) && n > 20) {
                            int j = rng() % n; s.codes.erase(s.codes.begin() + j); s.Z.erase(s.Z.begin() + j);
                        } else if (!top_pool.empty() && n < 40) {
                            int nc = top_pool[rng() % top_pool.size()];
                            if (!used.count(nc)) {
                                int pos = rng() % (n + 1);
                                s.codes.insert(s.codes.begin() + pos, nc);
                                s.Z.insert(s.Z.begin() + pos, screen_Z[rng() % screen_Z.size()]);
                            }
                        }
                    } else { // lr or w0d tweak
                        if (rng() & 1) s.lr = max(25.0, min(100.0, s.lr + (int)(rng() % 7) - 3));
                        else s.w0d = max(120.0, min(500.0, s.w0d + ((int)(rng() % 7) - 3) * 10));
                    }
                }
            }
            // Ensure columns built
            vector<double> objs(10, 1e18);
            run_par(10, [&](int k) {
                vector<int> miss;
                for (int c : cands[k].codes) if (!cache.count(c)) miss.push_back(c);
                vector<Col> tmp_cols; tmp_cols.reserve(miss.size());
                unordered_map<int, const Col*> loc;
                for (int c : miss) { tmp_cols.push_back(build_col(c)); loc[c] = &tmp_cols.back(); }
                vector<const Col*> cptr; cptr.reserve(cands[k].codes.size());
                for (int c : cands[k].codes) {
                    auto it2 = cache.find(c);
                    cptr.push_back(it2 != cache.end() ? &it2->second : loc[c]);
                }
                double d = eval_state(cptr, cands[k].Z, cands[k].lr, cands[k].w0d);
                objs[k] = d + cands[k].tp_bytes();
            });
            int bk = (int)(min_element(objs.begin(), objs.end()) - objs.begin());
            double bo = objs[bk];
            if (bo < sa_obj || uniform_real_distribution<double>(0, 1)(rng) < exp((sa_obj - bo) / temp)) {
                cur_st = cands[bk]; sa_obj = bo;
                for (int c : cur_st.codes) get_col(c);
                if (bo < best_obj - 0.005) {
                    best_st = cur_st; best_obj = bo; best_data = bo - best_st.tp_bytes();
                    cout << "  [SA " << it << " T=" << setprecision(3) << temp << "] NEW BEST obj=" << best_obj
                         << " data=" << best_data << " tp=" << best_st.tp_bytes() << " n=" << best_st.codes.size()
                         << " lr=" << best_st.lr << " w0d=" << best_st.w0d << endl;
                    save_state(out_path, best_st, best_data);
                }
            }
            if ((it + 1) % 50 == 0) {
                cout << "  [SA progress " << (it + 1) << "/" << sa_iters << "] cur=" << sa_obj << " best=" << best_obj << endl;
                if (cache.size() > 400) cache.clear();
            }
        }
        st = best_st; cur_obj = best_obj; cur_data = best_data;
    }

    cout << "\nFINAL obj=" << fixed << setprecision(3) << cur_obj << " data=" << cur_data
         << " tp=" << st.tp_bytes() << " n=" << st.codes.size() << " lr=" << st.lr << " w0d=" << st.w0d << endl;
    return 0;
}
