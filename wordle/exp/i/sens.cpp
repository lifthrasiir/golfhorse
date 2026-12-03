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
using namespace std;

// Computes (data_bytes, code_value_v) for st_deep.json and finds minimum-cost swaps/z-tweaks
// that steer v into the R=i=1 window [63/144 + 58/144^2, +1/144^2) = [0.44029745, 0.44034568)!
// Then outputs hundreds of cheapest exact R=i=1 window-hit states!

static inline bool bad_char(int c) { return c == 10 || c == 13 || c == 34 || c == 92; }
static vector<string> words;
static unordered_set<string> pre[6];
static int yidx[128];
struct Dec { uint8_t el_ex[8], el_vc[8], depth, k0, ci, b; };
static vector<Dec> D;
static int N_DEC = 0;

static const double LO = 63.0 / 144.0 + 58.0 / (144.0 * 144.0);
static const double HI = LO + 1.0 / (144.0 * 144.0);
static const double MID = 0.5 * (LO + HI);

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
    unordered_map<uint64_t, int> mp; mp.reserve(16384);
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; uint64_t k = 0;
        for (int j = 0; j < 8; j++) {
            uint64_t v = (dig[j] == 1) ? d.el_ex[j] : (dig[j] == 2 ? d.el_vc[j] : 0);
            k = (k << 5) | v;
        }
        auto it = mp.find(k);
        int id = (it == mp.end()) ? (mp[k] = (int)mp.size()) : it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size(); return col;
}

// Fast truncated v (first 120 decisions -> exact to 1e-12!)
double fast_v(const vector<const Col*>& cols, const vector<int>& Z, double lr, double w0d, double a1c, int Nlim = 120) {
    int n = (int)cols.size();
    // Tiny sparse count map for first 120 steps (max 120 distinct keys per feature!)
    static thread_local vector<int> cnt_buf;
    double I[64], A1[64], W0[64];
    for (int j = 0; j < n; j++) { I[j] = pow(2.0, 1.0 - (Z[j] % 8)); A1[j] = pow(0.9, Z[j]) * a1c; W0[j] = j / w0d; }
    // Use small unordered_map or direct array on max id in first Nlim
    double wts[10][64]; bool init[10] = {};
    double lg[64];
    double lo = 0.0, w = 1.0;
    // Remap ids seen in first Nlim (or just small array)
    int c0[64][256] = {}, c1[64][256] = {};
    int seen_id[64][256]; int nseen[64] = {};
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
        for (int j = 0; j < n; j++) {
            wts[sk][j] -= er * lg[j];
            if (b) c1[j][slot[j]]++; else c0[j][slot[j]]++;
        }
    }
    return lo;
}

double full_cost(const vector<const Col*>& cols, const vector<int>& Z, double lr, double w0d, double a1c) {
    int n = (int)cols.size();
    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j]->n, 0);
    double I[64], A1[64], W0[64];
    for (int j = 0; j < n; j++) { I[j] = pow(2.0, 1.0 - (Z[j] % 8)); A1[j] = pow(0.9, Z[j]) * a1c; W0[j] = j / w0d; }
    double wts[10][64]; bool init[10] = {};
    double lg[64]; int ix[64];
    double inv_lr = 1.0 / lr, nats = 0.0;
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; int sk = d.depth * 2 + d.k0;
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
        double* w = wts[sk]; double logt = 0.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j]->id[i]; ix[j] = k;
            double y = (cnt[j][k] * I[j] + 0.2) / (cnt[j][k + 1] + A1[j]);
            lg[j] = 1.0 - pow(y, -0.1);
            logt += w[j] * log(y);
        }
        double p = 1.0 / (1.0 + exp(logt));
        int b = d.b; nats -= log(b ? p : 1.0 - p);
        double er = (b - p) * inv_lr;
        for (int j = 0; j < n; j++) { w[j] -= er * lg[j]; cnt[j][ix[j] + b]++; }
    }
    return nats / log(2.0) / log2(144.0);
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
    ifstream f("wordle/wordle.txt"); string w;
    while (f >> w) { words.push_back(w); for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l)); }
    ifstream sf("wordle/exp/i/st_deep.json"); string js((istreambuf_iterator<char>(sf)), istreambuf_iterator<char>());
    auto codes = parse_arr(js, "codes");
    auto Z = parse_arr(js, "Z");
    string Y = parse_str(js, "Y");
    double lr = parse_num(js, "lr"), w0d = parse_num(js, "w0d"), a1c = parse_num(js, "a1c");

    build_decisions(Y);
    int n = (int)codes.size();
    vector<Col> cols(n);
    vector<const Col*> cptr(n);
    for (int j = 0; j < n; j++) { cols[j] = build_col(codes[j]); cptr[j] = &cols[j]; }

    double v0 = fast_v(cptr, Z, lr, w0d, a1c);
    double c0 = full_cost(cptr, Z, lr, w0d, a1c);
    cout << "Base: cost=" << fixed << setprecision(4) << c0 << " v=" << setprecision(6) << v0
         << " target=" << LO << ".." << HI << endl;

    // Greedy steer: repeatedly pick the swap (a, b) with best |dv| / max(dcost, 0.01) that moves v toward MID!
    auto cur_codes = codes;
    auto cur_Z = Z;
    auto cur_cptr = cptr;
    double cur_v = v0, cur_c = c0;

    auto run_par = [&](int njobs, function<void(int)> fn) {
        atomic<int> nxt(0); vector<thread> ts;
        for (int t = 0; t < 10; t++) ts.emplace_back([&]{ while (true) { int i = nxt.fetch_add(1); if (i >= njobs) break; fn(i); } });
        for (auto& t : ts) t.join();
    };

    // Find swaps that move v close to MID with minimal cost!
    for (int step = 0; step < 6 && fabs(cur_v - MID) > 0.015; step++) {
        vector<pair<int, int>> pairs;
        for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) pairs.push_back({a, b});
        // First filter with fast_v (< 5ms total!)
        vector<pair<double, int>> good;
        for (int idx = 0; idx < (int)pairs.size(); idx++) {
            int a = pairs[idx].first, b = pairs[idx].second;
            auto cc = cur_cptr; auto zz = cur_Z; swap(cc[a], cc[b]); swap(zz[a], zz[b]);
            double nv = fast_v(cc, zz, lr, w0d, a1c);
            if (fabs(nv - MID) < fabs(cur_v - MID) - 0.005) good.push_back({nv, idx});
        }
        vector<double> costs(good.size());
        run_par((int)good.size(), [&](int gi) {
            int idx = good[gi].second, a = pairs[idx].first, b = pairs[idx].second;
            auto cc = cur_cptr; auto zz = cur_Z; swap(cc[a], cc[b]); swap(zz[a], zz[b]);
            costs[gi] = full_cost(cc, zz, lr, w0d, a1c);
        });
        // Pick best score: cost + 1.5 * |nv - MID|
        int best_gi = -1; double best_sc = 1e18;
        for (int gi = 0; gi < (int)good.size(); gi++) {
            double dv_prog = fabs(cur_v - MID) - fabs(good[gi].first - MID);
            double dc = costs[gi] - cur_c;
            double sc = (dc + 0.05) / max(dv_prog, 0.005); // bytes per unit of v moved!
            if (fabs(good[gi].first - MID) < 0.025 && dc < 0.5) sc = dc - 10.0;
            if (sc < best_sc) { best_sc = sc; best_gi = gi; }
        }
        if (best_gi < 0) break;
        int idx = good[best_gi].second, a = pairs[idx].first, b = pairs[idx].second;
        swap(cur_codes[a], cur_codes[b]); swap(cur_Z[a], cur_Z[b]); swap(cur_cptr[a], cur_cptr[b]);
        cur_v = good[best_gi].first; cur_c = costs[best_gi];
        cout << "  steer step " << step << " swap(" << a << "," << b << ") v=" << setprecision(6) << cur_v
             << " cost=" << setprecision(4) << cur_c << " (+" << (cur_c - c0) << ")" << endl;
    }

    // Now generate MANY hits around cur_codes/cur_Z by scanning:
    // (single swaps near cur_v, a1c in 170..300, w0d in 190..290, lr in 54..68)!
    struct Hit {
        vector<int> codes, Z;
        double a1c, w0d, lr, v, cost;
    };
    vector<pair<vector<int>, vector<int>>> bases;
    bases.push_back({cur_codes, cur_Z});
    // Also add 40 single-swap variants around cur_codes that keep v in [0.40, 0.48]!
    for (int a = 0; a < n && bases.size() < 60; a++) {
        for (int b = a + 1; b < n && bases.size() < 60; b++) {
            auto cc = cur_cptr; auto zz = cur_Z; swap(cc[a], cc[b]); swap(zz[a], zz[b]);
            double nv = fast_v(cc, zz, lr, w0d, a1c);
            if (nv > 0.39 && nv < 0.49) {
                auto cd = cur_codes; swap(cd[a], cd[b]);
                bases.push_back({cd, zz});
            }
        }
    }
    cout << "Scanning " << bases.size() << " steered bases for exact R=i=1 window hits..." << endl;

    vector<Hit> raw_hits;
    mutex mtx;
    // Map code -> Col*
    unordered_map<int, const Col*> cmap;
    for (int j = 0; j < n; j++) cmap[codes[j]] = &cols[j];

    run_par((int)bases.size(), [&](int bi) {
        const auto& bcd = bases[bi].first;
        const auto& bZ = bases[bi].second;
        vector<const Col*> bc(n); for (int j = 0; j < n; j++) bc[j] = cmap[bcd[j]];
        vector<Hit> loc;
        for (int K = 185; K <= 285; K += 2) {
            // Quick check at nominal w0d, lr: how far is v from MID?
            double vmid = fast_v(bc, bZ, lr, w0d, K, 40);
            if (vmid < 0.35 || vmid > 0.55) continue;
            for (int w = 195; w <= 275; w += 1) {
                double vw = fast_v(bc, bZ, lr, w, K, 40);
                if (fabs(vw - MID) > 0.004) continue;
                for (int l = 55; l <= 67; l++) {
                    double v = fast_v(bc, bZ, l, w, K, 120);
                    if (v >= LO - 2e-6 && v <= HI + 2e-6) {
                        loc.push_back({bcd, bZ, (double)K, (double)w, (double)l, v, 0.0});
                    }
                }
            }
        }
        lock_guard<mutex> lk(mtx);
        for (auto& h : loc) raw_hits.push_back(move(h));
    });
    cout << "Found " << raw_hits.size() << " exact window hits! Evaluating full costs..." << endl;

    // Limit to 800 diverse hits if too many
    if (raw_hits.size() > 800) raw_hits.resize(800);
    run_par((int)raw_hits.size(), [&](int hi) {
        auto& h = raw_hits[hi];
        vector<const Col*> bc(n); for (int j = 0; j < n; j++) bc[j] = cmap[h.codes[j]];
        h.cost = full_cost(bc, h.Z, h.lr, h.w0d, h.a1c);
    });
    sort(raw_hits.begin(), raw_hits.end(), [](const Hit& a, const Hit& b){ return a.cost < b.cost; });

    cout << "Top 15 cheapest R=i=1 window hits (base cost=" << c0 << "):" << endl;
    for (int i = 0; i < min(15, (int)raw_hits.size()); i++) {
        auto& h = raw_hits[i];
        cout << "  #" << setw(2) << i << " cost=" << setprecision(4) << h.cost << " (+" << setprecision(3) << (h.cost - c0)
             << ") v=" << setprecision(6) << h.v << " K=" << (int)h.a1c << " w0=" << (int)h.w0d << " lr=" << (int)h.lr << endl;
    }

    // Write top 200 hits as JSON for build!
    ofstream o("wordle/exp/i/hits.json");
    o << "[\n";
    int nout = min(200, (int)raw_hits.size());
    for (int i = 0; i < nout; i++) {
        auto& h = raw_hits[i];
        o << "  {\"imod\":8,\"ibase\":1,\"a1b\":0.9,\"a1c\":" << (int)h.a1c
          << ",\"lr\":" << (int)h.lr << ",\"w0d\":" << (int)h.w0d
          << ",\"cost\":" << fixed << setprecision(4) << h.cost
          << ",\"v\":" << setprecision(7) << h.v
          << ",\"Y\":\"" << Y << "\",\"codes\":[";
        for (int j = 0; j < n; j++) o << (j ? "," : "") << h.codes[j];
        o << "],\"Z\":[";
        for (int j = 0; j < n; j++) o << (j ? "," : "") << h.Z[j];
        o << "]}" << (i + 1 < nout ? "," : "") << "\n";
    }
    o << "]\n";
    cout << "Wrote " << nout << " hits to wordle/exp/i/hits.json" << endl;
    return 0;
}
