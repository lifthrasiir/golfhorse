// 50x-faster binary-search HEAD3 steerer (O=29e4 [code0=531] + bonus O=3e5 [code0=530], 19 thresholds)
// Precomputes ln(r) and (r^eps - 1) for i=0..149 per (code, z) so binary search does ZERO pow() calls!
// usage: steer_h3 in.json out_wins.json [maxcost=0.65]
#include "../m/core.h"
#include <chrono>

static const int HK = 3, R0 = 1;
static const int HD[3] = {56, 63, 58}; // "(/*"
static const double LO = 56.0/144 + 63.0/(144.0*144) + 58.0/(144.0*144*144);
static const double HI = LO + 1.0/(144.0*144*144);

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

static vector<int> tail_digits() {
    string after = "*/s,k=0,q)=>";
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

static int try_encode(const vector<double>& Q, int T, const vector<int>& TAIL, int O) {
    uint32_t R = R0; vector<uint8_t> L; L.reserve(9800);
    auto addL = [&](uint64_t v) { int pos = (int)L.size() - 1; while (v && pos >= 0) { uint64_t s = L[pos] + v; L[pos] = s % 144; v = s / 144; pos--; } return v == 0; };
    for (int j = 0; j < N_DEC; j++) {
        while ((int)R < T) { R *= 144; L.push_back(0); }
        uint32_t y = (uint32_t)((double)R / Q[j]);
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

struct PreCol {
    double lnr[150];
    double g[150];
};

int main(int argc, char** argv) {
    NTH = getenv("NTH") ? atoi(getenv("NTH")) : 10;
    string in = argv[1], outp = argv[2];
    double maxcost = argc > 3 ? atof(argv[3]) : 0.65;
    int code0_29 = getenv("CODE0") ? atoi(getenv("CODE0")) : 531;
    load_words(); string Y; State st0 = load_state(in, Y); build_decisions(Y);
    double base0 = eval_state(st0);
    double v00 = trace_exact(st0, 150, nullptr, nullptr);
    printf("INIT obj=%.4f (data=%.4f tp=%d) v0=%.6f HEAD3=[%.7f,%.7f)\n",
           base0 + st0.tp(), base0, st0.tp(), v00, LO, HI);
    fflush(stdout);

    // Step 1: Greedily walk to a cheap anchor with |v0 - LO| < 0.004!
    State st = st0; double cur_d = base0, cur_v = v00;
    int n = (int)st.codes.size();
    for (int step = 0; step < 15; step++) {
        if (fabs(cur_v - LO) < 0.004) break;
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
            double prog = fabs(cur_v - LO) - fabs(mvs[k].v - LO);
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

    // Step 2: Score all single moves around anchor, build pairs + triples within maxcost!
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
    int N2 = min((int)ord.size(), getenv("N2") ? atoi(getenv("N2")) : 320);
    int N3 = min((int)ord.size(), getenv("N3") ? atoi(getenv("N3")) : 220);
    int N4 = min((int)ord.size(), getenv("N4") ? atoi(getenv("N4")) : 85);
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
    double maxcost4 = getenv("MC4") ? atof(getenv("MC4")) : maxcost * 0.75;
    for (int x = 0; x < N4; x++) for (int y = x + 1; y < N4; y++) {
        const Mv &A = mv[ord[x]], &B = mv[ord[y]];
        if (A.t == 1 && B.t == 1 && A.a == B.a) continue;
        double c2 = mc[ord[x]] + mc[ord[y]]; if (c2 >= maxcost4) continue;
        for (int z = y + 1; z < N4; z++) {
            const Mv &C = mv[ord[z]];
            if (C.t == 1 && ((A.t == 1 && A.a == C.a) || (B.t == 1 && B.a == C.a))) continue;
            double c3 = c2 + mc[ord[z]]; if (c3 >= maxcost4) continue;
            for (int u = z + 1; u < N4; u++) {
                const Mv &Dmv = mv[ord[u]];
                if (Dmv.t == 1 && ((A.t == 1 && A.a == Dmv.a) || (B.t == 1 && B.a == Dmv.a) || (C.t == 1 && C.a == Dmv.a))) continue;
                double c4 = c3 + mc[ord[u]]; if (c4 >= maxcost4) continue;
                bspecs.push_back({c4, 4, {A, B, C, Dmv}});
            }
        }
    }
    sort(bspecs.begin(), bspecs.end(), [](auto& a, auto& b) { return a.est < b.est; });
    size_t NB = getenv("NB") ? atoi(getenv("NB")) : 2000000;
    if (bspecs.size() > NB) bspecs.resize(NB);
    printf("%zu bases to binary-search for HEAD3\n", bspecs.size()); fflush(stdout);

    // Precompute PreCol[ei][ci][z] for all eps in epl, 30 codes in st, and all z in 0..127!
    vector<double> epl = {st.m.eps};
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
                for (int i = 0; i < 150; i++) {
                    double r = (C->n0[i] * I + a0) / (C->n1[i] + a1);
                    pc.lnr[i] = log(r);
                    pc.g[i] = pow(r, epl[ei]) - 1.0;
                }
            }
        }
    });

    // Ultra-fast ZERO-pow trace for Nlim <= 150!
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

    vector<double> lrl = {st.m.lrc};
    if (getenv("LRS")) { lrl.clear(); stringstream ss(getenv("LRS")); string tk; while (getline(ss, tk, ',')) lrl.push_back(stod(tk)); }
    int wlo_all = max(100, (int)st.m.w0d - (getenv("DW") ? atoi(getenv("DW")) : 90));
    int whi_all = min(999, (int)st.m.w0d + (getenv("DW") ? atoi(getenv("DW")) : 90));

    struct Hit { State s; double cost; };
    vector<Hit> hits; mutex mtx;
    auto t0 = chrono::steady_clock::now();
    run_par((int)bspecs.size(), [&](int bi) {
        State s = st;
        for (int q = 0; q < bspecs[bi].n_mv; q++) s = apply(s, bspecs[bi].m[q]);
        for (size_t ei = 0; ei < epl.size(); ei++) {
            const PreCol* cols[64];
            for (int j = 0; j < n; j++) cols[j] = &pretab[ei][code2id[s.codes[j]]][s.Z[j]];
            for (double lr : lrl) {
                double vlo = fast_v(cols, wlo_all, lr, 40);
                double vhi = fast_v(cols, whi_all, lr, 40);
                bool inc = vhi >= vlo;
                if ((inc && (LO < vlo - 0.002 || LO > vhi + 0.002)) || (!inc && (LO < vhi - 0.002 || LO > vlo + 0.002))) continue;
                int lo = wlo_all, hi = whi_all;
                while (hi - lo > 2) {
                    int mid = (lo + hi) / 2;
                    double vm = fast_v(cols, mid, lr, 40);
                    if (inc ? (vm < LO) : (vm > LO)) lo = mid; else hi = mid;
                }
                for (int w = max(wlo_all, lo - 2); w <= min(whi_all, hi + 2); w++) {
                    double v = fast_v(cols, w, lr, 150);
                    if (v >= LO - 2e-7 && v < HI + 2e-7) {
                        State t = s; t.m.w0d = w; t.m.lrc = lr; t.m.eps = epl[ei];
                        double ve = trace_exact(t, 150, nullptr, nullptr);
                        if (ve >= LO - 1e-9 && ve < HI + 1e-9) {
                            lock_guard<mutex> g(mtx); hits.push_back({t, 0});
                        }
                    }
                }
            }
        }
    });
    double dt = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
    printf("%zu raw HEAD3 window hits in %.1fs\n", hits.size(), dt); fflush(stdout);
    if (hits.empty()) return 0;
    // Deduplicate hits by (codes, Z, w0d, lrc)
    {
        auto hkey = [](const State& s) {
            uint64_t h = (uint64_t)s.m.w0d * 1000003ULL ^ (uint64_t)s.m.lrc * 7919ULL ^ (uint64_t)llround(s.m.eps * 100000) * 31337ULL;
            for (size_t i = 0; i < s.codes.size(); i++) h = h * 1315423911ULL ^ ((uint64_t)s.codes[i] << 8) ^ (uint64_t)s.Z[i];
            return h;
        };
        unordered_set<uint64_t> seen; vector<Hit> uniq; uniq.reserve(hits.size());
        for (auto& hit : hits) if (seen.insert(hkey(hit.s)).second) uniq.push_back(move(hit));
        hits.swap(uniq);
        printf("%zu unique HEAD3 window hits\n", hits.size()); fflush(stdout);
    }

    run_par((int)hits.size(), [&](int k) { hits[k].cost = eval_state(hits[k].s, false) + hits[k].s.tp(); });
    sort(hits.begin(), hits.end(), [](auto& a, auto& b) { return a.cost < b.cost; });
    int NH = getenv("NH") ? atoi(getenv("NH")) : 800;
    if ((int)hits.size() > NH) hits.resize(NH);
    printf("Top HEAD3 hit est cost: %.4f (tp %d), worst of %zu: %.4f\n",
           hits[0].cost, hits[0].s.tp(), hits.size(), hits.back().cost);
    fflush(stdout);

    auto TAIL = tail_digits();
    vector<int> Ts = {
        50000, 60000, 70000, 80000, 90000,
        100000, 200000, 300000, 400000, 500000, 600000, 700000, 800000, 900000,
        1000000, 2000000, 3000000, 4000000, 5000000, 6000000, 7000000, 8000000, 9000000, 10000000
    };
    struct Win { int h; int pb, th, O, code0; double ideal; };
    vector<Win> wins;
    run_par((int)hits.size(), [&](int k) {
        vector<double> Q; double ideal;
        trace_exact(hits[k].s, N_DEC, &Q, &ideal);
        for (int th : Ts) {
            int pb29 = try_encode(Q, th, TAIL, 290000);
            if (pb29 >= 0) { lock_guard<mutex> g(mtx); wins.push_back({k, pb29, th, 290000, code0_29, ideal}); }
            int pb30 = try_encode(Q, th, TAIL, 300000);
            if (pb30 >= 0) { lock_guard<mutex> g(mtx); wins.push_back({k, pb30, th, 300000, code0_29 - 1, ideal}); }
        }
    });
    sort(wins.begin(), wins.end(), [&](auto& a, auto& b) {
        int ta = a.code0 + a.pb + hits[a.h].s.tp(), tb = b.code0 + b.pb + hits[b.h].s.tp();
        return ta != tb ? ta < tb : a.ideal < b.ideal;
    });
    printf("%zu HEAD3 wins\n", wins.size());
    FILE* f = fopen(outp.c_str(), "w"); fprintf(f, "[\n");
    int no = min(getenv("NOUT") ? atoi(getenv("NOUT")) : 25, (int)wins.size());
    for (int i = 0; i < no; i++) {
        auto& w = wins[i]; auto& s = hits[w.h].s; int code_b = w.code0 + s.tp();
        printf("  total %d (code %d pb %d ideal %.3f) th %d O %d R0 %d HK %d w0d %g lr %g\n",
               code_b + w.pb, code_b, w.pb, w.ideal, w.th, w.O, R0, HK, s.m.w0d, s.m.lrc);
        fprintf(f, " {\"total\":%d,\"pb\":%d,\"ideal\":%.4f,\"th\":%d,\"O\":%d,\"R0\":%d,\"HK\":%d,\"Y\":\"%s\",\"a1c\":%g,\"lr\":%g,\"w0d\":%g,\"a0\":%g,\"eps\":%g,\"codes\":[",
                code_b + w.pb, w.pb, w.ideal, w.th, w.O, R0, HK, Ycur.c_str(), s.m.K, s.m.lrc, s.m.w0d, s.m.a0, s.m.eps);
        for (size_t j = 0; j < s.codes.size(); j++) fprintf(f, "%s%d", j ? "," : "", s.codes[j]);
        fprintf(f, "],\"Z\":[");
        for (size_t j = 0; j < s.Z.size(); j++) fprintf(f, "%s%d", j ? "," : "", s.Z[j]);
        fprintf(f, "]}%s\n", i + 1 < no ? "," : "");
    }
    fprintf(f, "]\n"); fclose(f);
}
