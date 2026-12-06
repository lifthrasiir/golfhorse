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
using namespace std;

// Fast R=i=1 steering + exact holed-3-byte encoder for (F[j]**.02-1)/(lr+j)
static inline bool bad_char(int c) { return c == 10 || c == 13 || c == 34 || c == 92; }
static inline int utf8_len(int c) { return c < 128 ? 1 : (c < 2048 ? 2 : 3); }
static const double LO = 63.0 / 144.0 + 58.0 / (144.0 * 144.0);
static const double HI = LO + 1.0 / (144.0 * 144.0);
static const double MID = 0.5 * (LO + HI);
static const int NTHREADS = 3;

struct Dec { uint8_t el_ex[9], el_vc[9], depth, k0, ci, b; };
static vector<string> words;
static unordered_set<string> pre[6];
static int yidx[128];
static vector<Dec> D;
static double EPS = 0.02;
static int N_DEC = 0;

static const int MAX_CNT = 16384;
static double LOG_NUM[8][MAX_CNT], POW_NUM[8][MAX_CNT];
static double LOG_DEN[128][MAX_CNT], POW_DEN[128][MAX_CNT];
static double I_VAL[8], A1_VAL[128];
static const double INV_LOG2_144 = 1.0 / log2(144.0);
static const double INV_LN2 = 1.0 / log(2.0);

void init_tables(double a1c = 225.0) {
    for (int m = 0; m < 8; m++) {
        I_VAL[m] = pow(2.0, 1.0 - m);
        for (int n = 0; n < MAX_CNT; n++) {
            double v = n * I_VAL[m] + 0.2;
            LOG_NUM[m][n] = log(v); POW_NUM[m][n] = pow(v, EPS);
        }
    }
    for (int z = 0; z < 128; z++) {
        A1_VAL[z] = pow(0.9, z) * a1c;
        for (int n = 0; n < MAX_CNT; n++) {
            double v = n + A1_VAL[z];
            LOG_DEN[z][n] = log(v); POW_DEN[z][n] = pow(v, -EPS);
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
            dec.el_ex[6] = (d == 4) ? (4 + ci) : d;
            dec.el_vc[6] = (d == 4) ? (ci < 6) : 1;
            dec.el_ex[7] = k; dec.el_vc[7] = 1;
            int dbl = 0; for (int u = 0; u + 1 < (int)sc.size(); u++) if (sc[u] == sc[u+1]) dbl = 1;
            dec.el_ex[8] = dbl; dec.el_vc[8] = 1;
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
    unordered_map<uint64_t, int> mp; mp.reserve(16384);
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; uint64_t k = 0;
        for (int j = 0; j < 9; j++) {
            uint64_t v = (dig[j] == 1) ? d.el_ex[j] : (dig[j] == 2 ? d.el_vc[j] : 0);
            k = (k << 5) | v;
        }
        auto it = mp.find(k);
        int id = (it == mp.end()) ? (mp[k] = (int)mp.size()) : it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size(); return col;
}

double eval_fast(const vector<const Col*>& cols, const vector<int>& Z, double lr, double w0d) {
    int n = (int)cols.size();
    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j]->n, 0);
    int zm[64]; double w0[64], inv_lr[64];
    for (int j = 0; j < n; j++) { zm[j] = Z[j] % 8; w0[j] = j / w0d; inv_lr[j] = 1.0 / (lr + j); }
    double wts[10][64]; bool init[10] = {};
    double lg[64]; int ix[64];
    double nats = 0.0;
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; int sk = d.depth * 2 + d.k0;
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = w0[j]; }
        double* w = wts[sk]; double logt = 0.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j]->id[i]; ix[j] = k;
            int n0 = cnt[j][k], n1 = cnt[j][k + 1], zj = Z[j], zmj = zm[j];
            double ly, pn, pd;
            if (n0 < MAX_CNT) { ly = LOG_NUM[zmj][n0]; pn = POW_NUM[zmj][n0]; }
            else { double v = n0 * I_VAL[zmj] + 0.2; ly = log(v); pn = pow(v, EPS); }
            if (n1 < MAX_CNT) { ly -= LOG_DEN[zj][n1]; pd = POW_DEN[zj][n1]; }
            else { double v = n1 + A1_VAL[zj]; ly -= log(v); pd = pow(v, -EPS); }
            lg[j] = pn * pd - 1.0;
            logt += w[j] * ly;
        }
        double p = 1.0 / (1.0 + exp(logt));
        int b = d.b; nats -= log(b ? p : 1.0 - p);
        double er = b - p;
        for (int j = 0; j < n; j++) { w[j] -= er * inv_lr[j] * lg[j]; cnt[j][ix[j] + b]++; }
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
            lg[j] = pow(y, EPS) - 1.0;
            t *= pow(y, wts[sk][j]);
        }
        double p = 1.0 / (1.0 + t);
        int b = d.b;
        if (b) w *= p; else { lo += w * p; w *= (1.0 - p); }
        for (int j = 0; j < n; j++) { wts[sk][j] -= (b - p) / (lr + j) * lg[j]; if (b) c1[j][slot[j]]++; else c0[j][slot[j]]++; }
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
            lg[j] = pow(y, EPS) - 1.0;
            t *= pow(y, w[j]);
        }
        t += 1.0; Q[i] = t;
        double p = 1.0 / t; int b = d.b; nats -= log(b ? p : 1.0 - p);
        for (int j = 0; j < n; j++) { w[j] -= (b - p) / (lr + j) * lg[j]; cnt[j][ix[j] + b]++; }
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
string parse_str(const string& s, const string& key) {
    auto p = s.find("\"" + key + "\""); p = s.find(':', p) + 1; p = s.find('"', p) + 1;
    return s.substr(p, s.find('"', p) - p);
}

int main() {
    init_tables(225.0);
    ifstream f("/Users/senokay/Works/git/golfhorse/wordle/wordle.txt"); string w;
    while (f >> w) { words.push_back(w); for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l)); }
    ifstream sf("/Users/senokay/Works/git/golfhorse/wordle/exp/k/base_9907.json");
    string js((istreambuf_iterator<char>(sf)), istreambuf_iterator<char>());
    auto codes = parse_arr(js, "codes");
    auto Z = parse_arr(js, "Z");
    string Y = parse_str(js, "Y");
    double lr = 3.0, w0d = 240.0, A1C = 225.0;

    build_decisions(Y);
    int n = (int)codes.size();
    unordered_map<int, Col> cache;
    for (int c : codes) cache[c] = build_col(c);
    auto get_cols = [&](const vector<int>& cs) {
        vector<const Col*> o; o.reserve(cs.size()); for (int c : cs) o.push_back(&cache[c]); return o;
    };
    auto run_par = [&](int njobs, function<void(int)> fn) {
        atomic<int> nxt(0); vector<thread> ts;
        for (int t = 0; t < NTHREADS; t++) ts.emplace_back([&]{ while (true) { int i = nxt.fetch_add(1); if (i >= njobs) break; fn(i); } });
        for (auto& t : ts) t.join();
    };

    auto cptr = get_cols(codes);
    double cur_d = eval_fast(cptr, Z, lr, w0d);
    double v0 = fast_v(cptr, Z, lr, w0d, A1C);
    int code_b = 619; // exact code len with (F[j]**.02-1)/(3+j) and deferred h
    cout << "Base with (F[j]**.02-1)/(3+j): code=" << code_b << " data=" << fixed << setprecision(4) << cur_d
         << " v=" << setprecision(6) << v0 << " (target MID=" << MID << ")" << endl;

    // Collect base + single-swap neighbors near MID (already right at MID since v0 ~ 0.4403!)
    struct Base { vector<int> codes, Z; double v; };
    vector<Base> bases;
    bases.push_back({codes, Z, v0});
    for (int a = 0; a < n; a++) {
        for (int b = a + 1; b < n; b++) {
            auto cc = cptr; auto zz = Z; swap(cc[a], cc[b]); swap(zz[a], zz[b]);
            double nv = fast_v(cc, zz, lr, w0d, A1C, 50);
            if (fabs(nv - MID) < 0.025) {
                auto cd = codes; swap(cd[a], cd[b]);
                bases.push_back({cd, zz, nv});
            }
        }
    }
    if (bases.size() > 100) bases.resize(100);
    cout << "Bases near MID: " << bases.size() << endl;

    struct Hit { vector<int> codes, Z; double a1c, w0d, lr, v; };
    vector<Hit> hits;
    mutex mtx;
    run_par((int)bases.size(), [&](int bi) {
        const auto& B = bases[bi];
        auto bc = get_cols(B.codes);
        vector<Hit> loc;
        for (int K = 200; K <= 255; K += 1) {
            double vm = fast_v(bc, B.Z, lr, w0d, K, 40);
            if (fabs(vm - MID) > 0.03) continue;
            for (int w = 210; w <= 265; w += 1) {
                double vw = fast_v(bc, B.Z, lr, w, K, 40);
                if (fabs(vw - MID) > 0.003) continue;
                for (int l : {2, 3, 4}) {
                    double v = fast_v(bc, B.Z, l, w, K, 120);
                    if (v >= LO - 2e-6 && v <= HI + 2e-6) {
                        loc.push_back({B.codes, B.Z, (double)K, (double)w, (double)l, v});
                    }
                }
            }
        }
        lock_guard<mutex> lk(mtx);
        for (auto& h : loc) hits.push_back(std::move(h));
    });
    cout << "Found " << hits.size() << " exact R=i=1 window hits!" << endl;
    sort(hits.begin(), hits.end(), [&](const Hit& a, const Hit& b) {
        double da = fabs(a.a1c - A1C)*0.08 + fabs(a.w0d - w0d)*0.05 + fabs(a.lr - 3.0)*0.8;
        double db = fabs(b.a1c - A1C)*0.08 + fabs(b.w0d - w0d)*0.05 + fabs(b.lr - 3.0)*0.8;
        return da < db;
    });
    if (hits.size() > 400) hits.resize(400);

    auto TAIL = get_tail_digits();
    vector<int> Ts = {500000, 600000, 700000, 800000, 900000, 1000000, 2000000, 3000000, 4000000, 5000000, 6000000, 7000000, 8000000, 9000000, 10000000};
    struct Win { Hit h; int pb, th, O; double ideal; };
    vector<Win> wins;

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
                if (code_b + pb <= 9906) {
                    cout << "  [WIN!] total=" << (code_b + pb) << " (code=" << code_b << " pb=" << pb
                         << " ideal=" << fixed << setprecision(3) << ideal << ") th=" << th
                         << " O=" << best_O << " K=" << (int)h.a1c << " w0=" << (int)h.w0d << " lr=" << (int)h.lr << endl;
                }
            }
        }
    });

    sort(wins.begin(), wins.end(), [](const Win& a, const Win& b){ return a.pb != b.pb ? a.pb < b.pb : a.ideal < b.ideal; });
    cout << "Total wins: " << wins.size() << endl;
    for (int i = 0; i < min(10, (int)wins.size()); i++) {
        auto& x = wins[i];
        cout << "  TOP #" << i << " total=" << (code_b + x.pb) << " (code=" << code_b << " pb=" << x.pb
             << " ideal=" << fixed << setprecision(3) << x.ideal << ") th=" << x.th << " O=" << x.O
             << " K=" << (int)x.h.a1c << " w0=" << (int)x.h.w0d << " lr=" << (int)x.h.lr << endl;
    }

    ofstream o("/Users/senokay/Works/git/golfhorse/wordle/exp/k/wins_k1.json");
    o << "[\n";
    int nout = min(10, (int)wins.size());
    for (int i = 0; i < nout; i++) {
        auto& x = wins[i];
        o << "  {\"a1c\":" << (int)x.h.a1c << ",\"lr\":" << (int)x.h.lr << ",\"w0d\":" << (int)x.h.w0d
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
