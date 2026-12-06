// shared simulator pieces for opt27 experiments
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <map>
#include <unordered_map>
#include <unordered_set>
#include <functional>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <array>
#include <set>
using namespace std;

vector<string> WORDS;
unordered_set<string> WSET, PSET;
static void load_words(const string& path = "/Users/senokay/Works/git/golfhorse/ten-hundred/ten-hundred.txt") {
    ifstream fin(path); string w;
    while (fin >> w) { WORDS.push_back(w); WSET.insert(w); for (size_t i = 0; i <= w.size(); i++) PSET.insert(w.substr(0, i)); }
}
struct Dec { int b, D, l; string s, u; };
// DFS exactly as the template: l=0 is E, l>0 letter ord[l-1]; M key ~l>>3 after a yes.
// uc(l) gives the class char appended to u for child letter index l (1..26). u0 initial u string.
static vector<Dec> gen(const string& ord, function<char(int)> uc, const string& u0) {
    vector<Dec> d; d.reserve(22000);
    function<void(const string&, const string&)> dfs = [&](const string& s, const string& u) {
        for (int l = 0; l <= 26; l++) {
            int bl = l == 0 ? WSET.count(s) > 0 : PSET.count(s + ord[l - 1]) > 0;
            d.push_back({bl, l, l, s, u});
            if (!bl) continue;
            if (l > 0) dfs(s + ord[l - 1], u + uc(l));
            int hm = 0; for (int k = l; k < 26; k++) if (PSET.count(s + ord[k])) { hm = 1; break; }
            d.push_back({hm, (~l) >> 3, l, s, u});
            if (!hm) break;
        }
    };
    dfs("", u0);
    return d;
}
static inline string sl(const string& v, int j) { return (int)v.size() <= j ? v : v.substr(v.size() - j); }

struct DS { int nk = 0; vector<vector<pair<int,double>>> rows; vector<double> bias; vector<int> bits; vector<string> names; };
static double rl(int b, double z) { // z = log-odds of b=0 ... we use P(b=1)=1/(1+e^z)
    // cost of bit b given z: b=1: log(1+e^z); b=0: log(1+e^-z)
    double v = b ? z : -z; return v > 0 ? v + log1p(exp(-v)) : log1p(exp(v));
}
static double loss(const DS& ds, const vector<double>& w) {
    double n = 0; for (size_t i = 0; i < ds.rows.size(); i++) { double z = ds.bias[i]; for (auto& kv : ds.rows[i]) z += w[kv.first] * kv.second; n += rl(ds.bits[i], z); }
    return n / log(142.0);
}
static bool spd(int n, vector<double>& A, vector<double>& b, vector<double>& x) {
    vector<double> L(n * n, 0.0);
    for (int i = 0; i < n; i++) for (int j = 0; j <= i; j++) { double s = A[i*n+j]; for (int k = 0; k < j; k++) s -= L[i*n+k]*L[j*n+k];
        if (i == j) { if (s <= 1e-12) return false; L[i*n+j] = sqrt(s); } else L[i*n+j] = s / L[j*n+j]; }
    vector<double> y(n); for (int i = 0; i < n; i++) { double s = b[i]; for (int k = 0; k < i; k++) s -= L[i*n+k]*y[k]; y[i] = s / L[i*n+i]; }
    x.assign(n, 0); for (int i = n-1; i >= 0; i--) { double s = y[i]; for (int k = i+1; k < n; k++) s -= L[k*n+i]*x[k]; x[i] = s / L[i*n+i]; }
    return true;
}
static vector<double> fit(const DS& ds, int iters = 12, vector<double> w0 = {}) {
    int W = ds.nk; vector<double> w = w0.size() == (size_t)W ? w0 : vector<double>(W, 0.1);
    for (int it = 0; it < iters; it++) {
        vector<double> g(W, 0), H(W*W, 0); for (int i = 0; i < W; i++) H[i*W+i] = 1e-3;
        for (size_t r = 0; r < ds.rows.size(); r++) {
            double z = ds.bias[r]; for (auto& kv : ds.rows[r]) z += w[kv.first]*kv.second;
            double p1 = 1/(1+exp(max(-30.0,min(30.0,z)))); // P(b=1)
            double e = ds.bits[r] ? (1-p1) : -p1; // d loss/dz = ... sign: loss b=1 = log(1+e^z) -> d/dz = 1-p1
            double pq = p1*(1-p1);
            auto& row = ds.rows[r];
            for (auto& a : row) { g[a.first] += e*a.second; for (auto& b : row) H[a.first*W+b.first] += pq*a.second*b.second; }
        }
        vector<double> st; if (!spd(W, H, g, st)) break;
        for (int i = 0; i < W; i++) w[i] -= max(-.5, min(.5, st[i]));
    }
    return w;
}
// quantize to levels with coordinate descent; returns cost; q out
static double quant(const DS& ds, const vector<double>& wc, const vector<double>& lv, vector<int>* qout = nullptr) {
    int W = ds.nk, N = ds.rows.size(), L = lv.size(); vector<int> q(W);
    for (int i = 0; i < W; i++) { int b = 0; for (int k = 1; k < L; k++) if (fabs(lv[k]-wc[i]) < fabs(lv[b]-wc[i])) b = k; q[i] = b; }
    vector<double> z(N); vector<vector<pair<int,double>>> wr(W);
    for (int r = 0; r < N; r++) { z[r] = ds.bias[r]; for (auto& kv : ds.rows[r]) { z[r] += lv[q[kv.first]]*kv.second; wr[kv.first].push_back({r, kv.second}); } }
    for (int pass = 0; pass < 20; pass++) { bool ch = false;
        for (int wi = 0; wi < W; wi++) { int bk = q[wi]; double bd = 0;
            for (int k = 0; k < L; k++) { if (k == q[wi]) continue; double dw = lv[k]-lv[q[wi]], df = 0;
                for (auto& rx : wr[wi]) df += rl(ds.bits[rx.first], z[rx.first]+dw*rx.second) - rl(ds.bits[rx.first], z[rx.first]);
                if (df < bd - 1e-12) { bd = df; bk = k; } }
            if (bk != q[wi]) { double dw = lv[bk]-lv[q[wi]]; for (auto& rx : wr[wi]) z[rx.first] += dw*rx.second; q[wi] = bk; ch = true; } }
        if (!ch) break; }
    double n = 0; for (int r = 0; r < N; r++) n += rl(ds.bits[r], z[r]);
    if (qout) *qout = q;
    return n / log(142.0);
}
static vector<double> lev8(double hi = .6, double step = 1/7.0, int n = 8) { vector<double> v; for (int m = 0; m < n; m++) v.push_back(hi - m*step); return v; }
static double side(int nk, int nl = 8) { return nk * log((double)nl) / log(142.0); }
