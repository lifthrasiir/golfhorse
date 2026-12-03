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

static const int POW3[9] = {1, 3, 9, 27, 81, 243, 729, 2187, 6561};
static vector<string> words;
static unordered_set<string> pre[6];

static const int MAX_CNT = 32768;
static double LOG_NUM[11][MAX_CNT], LOG_DEN[128][MAX_CNT];
static double POW_NUM[11][MAX_CNT], POW_DEN[128][MAX_CNT];
static double I_VAL[11], A1_VAL[128];
static const double INV_LOG2_144 = 1.0 / log2(144.0);
static const double INV_LN2 = 1.0 / log(2.0);

void init_tables(int imod = 11, double ibase = 1.0, double a1c = 227.0) {
    for (int m = 0; m < imod; m++) {
        I_VAL[m] = pow(2.0, ibase - m);
        for (int n = 0; n < MAX_CNT; n++) {
            double v = n * I_VAL[m] + 0.2;
            LOG_NUM[m][n] = log(v);
            POW_NUM[m][n] = pow(v, -0.1);
        }
    }
    for (int z = 0; z < 128; z++) {
        A1_VAL[z] = pow(0.9, z) * a1c;
        for (int n = 0; n < MAX_CNT; n++) {
            double v = n + A1_VAL[z];
            LOG_DEN[z][n] = log(v);
            POW_DEN[z][n] = pow(v, 0.1);
        }
    }
}

struct Dec { uint8_t el_ex[8], el_vc[8], depth, k0, ci, b; };

double eval_Y(const string& Y, const vector<int>& codes, const vector<int>& Z, double lr, double w0d, int imod = 11) {
    int yidx[128]; memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y[i]] = i;
    // Check 'q' is >= 6
    if (yidx['q'] < 6) return 1e18;

    vector<Dec> D; D.reserve(310000);
    function<void(string)> rec = [&](string s) {
        int k = 0, q = -1, d = (int)s.size();
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci]; string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            Dec dec; dec.depth = d; dec.k0 = (k == 0); dec.ci = ci; dec.b = b;
            dec.el_ex[0] = (q < 0 ? 26 : yidx[q]);
            dec.el_vc[0] = (q < 0 ? 1 : (yidx[q] < 6 ? 1 : 0));
            dec.el_ex[1] = k; dec.el_vc[1] = 1;
            dec.el_ex[2] = d; dec.el_vc[2] = (d < 4 ? 1 : 0);
            for (int p = 0; p < 4; p++) {
                int sp_idx = p - (4 - d);
                if (sp_idx < 0) { dec.el_ex[3+p] = 26; dec.el_vc[3+p] = 1; }
                else { int ch = (unsigned char)s[sp_idx]; dec.el_ex[3+p] = yidx[ch]; dec.el_vc[3+p] = (yidx[ch] < 6 ? 1 : 0); }
            }
            dec.el_ex[7] = ci; dec.el_vc[7] = (ci < 6 ? 1 : 0);
            D.push_back(dec);
            if (b) { if (d < 4) rec(sc); k++; q = c; }
        }
    };
    rec("");
    int N = (int)D.size(), n = (int)codes.size();
    vector<vector<int>> col_id(n, vector<int>(N));
    vector<int> col_n(n);
    for (int j = 0; j < n; j++) {
        int dig[8], tmp = codes[j];
        for (int i = 0; i < 8; i++) { dig[i] = tmp % 3; tmp /= 3; }
        uint32_t cap = 16384;
        int ex_cnt = 0; for (int i = 0; i < 8; i++) if (dig[i] == 0) ex_cnt++;
        if (ex_cnt >= 4) cap = 131072; else if (ex_cnt == 3) cap = 65536; else if (ex_cnt <= 1) cap = 2048;
        vector<uint64_t> keys(cap, UINT64_MAX);
        vector<int> vals(cap);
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
        for (int i = 0; i < N; i++) {
            const auto& d = D[i]; uint64_t k = 0;
            for (int m = 0; m < 8; m++) {
                uint64_t v = (dig[m] == 0) ? d.el_ex[m] : (dig[m] == 1 ? d.el_vc[m] : 0);
                k = (k << 5) | v;
            }
            if (sz * 2 >= (int)cap) grow();
            uint32_t p = (uint32_t)((k * 11400714819323198485ULL) >> shift);
            while (keys[p] != UINT64_MAX && keys[p] != k) p = (p + 1) & mask;
            if (keys[p] == UINT64_MAX) { keys[p] = k; vals[p] = sz * 2; col_id[j][i] = sz * 2; sz++; }
            else col_id[j][i] = vals[p];
        }
        col_n[j] = sz;
    }

    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * col_n[j], 0);
    int zm[64]; double w0[64];
    for (int j = 0; j < n; j++) { zm[j] = Z[j] % imod; w0[j] = j / w0d; }
    double wts[10][64]; bool init[10] = {};
    double lg[64]; int ix[64];
    double inv_lr = 1.0 / lr, nats = 0.0;
    for (int i = 0; i < N; i++) {
        const auto& d = D[i]; int sk = d.depth * 2 + d.k0;
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = w0[j]; }
        double* w = wts[sk]; double logt = 0.0;
        for (int j = 0; j < n; j++) {
            int k = col_id[j][i]; ix[j] = k;
            int n0 = cnt[j][k], n1 = cnt[j][k + 1];
            int zj = Z[j], zmj = zm[j];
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

int main(int argc, char** argv) {
    string st_path = argc > 1 ? argv[1] : "wordle/exp/i/st_m0.json";
    int imod = argc > 2 ? atoi(argv[2]) : 11;
    init_tables(imod);
    ifstream f("wordle/wordle.txt"); string w;
    while (f >> w) { words.push_back(w); for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l)); }
    ifstream sf(st_path); string js((istreambuf_iterator<char>(sf)), istreambuf_iterator<char>());
    auto codes = parse_arr(js, "codes");
    auto Z = parse_arr(js, "Z");
    string Y = parse_str(js, "Y");
    double lr = parse_num(js, "lr"), w0d = parse_num(js, "w0d");

    double cur = eval_Y(Y, codes, Z, lr, w0d, imod);
    cout << "START Y=" << Y << " data=" << fixed << setprecision(3) << cur << endl;

    for (int step = 0; step < 30; step++) {
        vector<string> cands;
        unordered_set<string> seen; seen.insert(Y);
        // All swaps (including across vowel boundary if 'q' stays >= 6)
        for (int a = 0; a < 26; a++) {
            for (int b = a + 1; b < 26; b++) {
                string y2 = Y; swap(y2[a], y2[b]);
                if (y2.find('q') >= 6 && seen.insert(y2).second) cands.push_back(y2);
            }
        }
        // All moves within [0..5] and within [6..25]
        for (int a = 6; a < 26; a++) {
            for (int b = 6; b < 26; b++) {
                if (a == b) continue;
                string y2 = Y; char ch = y2[a]; y2.erase(a, 1); y2.insert(b, 1, ch);
                if (seen.insert(y2).second) cands.push_back(y2);
            }
        }
        vector<double> sc(cands.size(), 1e18);
        atomic<int> nxt(0); vector<thread> ts;
        for (int t = 0; t < 10; t++) ts.emplace_back([&]{
            while (true) {
                int i = nxt.fetch_add(1); if (i >= (int)cands.size()) break;
                sc[i] = eval_Y(cands[i], codes, Z, lr, w0d, imod);
            }
        });
        for (auto& t : ts) t.join();
        int bi = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
        if (sc[bi] < cur - 0.05) {
            cout << "  step " << step << " " << cur << " -> " << sc[bi] << " Y=" << cands[bi] << endl;
            cur = sc[bi]; Y = cands[bi];
        } else {
            cout << "Converged at step " << step << " data=" << cur << " Y=" << Y << endl;
            break;
        }
    }
    return 0;
}
