// Radix-general HEAD steerer (port of exp/p/steer_h56_v3.cpp): BASE=145 uses the `-~y%65534` char map (0xFF -> U+FFFD -> 0),
// so a char c is the digit c+17 (c+16 in base 144). Heads: (s/*  (s,/*  (s,q/*  (s,q,/*  = HK 4..7, s/q free 1-byte identifiers.
// usage: steer145 in.json out_wins.json [maxcost=0.65]
#include "coreu.h"
#include <chrono>
static int BASE = getenv("BASE") ? atoi(getenv("BASE")) : 145;
static int FD = BASE == 145;
static thread_local int O3 = 297000;
static int HKMIN = getenv("HKMIN") ? atoi(getenv("HKMIN")) : 5;
static inline int DIG(int ch) { return ch + 16 + FD; }
static inline bool is_ident(int ch) { return ch == '$' || ch == '_' || (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z'); }
static inline bool is_ident_dig(int d) { return is_ident(d - 16 - FD); }
static inline uint32_t apply_rm(uint32_t y, int rm) { return rm <= 9 ? y | (uint32_t)rm : y ^ (uint32_t)(rm - 9); }
static const char* rm_str(int rm) { static const char* S[19] = {"|0","|1","|2","|3","|4","|5","|6","|7","|8","|9","^1","^2","^3","^4","^5","^6","^7","^8","^9"}; return S[rm]; }
// pattern: -1 = identifier (second ident must differ from first), else fixed char
static vector<vector<int>> PATS;
static void init_pats() {
    PATS = { {-1, ',', '/', '*'}, {-1, ',', -2, '/', '*'}, {-1, ',', -2, ',', '/', '*'}, {-1, ',', -2, ',', -3, '/', '*'} };
}
// match digits L[0..n) against the patterns; return best hk (>= HKMIN) and the idents
static thread_local char KCH; static int match_digits(const uint8_t* L, int n, char& sch, char& qch) {
    int best = 0;
    for (auto& P : PATS) {
        int hk = (int)P.size(); if (hk < HKMIN || n < hk) continue;
        bool ok = true; char a = 0, b = 0;
        for (int i = 0; i < hk && ok; i++) {
            if (P[i] >= 0) ok = L[i] == DIG(P[i]);
            else if (!is_ident_dig(L[i])) ok = false;
            else if (P[i] == -1) a = (char)(L[i] - 16 - FD);
            else if (P[i] == -2) { b = (char)(L[i] - 16 - FD); ok = b != a; }
            else { KCH = (char)(L[i] - 16 - FD); ok = KCH != a && KCH != b; }
        }
        if (ok && hk > best) { best = hk; sch = a; qch = b; }
    }
    return best;
}
// coarse float check: can v (code value) start with some pattern of length >= HKMIN (within tol)?
static bool coarse_rec(double v, double lo, double w, const vector<int>& P, int i, int a, double tol) {
    if (i == (int)P.size()) return true;
    double wn = w / BASE;
    if (HKMIN >= 7 && i && wn < tol) return true;   // unresolvable digits; without this HKMIN=7 finds nothing (about 2x slower, so not used below 7)
    if (P[i] >= 0) { double l = lo + DIG(P[i]) * wn; if (v < l - tol || v > l + wn + tol) return false; return coarse_rec(v, l, wn, P, i + 1, a, tol); }
    int d = (int)floor((v - lo) / wn);
    for (int dd = d - 1; dd <= d + 1; dd++) {
        if (dd < 0 || dd >= BASE || !is_ident_dig(dd) || (P[i] == -2 && dd == a)) continue;
        double l = lo + dd * wn; if (v < l - tol || v > l + wn + tol) continue;
        if (coarse_rec(v, l, wn, P, i + 1, dd, tol)) return true;
    }
    return false;
}
static bool coarse(double v, double tol) {
    for (auto& P : PATS) if ((int)P.size() >= HKMIN && coarse_rec(v, 0, 1, P, 0, -1, tol)) return true;
    return false;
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
        for (int j = 0; j < n; j++) { r[j] = (N0_of(m, s.Z[j], C[j]->n0[i]) + A0[j]) / (C[j]->n1[i] + A1[j]); r[j] = 1 / r[j]; t *= pow(r[j], w[j]); }
        ++t;
        if (Q) (*Q)[i] = t;
        double p = 1 / t;
        if (!d.b) wd *= p; else { lo += wd * p; wd *= 1 - p; }
        if (ideal) nats -= log(!d.b ? p : 1 - p);
        for (int j = 0; j < n; j++) w[j] -= (!d.b - 1 / t) * (pow(r[j], fabs(m.eps)) - 1) / (m.lrc + j);
    }
    if (ideal) *ideal = nats * INV_LN2 * INV_LOG2_144 * log2(144.0) / log2((double)BASE);
    return lo;
}


static int check_int_prefix(const double* Q, int Nlim, int T, int rm, char& sch, char& qch) {
    double R = 1; uint8_t L[128]; int Ln = 0;
    for (int j = 0; j < Nlim; j++) {
        while (R < T) { R *= BASE; L[Ln++] = 0; if (Ln >= 120) goto done; }
        R /= Q[j];
        if (D[j].b) { uint64_t v = (uint64_t)R + 1; int pos = Ln - 1; while (v && pos >= 0) { uint64_t s = L[pos] + v; L[pos] = (uint8_t)(s % BASE); v = s / BASE; pos--; } if (v) return 0; R *= Q[j] - 1; }
        if (Ln >= 9 && !is_ident_dig(L[0])) return 0;
    }
done:
    if (Ln < 9) return 0;
    return match_digits(L, Ln - 2, sch, qch);   // the last 2 digits may still carry
}
// tail after the comment for each head (k = the counter name, chosen free)
static vector<int> tail_digits(int hk, char sch, char qch) {
    char k = 'k'; while (k == sch || k == qch) k = k == 'k' ? 'a' : k + 1;
    char z = 'z'; while (z == sch || z == qch || z == k) z = z == 'z' ? 'A' : z + 1;
    string after = hk == 4 ? string("*/") + z + "," + k + "=0)=>{" : hk == 5 ? string("*/,") + k + "=0)=>{" : hk == 6 ? string("*/") + k + "=0)=>{" : string("*/=0)=>{");
    vector<int> out;
    for (unsigned char c : after) { int h = c + 17 + FD; while (h > 0) { h--; out.push_back(h % BASE); h /= BASE; } }
    return out;
}
static int char3ok(int v) { int y = v - O3; if (y < 2048 || y > (FD ? 65533 : 65535)) return -1; int c = FD ? y - 1 : y; return (c >= 55296 && c < 57344) ? -1 : c; }
static int check_pack(const vector<uint8_t>& dg, int start, int end) {
    int prev = -1, bytes = 0;
    for (int k = end - 1; k >= start;) {
        int x = dg[k], ch;
        if (x >= 16) { ch = x - 16; if (FD) ch = ch ? ch - 1 : 65533; k--; bytes += 1; }
        else if (k >= start + 1 && (x + 1) * BASE + dg[k - 1] + 1 - 17 <= 2047) { int y = (x + 1) * BASE + dg[k - 1] + 1 - 17; ch = FD ? y - 1 : y; k -= 2; bytes += 2; }
        else {
            if (k < start + 2) return -1;
            ch = char3ok(((x + 1) * BASE + dg[k - 1] + 1) * BASE + dg[k - 2] + 1); if (ch < 0) return -1;
            k -= 3; bytes += 3;
        }
        if (ch == 42 && prev == 47) return -1;
        prev = ch;
    }
    return bytes;
}
static bool simulate(const vector<double>& Q, int T, const vector<uint8_t>& V) {
    double R = 1, X = 0; size_t p = 0;
    for (int j = 0; j < N_DEC; j++) { while (R < T) { R *= BASE; X = X * BASE + (p < V.size() ? V[p] : 0); p++; }
        bool a = X < (R /= Q[j]); if (a != !D[j].b) return false; if (!a) { X -= floor(R) + 1; R *= Q[j] - 1; } }
    return true;
}
static int try_encode(const vector<double>& Q, int T, int rm, const vector<int>& TAIL, const int* HD, int HK) {
    double R = 1; vector<uint8_t> L; L.reserve(9800);
    auto addL = [&](uint64_t v) { int pos = (int)L.size() - 1; while (v && pos >= 0) { uint64_t s = L[pos] + v; L[pos] = s % BASE; v = s / BASE; pos--; } return v == 0; };
    for (int j = 0; j < N_DEC; j++) {
        while (R < T) { R *= BASE; L.push_back(0); }
        R /= Q[j]; if (D[j].b) { if (!addL((uint64_t)R + 1)) return -1; R *= Q[j] - 1; }
    }
    int Dn = (int)L.size(); if (Dn < 10) return -1;
    const int K = 6; uint64_t Llow = 0;
    for (int i = 0; i < K; i++) Llow = Llow * BASE + L[Dn - K + i];
    for (int tl = min((int)TAIL.size(), K); tl >= 0; tl--) {
        uint64_t tv = 0, M = 1;
        for (int i = 0; i < tl; i++) { tv = tv * BASE + TAIL[i]; M *= BASE; }
        uint64_t add = (tv + M - (Llow % M)) % M;
        if (add >= R) continue;
        vector<uint8_t> V = L; uint64_t c = add; int pos = Dn - 1;
        while (c && pos >= 0) { uint64_t s = V[pos] + c; V[pos] = s % BASE; c = s / BASE; pos--; }
        if (c) continue;
        bool okh = true; for (int q = 0; q < HK; q++) okh &= (V[q] == HD[q]);
        if (!okh) continue;
        int pb = check_pack(V, HK, Dn - tl);
        if (pb >= 0) { bool ok = simulate(Q, T, V); if (getenv("DBG")) printf("pack ok pb %d th %d O %d sim %d\n", pb, T, O3, ok); if (ok) return pb; }
    }
    return -1;
}
struct PreCol { double lnr[100]; double g[100]; };
int main(int argc, char** argv) {
    NTH = getenv("NTH") ? atoi(getenv("NTH")) : 7;
    string in = argv[1], outp = argv[2];
    double maxcost = argc > 3 ? atof(argv[3]) : 0.65;
    int code0_29 = getenv("CODE0") ? atoi(getenv("CODE0")) : 539;
    load_words(); string Y; State st0 = load_state(in, Y); build_decisions(Y); st0.m.K = BASE; st0.m.eps = -fabs(st0.m.eps);
    double base0 = eval_state(st0);
    double v00 = trace_exact(st0, 250, nullptr, nullptr);
    init_pats();
    const double V_MIN = (DIG('(') + DIG('$') / (double)BASE) / BASE, V_MAX = (DIG('(') + (DIG('z') + 1) / (double)BASE) / BASE;
    double V_MID = getenv("VMID") ? atof(getenv("VMID")) : 0.5 * (V_MIN + V_MAX);
    printf("INIT obj=%.4f (data=%.4f tp=%d) v0=%.6f BASE %d HK>=%d", base0 + st0.tp(), base0, st0.tp(), v00, BASE, HKMIN); if (0) printf("\n",
           base0 + st0.tp(), base0, st0.tp(), v00);
    fflush(stdout);

    State st = st0; double cur_d = base0, cur_v = v00;
    int n = (int)st.codes.size();
    for (int step = 0; step < 0; step++) {
        if (fabs(cur_v - V_MID) < 0.0012) break;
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
            if (prog < 0.001) continue;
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
    int DZ = getenv("DZ") ? atoi(getenv("DZ")) : 3;
    for (int j = 0; j < n; j++) for (int dz = -DZ; dz <= DZ; dz++) {
        int z = st.Z[j] + dz; if (!dz || z < 0 || z > 127 || bad_char(z)) continue;
        mv.push_back({1, j, z});
    }
    vector<double> mc(mv.size());
    run_par((int)mv.size(), [&](int k) { State s = apply(st, mv[k]); mc[k] = eval_state(s, false) - cur_d; });
    vector<int> ord(mv.size()); for (size_t k = 0; k < ord.size(); k++) ord[k] = (int)k;
    sort(ord.begin(), ord.end(), [&](int a, int b) { return mc[a] < mc[b]; });

    struct BaseSpec { double est; int n_mv; Mv m[5]; };
    vector<BaseSpec> bspecs;
    bspecs.push_back({0, 0, {}});
    int N1 = min((int)ord.size(), getenv("N1") ? atoi(getenv("N1")) : 400);
    int N2 = min((int)ord.size(), getenv("N2") ? atoi(getenv("N2")) : 380);
    int N3 = min((int)ord.size(), getenv("N3") ? atoi(getenv("N3")) : 300);
    int N4 = min((int)ord.size(), getenv("N4") ? atoi(getenv("N4")) : 220);
    int N5 = min((int)ord.size(), getenv("N5") ? atoi(getenv("N5")) : 110);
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
    double mc4 = maxcost * 0.95;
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
                if (x < N5 && y < N5 && z < N5 && u < N5 && bspecs.size() < 16000000) {
                    for (int v = u + 1; v < N5; v++) {
                        const Mv &Em = mv[ord[v]];
                        if (Em.t == 1 && ((A.t == 1 && A.a == Em.a) || (B.t == 1 && B.a == Em.a) || (C.t == 1 && C.a == Em.a) || (Dm.t == 1 && Dm.a == Em.a))) continue;
                        double c5 = c4 + mc[ord[v]]; if (c5 >= mc4) continue;
                        bspecs.push_back({c5, 5, {A, B, C, Dm, Em}});
                    }
                }
            }
        }
    }
    sort(bspecs.begin(), bspecs.end(), [](auto& a, auto& b) { return a.est < b.est; });
    size_t NB = getenv("NB") ? atoi(getenv("NB")) : 3000000;
    if (bspecs.size() > NB) bspecs.resize(NB);
    if (getenv("SKIP")) bspecs.erase(bspecs.begin(), bspecs.begin() + min(bspecs.size(), (size_t)atoi(getenv("SKIP"))));
    printf("%zu bases to scan for HEAD5/6/7 v3 (NTH=%d)\n", bspecs.size(), NTH); fflush(stdout);

    vector<double> epl = {0.013, 0.014, 0.015, 0.016};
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
                    double r = (C->n1[i] + a1) / (N0_of(st.m, z, C->n0[i]) + a0);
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
            if (!d.b) wd *= p; else { lo += wd * p; wd *= 1.0 - p; }
            double er = !d.b - p;
            for (int j = 0; j < n; j++) w[j] -= er * cols[j]->g[i] * ilr[j];
        }
        return lo;
    };

    vector<int> Ts = {
        10000, 20000, 30000, 40000, 50000, 60000, 70000, 80000, 90000,
        100000, 200000, 300000, 400000, 500000, 600000, 700000, 800000, 900000,
        1000000, 2000000, 3000000, 4000000, 5000000, 6000000, 7000000, 8000000, 9000000
    };
    vector<vector<int>> Ts_rms(Ts.size());
    for (size_t ti = 0; ti < Ts.size(); ti++) for (int r = 0; r < 1; r++) Ts_rms[ti].push_back(r);
    bool h6only = getenv("H6ONLY") && atoi(getenv("H6ONLY")) != 0;

    int DW = getenv("DW") ? atoi(getenv("DW")) : 28;
    int wlo_all = max(100, (int)st.m.w0d - DW);
    int whi_all = min(999, (int)st.m.w0d + DW);
    double inv_lo = 1.0 / wlo_all, inv_hi = 1.0 / whi_all;

    struct Cand { State s; double cost; int mhk; vector<tuple<int,int,int,char,char,char>> matches; };
    vector<Cand> cands; mutex mtx;
    auto t0 = chrono::steady_clock::now();
    atomic<int> tot_h5(0), tot_h6(0), tot_h7(0);

    run_par((int)bspecs.size(), [&](int bi) {
        State s = st;
        for (int q = 0; q < bspecs[bi].n_mv; q++) s = apply(s, bspecs[bi].m[q]);
        double lr = st.m.lrc;
        vector<double> Q220;
        for (size_t ei = 0; ei < epl.size(); ei++) {
            const PreCol* cols[64];
            for (int j = 0; j < n; j++) cols[j] = &pretab[ei][code2id[s.codes[j]]][s.Z[j]];
            double vlo = fast_v(cols, wlo_all, lr, 26);
            double vhi = fast_v(cols, whi_all, lr, 26);
            bool inc = vhi >= vlo;
            double vmin = inc ? vlo : vhi, vmax = inc ? vhi : vlo;
            double slope = (vhi - vlo) / (inv_hi - inv_lo);
            if (fabs(slope) < 1e-9) continue;
            auto est_w = [&](double target) {
                double iw = inv_lo + (target - vlo) / slope;
                if (iw <= 1e-6) return whi_all;
                int w = (int)llround(1.0 / iw);
                return max(wlo_all, min(whi_all, w));
            };
            vector<char> wok(1000, 0);
            for (int d0 = max(0, (int)((vmin - .002) * BASE)); d0 <= (int)((vmax + .002) * BASE) && d0 < BASE; d0++) {
                if (!is_ident_dig(d0)) continue;
                double a = (d0 + DIG(',') / (double)BASE) / BASE, b = a + 1. / BASE / BASE;
                if (b < vmin - .001 || a > vmax + .001) continue;
                int w1 = est_w(a), w2 = est_w(b);
                for (int w = max(wlo_all, min(w1, w2) - 4); w <= min(whi_all, max(w1, w2) + 4); w++) wok[w] = 1;
            }
            for (int w = wlo_all; w <= whi_all; w++) { if (!wok[w]) continue;
                double v = fast_v(cols, w, lr, 42);
                if (!coarse(v, 1.0e-5)) continue;
                double v2 = fast_v(cols, w, lr, 95);
                if (!coarse(v2, 3.5e-7)) continue;
                State t = s; t.m.w0d = w; t.m.lrc = lr; t.m.eps = -epl[ei];
                trace_exact(t, 220, &Q220, nullptr);
                vector<tuple<int,int,int,char,char,char>> ms;
                int mhk = 0;
                for (size_t ti = 0; ti < Ts.size(); ti++) {
                    int th = Ts[ti];
                    for (int rm : Ts_rms[ti]) {
                        char sch = 0, qch = 0;
                        int hk = check_int_prefix(Q220.data(), 220, th, rm, sch, qch);
                        if (hk) {
                            ms.push_back({th, rm, hk, sch, qch, KCH});
                            mhk = max(mhk, hk);
                            if (hk <= 5) tot_h5++; else if (hk == 6) tot_h6++; else tot_h7++;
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
    printf("%zu states with 100%%-live HEAD5/6/7 (H5=%d H6=%d H7=%d pairs) in %.1fs\n",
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

    run_par((int)cands.size(), [&](int k) {
        double best_b = 0;
        for (auto& m : cands[k].matches) {
            double b = get<2>(m);
            if (b > best_b) best_b = b;
        }
        cands[k].cost = eval_state(cands[k].s, false) + cands[k].s.tp() - best_b;
    });
    sort(cands.begin(), cands.end(), [](auto& a, auto& b) { return a.cost < b.cost; });
    int NC = getenv("NC") ? atoi(getenv("NC")) : 1500;
    if ((int)cands.size() > NC) cands.resize(NC);
    size_t tot_pairs = 0; for (auto& c : cands) tot_pairs += c.matches.size();
    if (getenv("EXPAND")) {   // reuse HK>=XHK heads: late-letter order changes that keep the first digits
        int XHK = getenv("XHK") ? atoi(getenv("XHK")) : 6, XN = atoi(getenv("EXPAND")); double XC = getenv("XC") ? atof(getenv("XC")) : 1.2, XT = getenv("XT") ? atof(getenv("XT")) : 1e9;
        vector<Cand> hs; for (auto& c : cands) { Cand h = c; h.matches.clear(); for (auto& m : c.matches) if (get<2>(m) >= XHK) h.matches.push_back(m); if (!h.matches.empty()) hs.push_back(h); }
        printf("EXPAND: %zu states with HK>=%d\n", hs.size(), XHK); fflush(stdout); if (hs.empty()) return 0;
        string Y0 = Ycur; auto setY = [&](const string& y) { CACHE.cnt.clear(); CACHE.cnt_lru.clear(); CACHE.ly.clear(); CACHE.ly_lru.clear(); build_decisions(y); };
        auto cost0 = [&](const string& y) { setY(y); double id; trace_exact(hs[0].s, N_DEC, nullptr, &id); return id; };
        auto keeps = [&](const Cand& h, vector<double>& q) { for (auto& [th, rm, hk, a, b, c] : h.matches) { char x = 0, y = 0; if (check_int_prefix(q.data(), 220, th, rm, x, y) >= XHK) return true; } return false; };
        double c0 = cost0(Y0); struct V { string y; double dc; int a, b; }; vector<V> vs{{Y0, 0, 99, -1}}, one;
        for (int i = 6; i < 26; i++) for (int j = i + 1; j < min(26, i + 5); j++) for (int kind = 0; kind < 3; kind++) {
            if (kind && j == i + 1) continue; string y = Y0; if (kind == 0) swap(y[i], y[j]); else if (kind == 1) rotate(y.begin() + i, y.begin() + i + 1, y.begin() + j + 1); else rotate(y.begin() + i, y.begin() + j, y.begin() + j + 1);
            setY(y); vector<double> q; bool any = false; for (auto& h : hs) { trace_exact(h.s, 220, &q, nullptr); if (keeps(h, q)) { any = true; break; } } if (!any) continue;
            double id; trace_exact(hs[0].s, N_DEC, nullptr, &id); if (id - c0 < XC) one.push_back({y, id - c0, i, j}); }
        sort(one.begin(), one.end(), [](auto& a, auto& b) { return a.dc < b.dc; }); vs.insert(vs.end(), one.begin(), one.end());
        for (size_t a = 0; a < one.size(); a++) for (size_t b = a + 1; b < one.size(); b++) if (one[a].b < one[b].a || one[b].b < one[a].a) if (one[a].dc + one[b].dc < XC) { string y = one[a].y; for (int i = one[b].a; i <= one[b].b; i++) y[i] = one[b].y[i]; vs.push_back({y, one[a].dc + one[b].dc, 0, 0}); }
        sort(vs.begin() + 1, vs.end(), [](auto& a, auto& b) { return a.dc < b.dc; }); if ((int)vs.size() > XN) vs.resize(XN);
        printf("%zu single moves keep a head, %zu orders to try, cheapest %.3f, last %.3f\n", one.size(), vs.size(), one.empty() ? 0. : one[0].dc, vs.back().dc); fflush(stdout);
        FILE* f = fopen(outp.c_str(), "w"); fprintf(f, "["); int nw = 0, best = 1 << 30; long tried = 0; auto t1 = chrono::steady_clock::now();
        for (auto& v : vs) { if (chrono::duration<double>(chrono::steady_clock::now() - t1).count() > XT) break; setY(v.y);
            for (auto& h : hs) { vector<double> Q; trace_exact(h.s, 220, &Q, nullptr); if (!keeps(h, Q)) continue; double ideal; trace_exact(h.s, N_DEC, &Q, &ideal);
                for (auto& [th, rm, hk0, s0, q0, k0] : h.matches) { char sch = 0, qch = 0; int hk = check_int_prefix(Q.data(), 220, th, rm, sch, qch); if (hk < XHK) continue; char kch = KCH;
                    int HD[8]; auto& P = PATS[hk - 4]; for (int q = 0; q < hk; q++) HD[q] = P[q] == -1 ? DIG(sch) : P[q] == -2 ? DIG(qch) : P[q] == -3 ? DIG(kch) : DIG(P[q]);
                    for (int o = 297; o > 292; o--) { O3 = o * 1000; tried++; int pb = try_encode(Q, th, rm, tail_digits(hk, sch, qch), HD, hk); if (pb < 0) continue;
                        int tot = code0_29 + h.s.tp() + pb; auto& m = h.s.m;
                        if (tot <= best) { printf("WIN total %d pb %d ideal %.3f HK %d th %d rm %s O %d dc %.3f tried %ld\n", tot, pb, ideal, hk, th, rm_str(rm), O3, v.dc, tried); fflush(stdout); }
                        if (tot > best) continue; best = tot;
                        fprintf(f, "%s{\"total\":%d,\"pb\":%d,\"ideal\":%.4f,\"th\":%d,\"rm\":%d,\"rmstr\":\"%s\",\"O\":%d,\"HK\":%d,\"sch\":\"%c\",\"qch\":\"%c\",\"kch\":\"%c\",\"Y\":\"%s\",\"a1c\":%g,\"lr\":%g,\"w0d\":%g,\"a0\":%g,\"eps\":%g,\"codes\":[", nw++ ? ",\n" : "", tot, pb, ideal, th, rm, rm_str(rm), O3, hk, sch, hk >= 5 ? qch : '-', hk == 7 ? kch : '-', v.y.c_str(), m.K, m.lrc, m.w0d, m.a0, fabs(m.eps));
                        for (size_t j = 0; j < h.s.codes.size(); j++) fprintf(f, "%s%d", j ? "," : "", h.s.codes[j]); fprintf(f, "],\"Z\":["); for (size_t j = 0; j < h.s.Z.size(); j++) fprintf(f, "%s%d", j ? "," : "", h.s.Z[j]); fprintf(f, "]}"); fflush(f); } } } }
        fprintf(f, "]\n"); fclose(f); printf("EXPAND done: %ld encodings, %d wins\n", tried, nw); return 0;
    }
    printf("Encoding top %zu states (%zu 100%%-live pairs; best eff %.4f, worst %.4f)...\n",
           cands.size(), tot_pairs, cands[0].cost, cands.back().cost);
    fflush(stdout);

    struct Win { int ci; int pb, th, rm, hk, var, O, code0; char sch, qch, kch; double ideal; };
    vector<Win> wins;
    atomic<int> best_tot(999999);
    run_par((int)cands.size(), [&](int k) {
        auto& cand = cands[k]; // flipped
        vector<double> Q; double ideal;
        trace_exact(cand.s, N_DEC, &Q, &ideal);
        int c0 = code0_29;
        for (auto& [th, rm, hk, sch, qch, kch] : cand.matches) {
            int HD[8]; { auto& P = PATS[hk - 4]; for (int q = 0; q < hk; q++) HD[q] = P[q] == -1 ? DIG(sch) : P[q] == -2 ? DIG(qch) : P[q] == -3 ? DIG(kch) : DIG(P[q]); }
            for (int var = 0; var < 5; var++) { O3 = 297000 - 1000 * var;
                auto TAIL = tail_digits(hk, sch, qch);
                int pb = try_encode(Q, th, rm, TAIL, HD, hk);
                if (pb >= 0) {
                    int tot = c0 + cand.s.tp() + pb;
                    lock_guard<mutex> g(mtx);
                    wins.push_back({k, pb, th, rm, hk, var, O3, c0, sch, qch, kch, ideal});
                    if (tot < best_tot.load()) {
                        best_tot.store(tot);
                        printf("  [LIVE BEST] total %d (code %d pb %d ideal %.3f) th %d rm %s HK %d var %d s='%c' q='%c' w0d %g eps %g\n",
                               tot, c0 + cand.s.tp(), pb, ideal, th, rm_str(rm), hk, var, sch, qch ? qch : '-', cand.s.m.w0d, cand.s.m.eps);
                        fflush(stdout);
                    }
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
        printf("  total %d (code %d pb %d ideal %.3f) th %d rm %s (%d) HK %d var %d s='%c' q='%c' w0d %g eps %g\n",
               code_b + w.pb, code_b, w.pb, w.ideal, w.th, rm_str(w.rm), w.rm, w.hk, w.var, w.sch, w.qch ? w.qch : '-', s.m.w0d, s.m.eps);
        fprintf(f, " {\"total\":%d,\"pb\":%d,\"ideal\":%.4f,\"th\":%d,\"rm\":%d,\"rmstr\":\"%s\",\"var\":%d,\"O\":%d,\"R0\":1,\"HK\":%d,\"sch\":\"%c\",\"qch\":\"%c\",\"kch\":\"%c\",\"Y\":\"%s\",\"a1c\":%g,\"lr\":%g,\"w0d\":%g,\"a0\":%g,\"eps\":%g,\"codes\":[",
                code_b + w.pb, w.pb, w.ideal, w.th, w.rm, rm_str(w.rm), w.var, w.O, w.hk, w.sch, w.qch ? w.qch : '-', w.hk == 7 ? w.kch : '-', Ycur.c_str(), s.m.K, s.m.lrc, s.m.w0d, s.m.a0, fabs(s.m.eps));
        for (size_t j = 0; j < s.codes.size(); j++) fprintf(f, "%s%d", j ? "," : "", s.codes[j]);
        fprintf(f, "],\"Z\":[");
        for (size_t j = 0; j < s.Z.size(); j++) fprintf(f, "%s%d", j ? "," : "", s.Z[j]);
        fprintf(f, "]}%s\n", i + 1 < no ? "," : "");
    }
    fprintf(f, "]\n"); fclose(f);
}
