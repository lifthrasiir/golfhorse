// Dedicated HEAD5 (-2B) / HEAD6 (-3B) / HEAD7 (-4B) Hunter with ALL 25 zero-code-byte rounding modes!
// Rounding modes (all 0 extra bytes in `y=R/++t<op><arg>`):
//   0..9:  |0 .. |9
//   10..18: ^1 .. ^9
//   19: |k, 20: ^k, 21: |B (144), 22: ^B (144), 23: |z (Z[n-1]), 24: ^z (Z[n-1])
// usage: steer_h56 in.json out_wins.json [maxcost=0.55]
#include "../m/core.h"
#include <chrono>

static inline bool is_ident(int ch) {
    return ch == '$' || ch == '_' || (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z');
}
static inline bool is_ident_dig(int d) { return is_ident(d - 16); }

static const double INV144 = 1.0 / 144.0;
static const double INV144_2 = INV144 * INV144;
static const double INV144_3 = INV144_2 * INV144;
static const double INV144_4 = INV144_3 * INV144;
static const double INV144_5 = INV144_4 * INV144;

static const double V_MIN = 56 * INV144 + 52 * INV144_2;
static const double V_MAX = 56 * INV144 + 138 * INV144_2 + INV144_2;

static inline uint32_t apply_rm(uint32_t y, int rm, uint32_t k_val, uint32_t z_last) {
    if (rm <= 9) return y | (uint32_t)rm;
    if (rm <= 18) return y ^ (uint32_t)(rm - 9);
    if (rm == 19) return y | k_val;
    if (rm == 20) return y ^ k_val;
    if (rm == 21) return y | 144u;
    if (rm == 22) return y ^ 144u;
    if (rm == 23) return y | z_last;
    return y ^ z_last;
}

static const char* rm_str(int rm) {
    static const char* S[25] = {
        "|0","|1","|2","|3","|4","|5","|6","|7","|8","|9",
        "^1","^2","^3","^4","^5","^6","^7","^8","^9",
        "|k","^k","|B","^B","|z","^z"
    };
    return S[rm];
}

static double trace_exact(const State& s, int Nlim, vector<double>* Q, double* ideal) {
    int n = (int)s.codes.size(); const MP& m = s.m;
    vector<shared_ptr<Cnt>> C; for (int c : s.codes) C.push_back(CACHE.get_cnt(c));
    double I[64], A1[64], A0[64];
    for (int j = 0; j < n; j++) { I[j] = I_of(m, s.Z[j]); A1[j] = A1_of(m, s.Z[j]); A0[j] = A0_of(m, j, s.Z[j]); }
    static thread_local double W[10][64]; bool init[10] = {};
    double lo = 0, wd = 1, nats = 0, r[64];
    if (Q) Q->resize(Nlim);
    for (int i = 0; i < Nlim; i++) {
        const Dec& d = D[i]; double* w = W[d.sk];
        if (!init[d.sk]) { init[d.sk] = true; for (int j = 0; j < n; j++) w[j] = j / m.w0d; }
        double t = 1;
        for (int j = 0; j < n; j++) { r[j] = (C[j]->n0[i] * I[j] + A0[j]) / (C[j]->n1[i] + A1[j]); t *= pow(r[j], w[j]); }
        ++t;
        if (Q) (*Q)[i] = t;
        double p = 1 / t;
        if (d.b) wd *= p; else { lo += wd * p; wd *= 1 - p; }
        if (ideal) nats -= log(d.b ? p : 1 - p);
        for (int j = 0; j < n; j++) w[j] -= (d.b - 1 / t) * (pow(r[j], m.eps) - 1) / (m.lrc + j);
    }
    if (ideal) *ideal = nats * INV_LN2 * INV_LOG2_144;
    return lo;
}

static int check_int_prefix567(const vector<double>& Q, int T, int rm, uint32_t z_last, char& sch, char& qch) {
    uint32_t R = 1;
    uint8_t L[128]; int Ln = 0;
    int Nlim = (int)Q.size();
    for (int j = 0; j < Nlim; j++) {
        while ((int)R < T) { R *= 144; L[Ln++] = 0; }
        uint32_t y = apply_rm((uint32_t)((double)R / Q[j]), rm, D[j].ex[7], z_last);
        if (y < 1 || y >= R) return 0;
        if (D[j].b) R = y;
        else {
            uint64_t v = y; int pos = Ln - 1;
            while (v && pos >= 0) { uint64_t s = L[pos] + v; L[pos] = (uint8_t)(s % 144); v = s / 144; pos--; }
            if (v) return 0;
            R -= y;
        }
        if (Ln >= 9 && (L[0] != 56 || L[2] != 60)) return 0;
    }
    if (Ln < 9 || L[0] != 56 || !is_ident_dig(L[1]) || L[2] != 60) return 0;
    // HEAD5: (56, ident, 60, 63, 58) -> F=(s,/*DATA*/k=0,q)=>{
    if (L[3] == 63 && L[4] == 58) { sch = (char)(L[1] - 16); qch = 0; return 5; }
    // HEAD6: (56, ident, 60, ident2, 63, 58) -> F=(s,q/*DATA*/,k=0)=>{
    if (L[3] != L[1] && is_ident_dig(L[3]) && L[4] == 63 && L[5] == 58) {
        sch = (char)(L[1] - 16); qch = (char)(L[3] - 16); return 6;
    }
    // HEAD7: (56, ident, 60, ident2, 60, 63, 58) -> F=(s,q,/*DATA*/k=0)=>{
    if (L[3] != L[1] && is_ident_dig(L[3]) && L[4] == 60 && L[5] == 63 && L[6] == 58) {
        sch = (char)(L[1] - 16); qch = (char)(L[3] - 16); return 7;
    }
    return 0;
}

static vector<int> tail_digits_for(int hk, char sch, char qch) {
    char kch = 'k';
    if (hk == 5) {
        if (sch == 'k') kch = 's';
        char qc = (sch == 'q') ? 's' : 'q';
        string after = string("*/") + kch + "=0," + qc + ")=>{";
        vector<int> out;
        for (unsigned char c : after) { int h = c + 17; while (h > 0) { h--; out.push_back(h % 144); h /= 144; } }
        return out;
    } else {
        if (sch == 'k' || qch == 'k')
            kch = (sch != 's' && qch != 's') ? 's' : ((sch != 'q' && qch != 'q') ? 'q' : 'a');
        string after = (hk == 6) ? (string("*/,") + kch + "=0)=>{")
                                 : (string("*/") + kch + "=0)=>{");
        vector<int> out;
        for (unsigned char c : after) { int h = c + 17; while (h > 0) { h--; out.push_back(h % 144); h /= 144; } }
        return out;
    }
}

static int check_pack(const vector<uint8_t>& dg, int start, int end, int O) {
    int prev = -1, bytes = 0;
    for (int k = end - 1; k >= start;) {
        int x = dg[k], ch;
        if (x >= 16) { ch = x - 16; k--; bytes += 1; }
        else if (x <= 12 || (x == 13 && k >= start + 1 && dg[k - 1] < 48)) {
            if (k < start + 1) return -1;
            ch = 144 * x + dg[k - 1] + 128; k -= 2; bytes += 2;
        } else {
            if (k < start + 2) return -1;
            int v = ((x + 1) * 144 + dg[k - 1] + 1) * 144 + dg[k - 2] + 1;
            int t = v - O;
            if (t < 2048 || t > 65535 || (t >= 55296 && t < 57344)) return -1;
            ch = t; k -= 3; bytes += 3;
        }
        if (ch == 42 && prev == 47) return -1;
        prev = ch;
    }
    return bytes;
}

static int try_encode(const vector<double>& Q, int T, int rm, uint32_t z_last, const vector<int>& TAIL, int O, const int* HD, int HK) {
    uint32_t R = 1; vector<uint8_t> L; L.reserve(9800);
    auto addL = [&](uint64_t v) { int pos = (int)L.size() - 1; while (v && pos >= 0) { uint64_t s = L[pos] + v; L[pos] = s % 144; v = s / 144; pos--; } return v == 0; };
    for (int j = 0; j < N_DEC; j++) {
        while ((int)R < T) { R *= 144; L.push_back(0); }
        uint32_t y = apply_rm((uint32_t)((double)R / Q[j]), rm, D[j].ex[7], z_last);
        if (y < 1 || y >= R) return -1;
        if (D[j].b) R = y; else { if (!addL(y)) return -1; R -= y; }
    }
    int Dn = (int)L.size();
    if (Dn < 10) return -1;
    const int K = 6; uint64_t Llow = 0;
    for (int i = 0; i < K; i++) Llow = Llow * 144 + L[Dn - K + i];
    for (int tl = min((int)TAIL.size(), K); tl >= 0; tl--) {
        uint64_t tv = 0, M = 1;
        for (int i = 0; i < tl; i++) { tv = tv * 144 + TAIL[i]; M *= 144; }
        uint64_t add = (tv + M - (Llow % M)) % M;
        if (add >= R) continue;
        vector<uint8_t> V = L; uint64_t c = add; int pos = Dn - 1;
        while (c && pos >= 0) { uint64_t s = V[pos] + c; V[pos] = s % 144; c = s / 144; pos--; }
        if (c) continue;
        bool okh = true; for (int q = 0; q < HK; q++) okh &= (V[q] == HD[q]);
        if (!okh) continue;
        int pb = check_pack(V, HK, Dn - tl, O);
        if (pb >= 0) return pb;
    }
    return -1;
}

struct PreCol { double lnr[100]; double g[100]; };

// Coarse check ONLY for HEAD5/6/7: (56, ident, 60, ...)
static bool coarse567(double v, double tol) {
    if (v < V_MIN - tol || v > V_MAX + tol) return false;
    double x = v * 144.0;
    int d0 = (int)floor(x);
    if (d0 != 56) return false;
    int d1 = (int)floor((x - d0) * 144.0);
    for (int dd1 = d1 - 1; dd1 <= d1 + 1; dd1++) {
        if (!is_ident_dig(dd1)) continue;
        double base = 56 * INV144 + dd1 * INV144_2 + 60 * INV144_3;
        if (v < base - tol || v > base + INV144_3 + tol) continue;
        // HEAD5: d3=63
        double lo5 = base + 63 * INV144_4;
        if (v >= lo5 - tol && v <= lo5 + INV144_4 + tol) return true;
        // HEAD6/7: d3=ident2, d4=63 or 60
        int d3 = (int)floor((v - base) * 144.0 * 144.0 * 144.0 * 144.0);
        for (int dd3 = d3 - 1; dd3 <= d3 + 1; dd3++) {
            if (dd3 == dd1 || !is_ident_dig(dd3)) continue;
            double lo6 = base + dd3 * INV144_4 + 63 * INV144_5;
            if (v >= lo6 - tol && v <= lo6 + INV144_5 + tol) return true;
            double lo7 = base + dd3 * INV144_4 + 60 * INV144_5;
            if (v >= lo7 - tol && v <= lo7 + INV144_5 + tol) return true;
        }
    }
    return false;
}

int main(int argc, char** argv) {
    NTH = getenv("NTH") ? atoi(getenv("NTH")) : 7;
    string in = argv[1], outp = argv[2];
    double maxcost = argc > 3 ? atof(argv[3]) : 0.55;
    int code0_29 = getenv("CODE0") ? atoi(getenv("CODE0")) : 530;
    load_words(); string Y; State st0 = load_state(in, Y); build_decisions(Y);
    double base0 = eval_state(st0);
    double v00 = trace_exact(st0, 250, nullptr, nullptr);
    double V_MID = 0.5 * (V_MIN + V_MAX);
    printf("INIT obj=%.4f (data=%.4f tp=%d) v0=%.6f HEAD5/6/7 + 25 rounding modes\n",
           base0 + st0.tp(), base0, st0.tp(), v00);
    fflush(stdout);

    State st = st0; double cur_d = base0, cur_v = v00;
    int n = (int)st.codes.size();
    for (int step = 0; step < 10; step++) {
        if (cur_v >= V_MIN - 0.003 && cur_v <= V_MAX + 0.003) break;
        struct Mv { int t, a, b; double cost, v; };
        vector<Mv> mvs;
        for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) mvs.push_back({0, a, b, 0, 0});
        for (int j = 0; j < n; j++) for (int dz : {-2,-1,1,2}) {
            int nz = st.Z[j] + dz; if (nz >= 0 && nz < 128 && !bad_char(nz)) mvs.push_back({1, j, nz, 0, 0});
        }
        run_par((int)mvs.size(), [&](int k) {
            State s = st;
            if (mvs[k].t == 0) { swap(s.codes[mvs[k].a], s.codes[mvs[k].b]); swap(s.Z[mvs[k].a], s.Z[mvs[k].b]); }
            else s.Z[mvs[k].a] = mvs[k].b;
            mvs[k].v = trace_exact(s, 150, nullptr, nullptr);
            mvs[k].cost = eval_state(s, false) - base0;
        });
        int best = -1; double best_sc = 1e18;
        for (int k = 0; k < (int)mvs.size(); k++) {
            double prog = fabs(cur_v - V_MID) - fabs(mvs[k].v - V_MID);
            if (prog < 0.002) continue;
            double sc = max(0.0, mvs[k].cost - (cur_d - base0)) / prog;
            if (sc < best_sc) { best_sc = sc; best = k; }
        }
        if (best < 0) break;
        auto& m = mvs[best];
        if (m.t == 0) { swap(st.codes[m.a], st.codes[m.b]); swap(st.Z[m.a], st.Z[m.b]); }
        else st.Z[m.a] = m.b;
        cur_d = base0 + m.cost; cur_v = m.v;
        printf("  anchor step %d: data=%.4f (%+.4f) v0=%.6f\n", step + 1, cur_d, cur_d - base0, cur_v);
        fflush(stdout);
    }

    struct Mv { int t, a, b; };
    auto apply = [&](State s, const Mv& m) {
        if (m.t == 0) { swap(s.codes[m.a], s.codes[m.b]); swap(s.Z[m.a], s.Z[m.b]); }
        else s.Z[m.a] = m.b;
        return s;
    };
    vector<Mv> mv;
    for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) mv.push_back({0, a, b});
    int DZ = getenv("DZ") ? atoi(getenv("DZ")) : 2;
    for (int j = 0; j < n; j++) for (int dz = -DZ; dz <= DZ; dz++) {
        int z = st.Z[j] + dz; if (!dz || z < 0 || z > 127 || bad_char(z)) continue;
        mv.push_back({1, j, z});
    }
    vector<double> mc(mv.size());
    run_par((int)mv.size(), [&](int k) { State s = apply(st, mv[k]); mc[k] = eval_state(s, false) - cur_d; });
    vector<int> ord(mv.size()); for (size_t k = 0; k < ord.size(); k++) ord[k] = (int)k;
    sort(ord.begin(), ord.end(), [&](int a, int b) { return mc[a] < mc[b]; });

    struct BaseSpec { double est; int n_mv; Mv m[4]; };
    vector<BaseSpec> bspecs;
    bspecs.push_back({0, 0, {}});
    int N1 = min((int)ord.size(), getenv("N1") ? atoi(getenv("N1")) : 350);
    int N2 = min((int)ord.size(), getenv("N2") ? atoi(getenv("N2")) : 350);
    int N3 = min((int)ord.size(), getenv("N3") ? atoi(getenv("N3")) : 250);
    int N4 = min((int)ord.size(), getenv("N4") ? atoi(getenv("N4")) : 100);
    for (int x = 0; x < N1; x++) if (mc[ord[x]] < maxcost) bspecs.push_back({mc[ord[x]], 1, {mv[ord[x]]}});
    for (int x = 0; x < N2; x++) for (int y = x + 1; y < N2; y++) {
        const Mv &A = mv[ord[x]], &B = mv[ord[y]];
        if (A.t == 1 && B.t == 1 && A.a == B.a) continue;
        double c = mc[ord[x]] + mc[ord[y]]; if (c >= maxcost) continue;
        bspecs.push_back({c, 2, {A, B}});
    }
    for (int x = 0; x < N3; x++) for (int y = x + 1; y < N3; y++) {
        const Mv &A = mv[ord[x]], &B = mv[ord[y]];
        if (A.t == 1 && B.t == 1 && A.a == B.a) continue;
        double c2 = mc[ord[x]] + mc[ord[y]]; if (c2 >= maxcost) continue;
        for (int z = y + 1; z < N3; z++) {
            const Mv &C = mv[ord[z]];
            if (C.t == 1 && ((A.t == 1 && A.a == C.a) || (B.t == 1 && B.a == C.a))) continue;
            double c3 = c2 + mc[ord[z]]; if (c3 >= maxcost) continue;
            bspecs.push_back({c3, 3, {A, B, C}});
        }
    }
    double mc4 = maxcost * 0.80;
    for (int x = 0; x < N4; x++) for (int y = x + 1; y < N4; y++) {
        const Mv &A = mv[ord[x]], &B = mv[ord[y]];
        if (A.t == 1 && B.t == 1 && A.a == B.a) continue;
        double c2 = mc[ord[x]] + mc[ord[y]]; if (c2 >= mc4) continue;
        for (int z = y + 1; z < N4; z++) {
            const Mv &C = mv[ord[z]];
            if (C.t == 1 && ((A.t == 1 && A.a == C.a) || (B.t == 1 && B.a == C.a))) continue;
            double c3 = c2 + mc[ord[z]]; if (c3 >= mc4) continue;
            for (int u = z + 1; u < N4; u++) {
                const Mv &Dm = mv[ord[u]];
                if (Dm.t == 1 && ((A.t == 1 && A.a == Dm.a) || (B.t == 1 && B.a == Dm.a) || (C.t == 1 && C.a == Dm.a))) continue;
                double c4 = c3 + mc[ord[u]]; if (c4 >= mc4) continue;
                bspecs.push_back({c4, 4, {A, B, C, Dm}});
            }
        }
    }
    sort(bspecs.begin(), bspecs.end(), [](auto& a, auto& b) { return a.est < b.est; });
    size_t NB = getenv("NB") ? atoi(getenv("NB")) : 800000;
    if (bspecs.size() > NB) bspecs.resize(NB);
    printf("%zu bases to scan for HEAD5/6/7 (NTH=%d)\n", bspecs.size(), NTH); fflush(stdout);

    vector<double> epl = {0.014, 0.015, 0.016};
    if (getenv("EPSS")) { epl.clear(); stringstream ss(getenv("EPSS")); string tk; while (getline(ss, tk, ',')) epl.push_back(stod(tk)); }
    unordered_map<int, int> code2id;
    for (int j = 0; j < n; j++) code2id[st.codes[j]] = j;
    vector<vector<vector<PreCol>>> pretab(epl.size(), vector<vector<PreCol>>(n, vector<PreCol>(128)));
    run_par(n, [&](int ci) {
        auto C = CACHE.get_cnt(st.codes[ci]);
        for (int z = 0; z < 128; z++) {
            if (bad_char(z)) continue;
            double I = I_of(st.m, z), a1 = A1_of(st.m, z), a0 = st.m.a0;
            for (size_t ei = 0; ei < epl.size(); ei++) {
                auto& pc = pretab[ei][ci][z];
                for (int i = 0; i < 100; i++) {
                    double r = (C->n0[i] * I + a0) / (C->n1[i] + a1);
                    pc.lnr[i] = log(r);
                    pc.g[i] = pow(r, epl[ei]) - 1.0;
                }
            }
        }
    });

    auto fast_v = [&](const PreCol* cols[64], double w0d, double lrc, int Nlim) -> double {
        double W[10][64]; bool init[10] = {};
        double ilr[64]; for (int j = 0; j < n; j++) ilr[j] = 1.0 / (lrc + j);
        double iw0 = 1.0 / w0d;
        double lo = 0, wd = 1;
        for (int i = 0; i < Nlim; i++) {
            const Dec& d = D[i]; double* w = W[d.sk];
            if (!init[d.sk]) { init[d.sk] = true; for (int j = 0; j < n; j++) w[j] = j * iw0; }
            double lt = 0;
            for (int j = 0; j < n; j++) lt += w[j] * cols[j]->lnr[i];
            double p = 1.0 / (1.0 + exp(lt));
            if (d.b) wd *= p; else { lo += wd * p; wd *= 1.0 - p; }
            double er = d.b - p;
            for (int j = 0; j < n; j++) w[j] -= er * cols[j]->g[i] * ilr[j];
        }
        return lo;
    };

    vector<int> Ts = {
        50000, 60000, 70000, 80000, 90000,
        100000, 200000, 300000, 400000, 500000, 600000, 700000, 800000, 900000,
        1000000, 2000000, 3000000, 4000000, 5000000, 6000000, 7000000, 8000000, 9000000, 10000000
    };
    int DW = getenv("DW") ? atoi(getenv("DW")) : 65;
    int wlo_all = max(100, (int)st.m.w0d - DW);
    int whi_all = min(999, (int)st.m.w0d + DW);
    double inv_lo = 1.0 / wlo_all, inv_hi = 1.0 / whi_all;

    struct Cand { State s; double cost; int mhk; vector<tuple<int,int,int,char,char>> matches; };
    vector<Cand> cands; mutex mtx;
    auto t0 = chrono::steady_clock::now();
    atomic<int> tot_h5(0), tot_h6(0), tot_h7(0);

    run_par((int)bspecs.size(), [&](int bi) {
        State s = st;
        for (int q = 0; q < bspecs[bi].n_mv; q++) s = apply(s, bspecs[bi].m[q]);
        double lr = st.m.lrc;
        uint32_t z_last = (uint32_t)s.Z[n - 1];
        for (size_t ei = 0; ei < epl.size(); ei++) {
            const PreCol* cols[64];
            for (int j = 0; j < n; j++) cols[j] = &pretab[ei][code2id[s.codes[j]]][s.Z[j]];
            double vlo = fast_v(cols, wlo_all, lr, 26);
            double vhi = fast_v(cols, whi_all, lr, 26);
            bool inc = vhi >= vlo;
            double vmin = inc ? vlo : vhi, vmax = inc ? vhi : vlo;
            if (V_MAX < vmin - 0.002 || V_MIN > vmax + 0.002) continue;

            double slope = (vhi - vlo) / (inv_hi - inv_lo);
            if (fabs(slope) < 1e-9) continue;
            auto est_w = [&](double target) {
                double iw = inv_lo + (target - vlo) / slope;
                if (iw <= 1e-6) return whi_all;
                int w = (int)llround(1.0 / iw);
                return max(wlo_all, min(whi_all, w));
            };
            int w1 = est_w(V_MIN), w2 = est_w(V_MAX);
            int wA = max(wlo_all, min(w1, w2) - 5);
            int wB = min(whi_all, max(w1, w2) + 5);
            for (int w = wA; w <= wB; w++) {
                double v = fast_v(cols, w, lr, 42);
                if (!coarse567(v, 1.0e-5)) continue;
                double v2 = fast_v(cols, w, lr, 95);
                if (!coarse567(v2, 3.5e-7)) continue;
                State t = s; t.m.w0d = w; t.m.lrc = lr; t.m.eps = epl[ei];
                vector<double> Q220;
                trace_exact(t, 220, &Q220, nullptr);
                vector<tuple<int,int,int,char,char>> ms;
                int mhk = 0;
                for (int th : Ts) {
                    // Use all 25 rounding modes (skip |B,^B,|z,^z on very small th<5e5 to avoid y>=R)
                    int nrm = (th >= 500000) ? 25 : 21;
                    for (int rm = 0; rm < nrm; rm++) {
                        char sch = 0, qch = 0;
                        int hk = check_int_prefix567(Q220, th, rm, z_last, sch, qch);
                        if (hk) {
                            ms.push_back({th, rm, hk, sch, qch});
                            mhk = max(mhk, hk);
                            if (hk == 5) tot_h5++; else if (hk == 6) tot_h6++; else tot_h7++;
                        }
                    }
                }
                if (!ms.empty()) {
                    lock_guard<mutex> g(mtx);
                    cands.push_back({t, 0, mhk, std::move(ms)});
                }
            }
        }
    });
    double dt = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
    printf("%zu states with exact integer HEAD5/6/7 (H5=%d H6=%d H7=%d pairs) in %.1fs\n",
           cands.size(), tot_h5.load(), tot_h6.load(), tot_h7.load(), dt);
    fflush(stdout);
    if (cands.empty()) return 0;

    {
        auto hkey = [](const State& s) {
            uint64_t h = (uint64_t)s.m.w0d * 1000003ULL ^ (uint64_t)s.m.lrc * 7919ULL ^ (uint64_t)llround(s.m.eps * 100000) * 31337ULL;
            for (size_t i = 0; i < s.codes.size(); i++) h = h * 1315423911ULL ^ ((uint64_t)s.codes[i] << 8) ^ (uint64_t)s.Z[i];
            return h;
        };
        unordered_set<uint64_t> seen; vector<Cand> uniq; uniq.reserve(cands.size());
        for (auto& c : cands) if (seen.insert(hkey(c.s)).second) uniq.push_back(std::move(c));
        cands.swap(uniq);
        printf("%zu unique HEAD5/6/7 states\n", cands.size()); fflush(stdout);
    }

    // Score states by eval_state - hk_bonus - hi_th_bonus
    run_par((int)cands.size(), [&](int k) {
        double best_b = 0;
        for (auto& m : cands[k].matches) {
            double b = (get<2>(m) - 5) + (get<0>(m) >= 3000000 ? 0.8 : 0.0);
            if (b > best_b) best_b = b;
        }
        cands[k].cost = eval_state(cands[k].s, false) + cands[k].s.tp() - best_b;
    });
    sort(cands.begin(), cands.end(), [](auto& a, auto& b) { return a.cost < b.cost; });
    int NC = getenv("NC") ? atoi(getenv("NC")) : 1500;
    if ((int)cands.size() > NC) cands.resize(NC);
    size_t tot_pairs = 0; for (auto& c : cands) tot_pairs += c.matches.size();
    printf("Encoding top %zu states (%zu total exact H5/6/7 pairs)...\n", cands.size(), tot_pairs);
    fflush(stdout);

    struct Win { int ci; int pb, th, rm, hk, O, code0; char sch, qch; double ideal; };
    vector<Win> wins;
    atomic<int> best_tot(999999);
    run_par((int)cands.size(), [&](int k) {
        auto& cand = cands[k];
        vector<double> Q; double ideal;
        trace_exact(cand.s, N_DEC, &Q, &ideal);
        int c0 = code0_29 + (cand.s.m.w0d == 144 ? -2 : 0);
        uint32_t z_last = (uint32_t)cand.s.Z[n - 1];
        for (auto& [th, rm, hk, sch, qch] : cand.matches) {
            auto TAIL = tail_digits_for(hk, sch, qch);
            int HD[7];
            if (hk == 5) { HD[0]=56; HD[1]=sch+16; HD[2]=60; HD[3]=63; HD[4]=58; }
            else if (hk == 6) { HD[0]=56; HD[1]=sch+16; HD[2]=60; HD[3]=qch+16; HD[4]=63; HD[5]=58; }
            else { HD[0]=56; HD[1]=sch+16; HD[2]=60; HD[3]=qch+16; HD[4]=60; HD[5]=63; HD[6]=58; }
            int pb = try_encode(Q, th, rm, z_last, TAIL, 290000, HD, hk);
            if (pb >= 0) {
                int tot = c0 + cand.s.tp() + pb;
                lock_guard<mutex> g(mtx);
                wins.push_back({k, pb, th, rm, hk, 290000, c0, sch, qch, ideal});
                if (tot < best_tot.load()) {
                    best_tot.store(tot);
                    printf("  [LIVE BEST] total %d (code %d pb %d ideal %.3f) th %d rm %s HK %d s='%c' q='%c' w0d %g eps %g\n",
                           tot, c0 + cand.s.tp(), pb, ideal, th, rm_str(rm), hk, sch, qch ? qch : '-', cand.s.m.w0d, cand.s.m.eps);
                    fflush(stdout);
                }
            }
        }
    });
    sort(wins.begin(), wins.end(), [&](auto& a, auto& b) {
        int ta = a.code0 + a.pb + cands[a.ci].s.tp(), tb = b.code0 + b.pb + cands[b.ci].s.tp();
        return ta != tb ? ta < tb : a.ideal < b.ideal;
    });
    printf("%zu EXACT HEAD5/6/7 WINS!\n", wins.size());
    FILE* f = fopen(outp.c_str(), "w"); fprintf(f, "[\n");
    int no = min(getenv("NOUT") ? atoi(getenv("NOUT")) : 50, (int)wins.size());
    for (int i = 0; i < no; i++) {
        auto& w = wins[i]; auto& s = cands[w.ci].s; int code_b = w.code0 + s.tp();
        printf("  total %d (code %d pb %d ideal %.3f) th %d rm %s (%d) HK %d s='%c' q='%c' w0d %g eps %g\n",
               code_b + w.pb, code_b, w.pb, w.ideal, w.th, rm_str(w.rm), w.rm, w.hk, w.sch, w.qch ? w.qch : '-', s.m.w0d, s.m.eps);
        fprintf(f, " {\"total\":%d,\"pb\":%d,\"ideal\":%.4f,\"th\":%d,\"rm\":%d,\"rmstr\":\"%s\",\"O\":%d,\"R0\":1,\"HK\":%d,\"sch\":\"%c\",\"qch\":\"%c\",\"Y\":\"%s\",\"a1c\":%g,\"lr\":%g,\"w0d\":%g,\"a0\":%g,\"eps\":%g,\"codes\":[",
                code_b + w.pb, w.pb, w.ideal, w.th, w.rm, rm_str(w.rm), w.O, w.hk, w.sch, w.qch ? w.qch : '-', Ycur.c_str(), s.m.K, s.m.lrc, s.m.w0d, s.m.a0, s.m.eps);
        for (size_t j = 0; j < s.codes.size(); j++) fprintf(f, "%s%d", j ? "," : "", s.codes[j]);
        fprintf(f, "],\"Z\":[");
        for (size_t j = 0; j < s.Z.size(); j++) fprintf(f, "%s%d", j ? "," : "", s.Z[j]);
        fprintf(f, "]}%s\n", i + 1 < no ? "," : "");
    }
    fprintf(f, "]\n"); fclose(f);
}
