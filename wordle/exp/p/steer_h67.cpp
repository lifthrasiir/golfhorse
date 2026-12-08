// 10-Thread Multi-Anchor Laser-Focused HEAD6/HEAD7 Hunter (for 9892 / 9891 B)!
// - Drops HEAD5 from coarse filter (~3x faster Stage 2!)
// - Scans multiple distinct cheap anchors inside [0.3914, 0.3956] (all ideal <= 9282.85!)
// - Uses all 100%-live rounding modes (|0..|9, |k, |z, |B, ^1..^9, ^k) + 2 tail variants
// - Prints [LIVE BEST] immediately on every win!
// usage: steer_h67 in.json out_wins.json [maxcost=0.38] [n_anchors=3]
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

static inline uint32_t apply_rm(uint32_t y, int rm, uint32_t kv, uint32_t zv) {
    if (rm <= 9) return y | (uint32_t)rm;
    if (rm <= 18) return y ^ (uint32_t)(rm - 9);
    if (rm == 19) return y | kv;
    if (rm == 20) return y ^ kv;
    if (rm == 21) return y | 144u;
    return y | zv;
}

static const char* rm_str(int rm) {
    static const char* S[25] = {
        "|0","|1","|2","|3","|4","|5","|6","|7","|8","|9",
        "^1","^2","^3","^4","^5","^6","^7","^8","^9",
        "|k","^k","|B","^B","|z","^z"
    };
    return S[rm];
}

static vector<int> live_rms(int T) {
    vector<int> out = {1,2,3,4,5,6,7,8,9};
    if (T >= 50000) { out.push_back(19); out.push_back(23); }
    if (T >= 500000) out.push_back(21);
    if (T >= 3000000) { out.push_back(0); out.push_back(20); for (int r = 10; r <= 14; r++) out.push_back(r); }
    if (T >= 6000000) { for (int r = 15; r <= 17; r++) out.push_back(r); }
    if (T >= 10000000) out.push_back(18);
    return out;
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

static int check_int_prefix67(const double* Q, int Nlim, int T, int rm, uint32_t zv, char& sch, char& qch) {
    uint32_t R = 1;
    uint8_t L[128]; int Ln = 0;
    for (int j = 0; j < Nlim; j++) {
        while ((int)R < T) { R *= 144; L[Ln++] = 0; }
        uint32_t y = apply_rm((uint32_t)((double)R / Q[j]), rm, D[j].ex[7], zv);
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
    if (Ln < 9 || L[0] != 56 || !is_ident_dig(L[1]) || L[2] != 60 || L[3] == L[1] || !is_ident_dig(L[3])) return 0;
    if (L[4] == 63 && L[5] == 58) { sch = (char)(L[1] - 16); qch = (char)(L[3] - 16); return 6; }
    if (L[4] == 60 && L[5] == 63 && L[6] == 58) { sch = (char)(L[1] - 16); qch = (char)(L[3] - 16); return 7; }
    return 0;
}

static vector<int> tail_digits_for(int hk, char sch, char qch, int var) {
    char kch = 'k';
    string after;
    if (hk == 6) {
        if (var == 0) {
            if (sch == 'k' || qch == 'k')
                kch = (sch != 's' && qch != 's') ? 's' : ((sch != 'q' && qch != 'q') ? 'q' : 'a');
            after = string("*/,") + kch + "=0)=>{";
        } else {
            char qc = 'q';
            if (sch == 'q' || qch == 'q')
                qc = (sch != 's' && qch != 's') ? 's' : ((sch != 'k' && qch != 'k') ? 'k' : 'a');
            after = string("*/=0,") + qc + ")=>{";
        }
    } else {
        if (sch == 'k' || qch == 'k')
            kch = (sch != 's' && qch != 's') ? 's' : ((sch != 'q' && qch != 'q') ? 'q' : 'a');
        after = string("*/") + kch + "=0)=>{";
    }
    vector<int> out;
    for (unsigned char c : after) { int h = c + 17; while (h > 0) { h--; out.push_back(h % 144); h /= 144; } }
    return out;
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

static int try_encode(const vector<double>& Q, int T, int rm, uint32_t zv, const vector<int>& TAIL, int O, const int* HD, int HK) {
    uint32_t R = 1; vector<uint8_t> L; L.reserve(9800);
    auto addL = [&](uint64_t v) { int pos = (int)L.size() - 1; while (v && pos >= 0) { uint64_t s = L[pos] + v; L[pos] = s % 144; v = s / 144; pos--; } return v == 0; };
    for (int j = 0; j < N_DEC; j++) {
        while ((int)R < T) { R *= 144; L.push_back(0); }
        uint32_t y = apply_rm((uint32_t)((double)R / Q[j]), rm, D[j].ex[7], zv);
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

// ONLY HEAD6/HEAD7 coarse check (drops HEAD5 -> ~3x fewer trace_exact(220) calls!)
static bool coarse67(double v, double tol) {
    if (v < V_MIN - tol || v > V_MAX + tol) return false;
    double x = v * 144.0;
    int d0 = (int)floor(x);
    if (d0 != 56) return false;
    int d1 = (int)floor((x - d0) * 144.0);
    for (int dd1 = d1 - 1; dd1 <= d1 + 1; dd1++) {
        if (!is_ident_dig(dd1)) continue;
        double base = 56 * INV144 + dd1 * INV144_2 + 60 * INV144_3;
        if (v < base - tol || v > base + INV144_3 + tol) continue;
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
    NTH = getenv("NTH") ? atoi(getenv("NTH")) : 10;
    string in = argv[1], outp = argv[2];
    double maxcost = argc > 3 ? atof(argv[3]) : 0.36;
    int n_anc = argc > 4 ? atoi(argv[4]) : 3;
    int code0_29 = getenv("CODE0") ? atoi(getenv("CODE0")) : 530;
    load_words(); string Y; State st0 = load_state(in, Y); build_decisions(Y);
    double base0 = eval_state(st0);
    double v00 = trace_exact(st0, 250, nullptr, nullptr);
    double V_MID = 0.5 * (V_MIN + V_MAX);
    int n = (int)st0.codes.size();
    printf("INIT obj=%.4f (data=%.4f tp=%d) v0=%.6f MULTI-ANCHOR HEAD6/7 LASER (NTH=%d, n_anc=%d)\n",
           base0 + st0.tp(), base0, st0.tp(), v00, NTH, n_anc);
    fflush(stdout);

    // Find top distinct cheap 2-step anchors inside [V_MIN-0.0005, V_MAX+0.0005]!
    struct Mv { int t, a, b; };
    auto apply = [&](State s, const Mv& m) {
        if (m.t == 0) { swap(s.codes[m.a], s.codes[m.b]); swap(s.Z[m.a], s.Z[m.b]); }
        else s.Z[m.a] = m.b;
        return s;
    };
    vector<State> anchors;
    {
        // Step 1: pick best 1-move stepping toward V_MID
        vector<Mv> m1;
        for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) m1.push_back({0, a, b});
        for (int j = 0; j < n; j++) for (int dz : {-2,-1,1,2}) {
            int nz = st0.Z[j] + dz; if (nz >= 0 && nz < 128 && !bad_char(nz)) m1.push_back({1, j, nz});
        }
        vector<double> c1(m1.size()), v1(m1.size());
        run_par((int)m1.size(), [&](int k) {
            State s = apply(st0, m1[k]);
            v1[k] = trace_exact(s, 150, nullptr, nullptr);
            c1[k] = eval_state(s, false) - base0;
        });
        // Pick top distinct 1-moves that make progress toward V_MID at low cost, deduplicating final anchors!
        auto skey = [](const State& s) {
            uint64_t h = 0;
            for (size_t i = 0; i < s.codes.size(); i++) h = h * 1315423911ULL ^ ((uint64_t)s.codes[i] << 8) ^ (uint64_t)s.Z[i];
            return h;
        };
        unordered_set<uint64_t> aseen;
        vector<int> o1;
        for (int k = 0; k < (int)m1.size(); k++)
            if (fabs(v00 - V_MID) - fabs(v1[k] - V_MID) > 0.002 && c1[k] < 0.12) o1.push_back(k);
        sort(o1.begin(), o1.end(), [&](int a, int b) { return c1[a] < c1[b]; });
        for (size_t idx = 0; idx < o1.size() && (int)anchors.size() < n_anc; idx++) {
            State s = apply(st0, m1[o1[idx]]);
            double cur_v = v1[o1[idx]], cur_d = base0 + c1[o1[idx]];
            for (int step = 0; step < 5 && fabs(cur_v - V_MID) >= 0.0014; step++) {
                vector<double> cc(m1.size()), vv(m1.size());
                run_par((int)m1.size(), [&](int k) {
                    State t = apply(s, m1[k]);
                    vv[k] = trace_exact(t, 150, nullptr, nullptr);
                    cc[k] = eval_state(t, false) - base0;
                });
                int best = -1; double bsc = 1e18;
                for (int k = 0; k < (int)m1.size(); k++) {
                    double prog = fabs(cur_v - V_MID) - fabs(vv[k] - V_MID);
                    if (prog < 0.001) continue;
                    double sc = max(0.0, cc[k] - (cur_d - base0)) / prog;
                    if (sc < bsc) { bsc = sc; best = k; }
                }
                if (best < 0) break;
                s = apply(s, m1[best]); cur_v = vv[best]; cur_d = base0 + cc[best];
            }
            if (aseen.insert(skey(s)).second) {
                printf("  Anchor %zu: data=%.4f (%+.4f) v0=%.6f\n", anchors.size(), cur_d, cur_d - base0, cur_v);
                anchors.push_back(s);
            }
        }
        fflush(stdout);
    }

    vector<int> Ts = {
        20000, 30000, 40000, 50000, 60000, 70000, 80000, 90000,
        100000, 200000, 300000, 400000, 500000, 600000, 700000, 800000, 900000,
        1000000, 2000000, 3000000, 4000000, 5000000, 6000000, 7000000, 8000000, 9000000, 10000000
    };
    vector<vector<int>> Ts_rms(Ts.size());
    for (size_t ti = 0; ti < Ts.size(); ti++) Ts_rms[ti] = live_rms(Ts[ti]);

    struct Cand { State s; double cost; int mhk; vector<tuple<int,int,int,char,char>> matches; };
    vector<Cand> cands; mutex mtx;
    atomic<int> tot_h6(0), tot_h7(0);
    size_t NB = getenv("NB") ? atoi(getenv("NB")) : 7000000;
    int DW = getenv("DW") ? atoi(getenv("DW")) : 18;
    double ep = 0.014;

    unordered_map<int, int> code2id;
    for (int j = 0; j < n; j++) code2id[st0.codes[j]] = j;
    vector<vector<PreCol>> pretab(n, vector<PreCol>(128));
    run_par(n, [&](int ci) {
        auto C = CACHE.get_cnt(st0.codes[ci]);
        for (int z = 0; z < 128; z++) {
            if (bad_char(z)) continue;
            double I = I_of(st0.m, z), a1 = A1_of(st0.m, z), a0 = st0.m.a0;
            auto& pc = pretab[ci][z];
            for (int i = 0; i < 100; i++) {
                double r = (C->n0[i] * I + a0) / (C->n1[i] + a1);
                pc.lnr[i] = log(r);
                pc.g[i] = pow(r, ep) - 1.0;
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

    auto t0 = chrono::steady_clock::now();
    for (size_t ai = 0; ai < anchors.size(); ai++) {
        State st = anchors[ai];
        double cur_d = eval_state(st, false);
        vector<Mv> mv;
        for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) mv.push_back({0, a, b});
        for (int j = 0; j < n; j++) for (int dz : {-3,-2,-1,1,2,3}) {
            int z = st.Z[j] + dz; if (z < 0 || z > 127 || bad_char(z)) continue;
            mv.push_back({1, j, z});
        }
        vector<double> mc(mv.size());
        run_par((int)mv.size(), [&](int k) { State s = apply(st, mv[k]); mc[k] = eval_state(s, false) - cur_d; });
        vector<int> ord(mv.size()); for (size_t k = 0; k < ord.size(); k++) ord[k] = (int)k;
        sort(ord.begin(), ord.end(), [&](int a, int b) { return mc[a] < mc[b]; });

        struct BaseSpec { double est; int n_mv; Mv m[5]; };
        vector<BaseSpec> bspecs;
        bspecs.reserve(min((size_t)12000000, NB * 2));
        bspecs.push_back({0, 0, {}});
        int N1 = min((int)ord.size(), 350), N2 = min((int)ord.size(), 320), N3 = min((int)ord.size(), 260), N4 = min((int)ord.size(), 200), N5 = min((int)ord.size(), 105);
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
        for (int x = 0; x < N4; x++) for (int y = x + 1; y < N4; y++) {
            const Mv &A = mv[ord[x]], &B = mv[ord[y]];
            if (A.t == 1 && B.t == 1 && A.a == B.a) continue;
            double c2 = mc[ord[x]] + mc[ord[y]]; if (c2 >= maxcost) continue;
            for (int z = y + 1; z < N4; z++) {
                const Mv &C = mv[ord[z]];
                if (C.t == 1 && ((A.t == 1 && A.a == C.a) || (B.t == 1 && B.a == C.a))) continue;
                double c3 = c2 + mc[ord[z]]; if (c3 >= maxcost) continue;
                for (int u = z + 1; u < N4; u++) {
                    const Mv &Dm = mv[ord[u]];
                    if (Dm.t == 1 && ((A.t == 1 && A.a == Dm.a) || (B.t == 1 && B.a == Dm.a) || (C.t == 1 && C.a == Dm.a))) continue;
                    double c4 = c3 + mc[ord[u]]; if (c4 >= maxcost) continue;
                    bspecs.push_back({c4, 4, {A, B, C, Dm}});
                    if (x < N5 && y < N5 && z < N5 && u < N5 && bspecs.size() < 12000000) {
                        for (int v = u + 1; v < N5; v++) {
                            const Mv &Em = mv[ord[v]];
                            if (Em.t == 1 && ((A.t == 1 && A.a == Em.a) || (B.t == 1 && B.a == Em.a) || (C.t == 1 && C.a == Em.a) || (Dm.t == 1 && Dm.a == Em.a))) continue;
                            double c5 = c4 + mc[ord[v]]; if (c5 >= maxcost) continue;
                            bspecs.push_back({c5, 5, {A, B, C, Dm, Em}});
                        }
                    }
                }
            }
        }
        sort(bspecs.begin(), bspecs.end(), [](auto& a, auto& b) { return a.est < b.est; });
        if (bspecs.size() > NB) bspecs.resize(NB);
        printf("Anchor %zu: scanning %zu bases (maxest %.3f)...\n", ai, bspecs.size(), bspecs.back().est); fflush(stdout);

        int wlo_all = max(100, (int)st.m.w0d - DW), whi_all = min(999, (int)st.m.w0d + DW);
        double inv_lo = 1.0 / wlo_all, inv_hi = 1.0 / whi_all;

        run_par((int)bspecs.size(), [&](int bi) {
            State s = st;
            for (int q = 0; q < bspecs[bi].n_mv; q++) s = apply(s, bspecs[bi].m[q]);
            double lr = st.m.lrc;
            uint32_t zv = (uint32_t)s.Z[n - 1];
            const PreCol* cols[64];
            for (int j = 0; j < n; j++) cols[j] = &pretab[code2id[s.codes[j]]][s.Z[j]];
            double vlo = fast_v(cols, wlo_all, lr, 26);
            double vhi = fast_v(cols, whi_all, lr, 26);
            bool inc = vhi >= vlo;
            double vmin = inc ? vlo : vhi, vmax = inc ? vhi : vlo;
            if (V_MAX < vmin - 0.002 || V_MIN > vmax + 0.002) return;

            double slope = (vhi - vlo) / (inv_hi - inv_lo);
            if (fabs(slope) < 1e-9) return;
            auto est_w = [&](double target) {
                double iw = inv_lo + (target - vlo) / slope;
                if (iw <= 1e-6) return whi_all;
                int w = (int)llround(1.0 / iw);
                return max(wlo_all, min(whi_all, w));
            };
            int w1 = est_w(V_MIN), w2 = est_w(V_MAX);
            int wA = max(wlo_all, min(w1, w2) - 4);
            int wB = min(whi_all, max(w1, w2) + 4);
            vector<double> Q220;
            for (int w = wA; w <= wB; w++) {
                double v = fast_v(cols, w, lr, 42);
                if (!coarse67(v, 1.0e-5)) continue;
                double v2 = fast_v(cols, w, lr, 95);
                if (!coarse67(v2, 3.5e-7)) continue;
                State t = s; t.m.w0d = w; t.m.lrc = lr; t.m.eps = ep;
                trace_exact(t, 220, &Q220, nullptr);
                vector<tuple<int,int,int,char,char>> ms;
                int mhk = 0;
                for (size_t ti = 0; ti < Ts.size(); ti++) {
                    int th = Ts[ti];
                    for (int rm : Ts_rms[ti]) {
                        char sch = 0, qch = 0;
                        int hk = check_int_prefix67(Q220.data(), 220, th, rm, zv, sch, qch);
                        if (hk) {
                            ms.push_back({th, rm, hk, sch, qch});
                            mhk = max(mhk, hk);
                            if (hk == 6) tot_h6++; else tot_h7++;
                        }
                    }
                }
                if (!ms.empty()) {
                    lock_guard<mutex> g(mtx);
                    cands.push_back({t, 0, mhk, std::move(ms)});
                }
            }
        });
        double dt = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
        printf("  after anchor %zu: %zu raw states (H6=%d H7=%d pairs) in %.1fs\n",
               ai, cands.size(), tot_h6.load(), tot_h7.load(), dt);
        fflush(stdout);
    }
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
        printf("%zu unique HEAD6/7 states\n", cands.size()); fflush(stdout);
    }

    run_par((int)cands.size(), [&](int k) {
        cands[k].cost = eval_state(cands[k].s, false) + cands[k].s.tp() - (cands[k].mhk - 6);
    });
    sort(cands.begin(), cands.end(), [](auto& a, auto& b) { return a.cost < b.cost; });
    size_t tot_pairs = 0; for (auto& c : cands) tot_pairs += c.matches.size();
    printf("Encoding ALL %zu states (%zu 100%%-live H6/7 pairs; best eff %.4f, worst %.4f)...\n",
           cands.size(), tot_pairs, cands[0].cost, cands.back().cost);
    fflush(stdout);

    struct Win { int ci; int pb, th, rm, hk, var, O, code0; char sch, qch; double ideal; };
    vector<Win> wins;
    atomic<int> best_tot(999999);
    run_par((int)cands.size(), [&](int k) {
        auto& cand = cands[k];
        vector<double> Q; double ideal;
        trace_exact(cand.s, N_DEC, &Q, &ideal);
        int c0 = code0_29 + (cand.s.m.w0d == 144 ? -2 : 0);
        uint32_t zv = (uint32_t)cand.s.Z[n - 1];
        for (auto& [th, rm, hk, sch, qch] : cand.matches) {
            int HD[7];
            if (hk == 6) { HD[0]=56; HD[1]=sch+16; HD[2]=60; HD[3]=qch+16; HD[4]=63; HD[5]=58; }
            else { HD[0]=56; HD[1]=sch+16; HD[2]=60; HD[3]=qch+16; HD[4]=60; HD[5]=63; HD[6]=58; }
            int nvar = (hk == 6) ? 2 : 1;
            for (int var = 0; var < nvar; var++) {
                auto TAIL = tail_digits_for(hk, sch, qch, var);
                int pb = try_encode(Q, th, rm, zv, TAIL, 290000, HD, hk);
                if (pb >= 0) {
                    int tot = c0 + cand.s.tp() + pb;
                    lock_guard<mutex> g(mtx);
                    wins.push_back({k, pb, th, rm, hk, var, 290000, c0, sch, qch, ideal});
                    if (tot < best_tot.load()) {
                        best_tot.store(tot);
                        printf("  [LIVE BEST] total %d (code %d pb %d ideal %.3f) th %d rm %s HK %d var %d s='%c' q='%c' w0d %g eps %g\n",
                               tot, c0 + cand.s.tp(), pb, ideal, th, rm_str(rm), hk, var, sch, qch ? qch : '-', cand.s.m.w0d, cand.s.m.eps);
                        fflush(stdout);
                    }
                    break;
                }
            }
        }
    });
    sort(wins.begin(), wins.end(), [&](auto& a, auto& b) {
        int ta = a.code0 + a.pb + cands[a.ci].s.tp(), tb = b.code0 + b.pb + cands[b.ci].s.tp();
        return ta != tb ? ta < tb : a.ideal < b.ideal;
    });
    printf("%zu EXACT HEAD6/7 WINS!\n", wins.size());
    FILE* f = fopen(outp.c_str(), "w"); fprintf(f, "[\n");
    int no = min(50, (int)wins.size());
    for (int i = 0; i < no; i++) {
        auto& w = wins[i]; auto& s = cands[w.ci].s; int code_b = w.code0 + s.tp();
        printf("  total %d (code %d pb %d ideal %.3f) th %d rm %s (%d) HK %d var %d s='%c' q='%c' w0d %g eps %g\n",
               code_b + w.pb, code_b, w.pb, w.ideal, w.th, rm_str(w.rm), w.rm, w.hk, w.var, w.sch, w.qch ? w.qch : '-', s.m.w0d, s.m.eps);
        fprintf(f, " {\"total\":%d,\"pb\":%d,\"ideal\":%.4f,\"th\":%d,\"rm\":%d,\"rmstr\":\"%s\",\"var\":%d,\"O\":%d,\"R0\":1,\"HK\":%d,\"sch\":\"%c\",\"qch\":\"%c\",\"Y\":\"%s\",\"a1c\":%g,\"lr\":%g,\"w0d\":%g,\"a0\":%g,\"eps\":%g,\"codes\":[",
                code_b + w.pb, w.pb, w.ideal, w.th, w.rm, rm_str(w.rm), w.var, w.O, w.hk, w.sch, w.qch ? w.qch : '-', Ycur.c_str(), s.m.K, s.m.lrc, s.m.w0d, s.m.a0, s.m.eps);
        for (size_t j = 0; j < s.codes.size(); j++) fprintf(f, "%s%d", j ? "," : "", s.codes[j]);
        fprintf(f, "],\"Z\":[");
        for (size_t j = 0; j < s.Z.size(); j++) fprintf(f, "%s%d", j ? "," : "", s.Z[j]);
        fprintf(f, "]}%s\n", i + 1 < no ? "," : "");
    }
    fprintf(f, "]\n"); fclose(f);
}
