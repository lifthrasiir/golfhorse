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

struct Dec {
    string s;
    uint8_t el_ex[8], el_vc[8];
    uint8_t depth, k0, k, ci, b;
    int q;
    int prev_b;
};

static vector<string> words;
static unordered_set<string> pre[6];
static int yidx[128];

vector<Dec> build_decisions(const string& Y_root, const string& Y_mid, const string& Y_leaf, function<int(int)> cls_fn, int pad_cls = -999) {
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y_mid[i]] = i;
    vector<Dec> D; D.reserve(310000);
    int prev_b = 0;

    function<void(string)> rec = [&](string s) {
        int k = 0, q = -1, d = (int)s.size();
        const string& Ycur = (d == 0) ? Y_root : (d == 4 ? Y_leaf : Y_mid);
        for (int ci = 0; ci < 26; ci++) {
            char c = Ycur[ci];
            string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            Dec dec;
            dec.s = s; dec.depth = d; dec.k0 = (k == 0); dec.k = k; dec.ci = yidx[(unsigned char)c]; dec.b = b;
            dec.q = q; dec.prev_b = prev_b;
            dec.el_ex[0] = yidx[(unsigned char)c];
            dec.el_vc[0] = cls_fn((unsigned char)c);
            for (int p = 0; p < 4; p++) {
                int sp_idx = p - (4 - d);
                if (sp_idx < 0) {
                    dec.el_ex[1+p] = 26;
                    dec.el_vc[1+p] = (pad_cls == -999) ? cls_fn(' ') : pad_cls;
                } else {
                    int ch = (unsigned char)s[sp_idx];
                    dec.el_ex[1+p] = yidx[ch];
                    dec.el_vc[1+p] = cls_fn(ch);
                }
            }
            dec.el_ex[5] = (q < 0 ? 26 : yidx[q]);
            dec.el_vc[5] = (q < 0 ? ((pad_cls == -999) ? cls_fn(' ') : pad_cls) : cls_fn(q));
            dec.el_ex[6] = d;
            dec.el_vc[6] = (d < 4) ? ((pad_cls == -999) ? cls_fn(' ') : pad_cls) : cls_fn('q');
            dec.el_ex[7] = k;
            dec.el_vc[7] = (pad_cls == -999) ? cls_fn(' ') : pad_cls;
            D.push_back(dec);
            prev_b = b;
            if (b) {
                if (d < 4) rec(sc);
                k++; q = c;
            }
        }
    };
    rec("");
    return D;
}

struct Col { vector<int> id; int n = 0; };

Col build_col(const vector<Dec>& D, int code) {
    int dig[8], tmp = code;
    for (int i = 0; i < 8; i++) { dig[i] = tmp % 3; tmp /= 3; }
    Col col; col.id.resize(D.size());
    unordered_map<uint64_t, int> mp;
    mp.reserve(8192);
    for (size_t i = 0; i < D.size(); i++) {
        uint64_t h = 0;
        for (int e = 0; e < 8; e++) {
            uint64_t v = (dig[e] == 0) ? 0 : (dig[e] == 1 ? (D[i].el_ex[e] + 1) : (D[i].el_vc[e] + 1));
            h = h * 41 + v;
        }
        auto it = mp.find(h);
        int id = (it == mp.end()) ? (mp[h] = (int)mp.size()) : it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size();
    return col;
}

struct EvalOpts {
    double lr = 62.0;
    double w0d = 252.0;
    double eps = -0.1;
    int sel_mode = 0; // 0: d*2+k0, 1: d*4+k0*2+Vc, 2: d*4+k0*2+(c=='s'), 3: d*4+k0*2+(k>1), 4: d*4+k0*2+Vq, 5: d*4+k0*2+Vp3, 6: d*4+k0*2+prev_b, 7: d*6+min(k,2)*2+Vc, 8: d*4+k0*2+seen_hi, 9: d*4+k0*2+(ci<10)
    int lr_mode = 0; // 0: const, 1: lr*(1+j/30), 2: lr*(1+(29-j)/30), 3: lr*log(y) exact, 4: asym err, 5: w decay
    double lr_param = 0.0;
    int cnt_mode = 0; // 0: exact, 1: pow(n0, a), 2: pow(n1, a), 3: cap n, 4: log ratio, 5: add bias w
    double cnt_param = 1.0;
};

double eval_model(const vector<Dec>& D, const vector<Col>& cols, const vector<int>& Z, const EvalOpts& opt = {}) {
    int n = (int)cols.size();
    vector<vector<double>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j].n, 0.0);
    vector<double> I(n), A1(n), W0(n);
    for (int j = 0; j < n; j++) {
        I[j] = pow(2.0, 1.0 - (Z[j] % 8));
        A1[j] = pow(0.9, Z[j]) * 225.0;
        W0[j] = j / opt.w0d;
    }
    int max_sk = 64;
    vector<array<double, 64>> wts(max_sk);
    vector<bool> init(max_sk, false);
    vector<double> bias(max_sk, 0.0);
    double lg[64]; int ix[64];
    double bits = 0.0;

    for (size_t i = 0; i < D.size(); i++) {
        const auto& d = D[i];
        int sk = d.depth * 2 + d.k0;
        if (opt.sel_mode == 1) sk = (d.depth * 2 + d.k0) * 2 + (d.ci < 6);
        else if (opt.sel_mode == 2) sk = (d.depth * 2 + d.k0) * 2 + (Y_STR[d.ci] == 's');
        else if (opt.sel_mode == 3) sk = d.depth * 3 + min((int)d.k, 2);
        else if (opt.sel_mode == 4) sk = (d.depth * 2 + d.k0) * 2 + (d.q >= 0 && yidx[d.q] < 6);
        else if (opt.sel_mode == 5) sk = (d.depth * 2 + d.k0) * 2 + (d.depth > 0 && yidx[(unsigned char)d.s.back()] < 6);
        else if (opt.sel_mode == 6) sk = (d.depth * 2 + d.k0) * 2 + d.prev_b;
        else if (opt.sel_mode == 7) sk = (d.depth * 3 + min((int)d.k, 2)) * 2 + (d.ci < 6);
        else if (opt.sel_mode == 8) {
            int seen = 0;
            for (int j = 0; j < n; j++) if (cnt[j][cols[j].id[i]] + cnt[j][cols[j].id[i]+1] > 0) seen++;
            sk = (d.depth * 2 + d.k0) * 2 + (seen >= 24);
        } else if (opt.sel_mode == 9) sk = (d.depth * 2 + d.k0) * 2 + (d.ci < 10);
        else if (opt.sel_mode == 10) {
            // seen bucket 3-way
            int seen = 0;
            for (int j = 0; j < n; j++) if (cnt[j][cols[j].id[i]] + cnt[j][cols[j].id[i]+1] > 0) seen++;
            int sb = seen < 20 ? 0 : (seen < 26 ? 1 : 2);
            sk = (d.depth * 2 + d.k0) * 3 + sb;
        }

        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
        double t = (opt.cnt_mode == 5) ? exp(bias[sk]) : 1.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j].id[i]; ix[j] = k;
            double n0 = cnt[j][k], n1 = cnt[j][k + 1];
            if (opt.cnt_mode == 1) n0 = pow(n0, opt.cnt_param);
            else if (opt.cnt_mode == 2) n1 = pow(n1, opt.cnt_param);
            else if (opt.cnt_mode == 3) { n0 = min(n0, opt.cnt_param); n1 = min(n1, opt.cnt_param); }
            double y = (n0 * I[j] + 0.2) / (n1 + A1[j]);
            if (opt.lr_mode == 3) lg[j] = log(y);
            else lg[j] = 1.0 - pow(y, opt.eps);
            t *= pow(y, wts[sk][j]);
        }
        double p = 1.0 / (1.0 + t);
        int b = d.b;
        bits -= log2(b ? p : 1.0 - p);
        double err = b - p;
        if (opt.lr_mode == 4) err *= (b ? opt.lr_param : 1.0);
        double er = err / opt.lr;
        if (opt.cnt_mode == 5) bias[sk] -= er * 0.1;
        for (int j = 0; j < n; j++) {
            double step = er * lg[j];
            if (opt.lr_mode == 1) step /= (1.0 + opt.lr_param * j / 30.0);
            else if (opt.lr_mode == 2) step /= (1.0 + opt.lr_param * (29 - j) / 30.0);
            wts[sk][j] -= step;
            if (opt.lr_mode == 5) wts[sk][j] *= opt.lr_param;
            cnt[j][ix[j] + b] += 1.0;
        }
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

    auto vc_base = [&](int ch) -> int { return yidx[ch] >= 0 ? (yidx[ch] < 6) : 1; };
    auto D_base = build_decisions(Y_STR, Y_STR, Y_STR, vc_base);
    vector<Col> base_cols;
    for (int code : BASE_CODES) base_cols.push_back(build_col(D_base, code));
    double base = eval_model(D_base, base_cols, BASE_Z);
    cout << "Baseline: " << fixed << setprecision(2) << base << " B\n\n";

    cout << "=== A. MIXER WEIGHT-SET SELECTORS (sel_mode) ===\n";
    const char* SEL_NAME[] = {
        "base(d,!k)", "d,!k,V(c)", "d,!k,c=='s'", "d,min(k,2)",
        "d,!k,V(q)", "d,!k,V(p3)", "d,!k,prev_b", "d,min(k,2),V(c)",
        "d,!k,seen>=24", "d,!k,ci<10", "d,!k,seen3"
    };
    for (int sm = 1; sm <= 10; sm++) {
        double best = 1e9, blr = 62;
        for (double lr : {30.0, 45.0, 62.0, 85.0}) {
            EvalOpts o; o.sel_mode = sm; o.lr = lr;
            double v = eval_model(D_base, base_cols, BASE_Z, o);
            if (v < best) { best = v; blr = lr; }
        }
        cout << "  " << setw(22) << left << SEL_NAME[sm] << " -> " << best << " (delta " << showpos << (best - base) << noshowpos << " B, lr=" << blr << ")\n";
    }

    cout << "\n=== B. GRADIENT EXPONENT eps & UPDATE VARIANTS ===\n";
    for (double eps : {-0.03, -0.05, -0.08, -0.1, -0.15, -0.2, -0.25, -0.3, -0.4, -0.5}) {
        double best = 1e9, blr = 62;
        for (double mult : {0.5, 0.8, 1.0, 1.3, 1.8, 2.5, 3.5}) {
            EvalOpts o; o.eps = eps; o.lr = 62.0 * (-eps / 0.1) * mult;
            double v = eval_model(D_base, base_cols, BASE_Z, o);
            if (v < best) { best = v; blr = o.lr; }
        }
        cout << "  eps=" << setw(6) << eps << " -> " << best << " (delta " << showpos << (best - base) << noshowpos << " B, lr=" << blr << ")\n";
    }
    for (double lp : {0.5, 1.0, 2.0, -0.5}) {
        EvalOpts o; o.lr_mode = 1; o.lr_param = lp; o.lr = 62.0 / (1.0 + lp * 0.5);
        double v = eval_model(D_base, base_cols, BASE_Z, o);
        cout << "  per-j lr (1+" << lp << "*j/30) -> " << v << " (delta " << showpos << (v - base) << noshowpos << " B)\n";
    }
    for (double ap : {0.7, 0.85, 1.0, 1.15, 1.3, 1.5}) {
        EvalOpts o; o.lr_mode = 4; o.lr_param = ap; o.lr = 62.0;
        double v = eval_model(D_base, base_cols, BASE_Z, o);
        cout << "  asym_err b=1 *" << ap << " -> " << v << " (delta " << showpos << (v - base) << noshowpos << " B)\n";
    }
    {
        EvalOpts o; o.cnt_mode = 5; o.lr = 62.0;
        double v = eval_model(D_base, base_cols, BASE_Z, o);
        cout << "  bias term per E -> " << v << " (delta " << showpos << (v - base) << noshowpos << " B)\n";
    }

    cout << "\n=== C. SEPARATE ROOT / LEAF LETTER ORDER Y ===\n";
    string Y_rev = Y_STR; reverse(Y_rev.begin(), Y_rev.end());
    string Y_freq_root = "scbptamdgrflwhknveoiuyjzxq"; // most frequent initial letters first
    string Y_freq_root_rev = Y_freq_root; reverse(Y_freq_root_rev.begin(), Y_freq_root_rev.end());
    string Y_freq_leaf = "seydtarnoilkhmcgpbfwuvzxjq"; // most frequent final letters first
    string Y_s_last = "uioeaywfhdrntbclmpgkjzvxqs"; // s at the very end of depth 4!
    string Y_s_first = "suioeaywfhdrntbclmpgkjzvxq"; // s first at depth 4!

    auto test_orders = [&](const string& name, const string& Yr, const string& Ym, const string& Yl) {
        auto D2 = build_decisions(Yr, Ym, Yl, vc_base);
        vector<Col> c2;
        for (int code : BASE_CODES) c2.push_back(build_col(D2, code));
        double v = eval_model(D2, c2, BASE_Z);
        cout << "  " << setw(28) << left << name << " -> " << v << " (delta " << showpos << (v - base) << noshowpos << " B)\n";
    };
    test_orders("root=rev(Y)", Y_rev, Y_STR, Y_STR);
    test_orders("root=freq_init", Y_freq_root, Y_STR, Y_STR);
    test_orders("root=rev(freq_init)", Y_freq_root_rev, Y_STR, Y_STR);
    test_orders("leaf=rev(Y)", Y_STR, Y_STR, Y_rev);
    test_orders("leaf=freq_final", Y_STR, Y_STR, Y_freq_leaf);
    test_orders("leaf=s_last", Y_STR, Y_STR, Y_s_last);
    test_orders("leaf=s_first", Y_STR, Y_STR, Y_s_first);

    cout << "\n=== D. MULTI-CLASS DIGIT 2 (ZERO EXTRA T BYTES!) ===\n";
    auto test_cls = [&](const string& name, function<int(int)> fn, int pad_cls = -999) {
        auto D2 = build_decisions(Y_STR, Y_STR, Y_STR, fn, pad_cls);
        vector<Col> c2;
        for (int code : BASE_CODES) c2.push_back(build_col(D2, code));
        double v = eval_model(D2, c2, BASE_Z);
        cout << "  " << setw(32) << left << name << " -> " << v << " (delta " << showpos << (v - base) << noshowpos << " B)\n";
    };
    test_cls("pad_distinct (V=1,C=0,pad=2)", [&](int ch){ return yidx[ch] < 0 ? 2 : (yidx[ch] < 6); }, 2);
    test_cls("Y.search(x)>>3 (4cls+pad)", [&](int ch){ int idx = yidx[ch]; return idx < 0 ? 4 : (idx >> 3); }, 4);
    test_cls("(Y.search(x)+2)>>3 (6+8+8+4)", [&](int ch){ int idx = yidx[ch]; return idx < 0 ? 0 : ((idx + 2) >> 3); }, 0);
    test_cls("Y.search(x)/6|0 (5cls+pad)", [&](int ch){ int idx = yidx[ch]; return idx < 0 ? 5 : (idx / 6); }, 5);
    test_cls("Y.search(x)/9|0 (3cls+pad)", [&](int ch){ int idx = yidx[ch]; return idx < 0 ? 3 : (idx / 9); }, 3);
    test_cls("Y.search(x)%3 (3cls)", [&](int ch){ int idx = yidx[ch]; return idx < 0 ? 3 : (idx % 3); }, 3);
    test_cls("phonetic_3 (V / lrnmw / rest)", [&](int ch){
        if (yidx[ch] < 0) return 0;
        if (yidx[ch] < 6) return 0;
        if (string("lrnmw").find((char)ch) != string::npos) return 1;
        return 2;
    }, 0);
    test_cls("phonetic_3_sep_pad", [&](int ch){
        if (yidx[ch] < 0) return 3;
        if (yidx[ch] < 6) return 0;
        if (string("lrnmw").find((char)ch) != string::npos) return 1;
        return 2;
    }, 3);
    test_cls("phonetic_4 (V/son/cor/rest)", [&](int ch){
        if (yidx[ch] < 0) return 0;
        if (yidx[ch] < 6) return 0;
        if (string("lrnmw").find((char)ch) != string::npos) return 1;
        if (string("stdcz").find((char)ch) != string::npos) return 2;
        return 3;
    }, 0);
    test_cls("phonetic_4_v2 (V/s/lrntd/rest)", [&](int ch){
        if (yidx[ch] < 0) return 0;
        if (yidx[ch] < 6) return 0;
        if (ch == 's') return 1;
        if (string("lrntd").find((char)ch) != string::npos) return 2;
        return 3;
    }, 0);
    test_cls("phonetic_3_s (V / s / rest)", [&](int ch){
        if (yidx[ch] < 0) return 0;
        if (yidx[ch] < 6) return 0;
        if (ch == 's') return 1;
        return 2;
    }, 0);
    test_cls("phonetic_3_er (aeio / y / C)", [&](int ch){
        if (yidx[ch] < 0) return 0;
        if (string("aeiou").find((char)ch) != string::npos) return 0;
        if (ch == 'y') return 1;
        return 2;
    }, 0);
    test_cls("phonetic_3_freq (V/highC/lowC)", [&](int ch){
        int idx = yidx[ch];
        if (idx < 0) return 0;
        if (idx < 6) return 0;
        if (idx < 16) return 1;
        return 2;
    }, 0);

    return 0;
}
