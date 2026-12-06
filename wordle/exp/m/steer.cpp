// R=i=1 steering + exact holed-3-byte encoder screen for a state (core.h model).
// usage: steer in.json out_wins.json [maxcost=0.8]   env: NTH, DK (K scan radius), DW (w0d scan radius), LRS ("2,3,4"), CODE (code bytes)
// The decoder reads `/*` of `F+0` as its first two digits, so the code value must lie in [LO, HI).
#include "core.h"
#include <chrono>

// HEAD3=1: `F(X=h=i='')` also reads the `(` (digit 56) as a leading digit
static const int HK = getenv("HEAD3") ? 3 : 2; static const int HD[3] = {getenv("HEAD3") ? 56 : 63, getenv("HEAD3") ? 63 : 58, 58};
static const double LO = HK == 3 ? 56.0 / 144 + 63.0 / (144.0 * 144) + 58.0 / (144.0 * 144 * 144) : 63.0 / 144.0 + 58.0 / (144.0 * 144.0), HI = LO + pow(144.0, -HK);

// exact double trace (JS order of operations), Nlim decisions: returns code-value interval low end
static double trace(const State& s, int Nlim, vector<double>* Q, double* ideal) {
    int n = (int)s.codes.size(); const MP& m = s.m;
    vector<shared_ptr<Cnt>> C; for (int c : s.codes) C.push_back(CACHE.get_cnt(c));
    double I[64], A1[64], A0[64];
    for (int j = 0; j < n; j++) { I[j] = I_of(m, s.Z[j]); A1[j] = A1_of(m, s.Z[j]); A0[j] = A0_of(m, j, s.Z[j]); }
    static thread_local double W[270][64]; bool init[270] = {}; static thread_local double W2[720][64]; for (int a = 0; a < 720; a++) for (int b = 0; b < 64; b++) W2[a][b] = 0;
    double lo = 0, wd = 1, nats = 0, r[64];
    if (Q) Q->resize(Nlim);
    for (int i = 0; i < Nlim; i++) {
        const Dec& d = D[i]; double* w = W[d.sk];
        if (!init[d.sk]) { init[d.sk] = true; for (int j = 0; j < n; j++) w[j] = (m.w0m == 2 ? j + 1 : j) / m.w0d; }
        double t = 1;
        for (int j = 0; j < n; j++) { r[j] = (C[j]->n0[i] * I[j] + A0[j]) / (C[j]->n1[i] + A1[j]); t *= pow(r[j], MIX2 ? w[j] + W2[d.sk2][j] : w[j]); }
        ++t;
        if (Q) (*Q)[i] = t;
        double p = 1 / t;
        if (d.b) wd *= p; else { lo += wd * p; wd *= 1 - p; }
        if (ideal) nats -= log(d.b ? p : 1 - p);
        for (int j = 0; j < n; j++) {
            double den = (m.lrm == 1 ? m.lrc : m.lrm == 2 ? m.lrc - j : m.lrc + j) + m.lrd * (d.depth - 4);
            double v = (d.b - 1 / t) * (pow(r[j], m.eps) - 1) / den; w[j] -= v; if (MIX2) W2[d.sk2][j] -= v * MIX2R;
        }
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
        else if (x <= 12 || (x == 13 && k >= start + 1 && dg[k - 1] < 48)) { if (k < start + 1) return -1; ch = 144 * x + dg[k - 1] + 128; k -= 2; bytes += 2; }
        else { if (k < start + 2) return -1; int v = ((x + 1) * 144 + dg[k - 1] + 1) * 144 + dg[k - 2] + 1; int t = v - O; if (t < 2048 || t >= 55296) return -1; ch = t; k -= 3; bytes += 3; }
        if (ch == 42 && prev == 47) return -1;
        prev = ch;
    }
    return bytes;
}
static int try_encode(const vector<double>& Q, int T, const vector<int>& TAIL, int O) {
    uint32_t R = 1; vector<uint8_t> L; L.reserve(9800);
    auto addL = [&](uint64_t v) { int pos = (int)L.size() - 1; while (v && pos >= 0) { uint64_t s = L[pos] + v; L[pos] = s % 144; v = s / 144; pos--; } return v == 0; };
    for (int j = 0; j < N_DEC; j++) {
        while ((int)R < T) { R *= 144; L.push_back(0); }
        uint32_t y = (uint32_t)((double)R / Q[j]);
        if (y < 1 || y >= R) return -1;
        if (D[j].b) R = y; else { if (!addL(y)) return -1; R -= y; }
    }
    int Dn = (int)L.size();
    if (Dn < 10) return -1; for (int q = 0; q < HK; q++) if (L[q] != HD[q]) return -1;
    const int K = 6; uint64_t Llow = 0;
    for (int i = 0; i < K; i++) Llow = Llow * 144 + L[Dn - K + i];
    for (int tl = min((int)TAIL.size(), K); tl >= 0; tl--) {
        uint64_t tv = 0, M = 1;
        for (int i = 0; i < tl; i++) { tv = tv * 144 + TAIL[i]; M *= 144; }
        uint64_t add = (tv + M - (Llow % M)) % M;
        if (add >= R) continue;
        vector<uint8_t> V = L; uint64_t c = add; int pos = Dn - 1;
        while (c && pos >= 0) { uint64_t s = V[pos] + c; V[pos] = s % 144; c = s / 144; pos--; }
        if (c) continue; { bool okh = true; for (int q = 0; q < HK; q++) okh &= V[q] == HD[q]; if (!okh) continue; }
        int pb = check_pack(V, HK, Dn - tl, O);
        if (pb >= 0) return pb;
    }
    return -1;
}

int main(int argc, char** argv) {
    if (getenv("NTH")) NTH = atoi(getenv("NTH"));
    string in = argv[1], outp = argv[2]; double maxcost = argc > 3 ? atof(argv[3]) : 0.8;
    int code0 = getenv("CODE0") ? atoi(getenv("CODE0")) : 532;   // code bytes without T and P
    load_words(); string Y; State st = load_state(in, Y); build_decisions(Y);
    double base = eval_state(st);
    double v0 = trace(st, 150, nullptr, nullptr);
    printf("base data %.4f tp %d obj %.4f v0 %.6f window [%.6f,%.6f)\n", base, st.tp(), base + st.tp(), v0, LO, HI); fflush(stdout);
    // bases: state, single swaps, single Z steps with small cost
    int n = (int)st.codes.size();
    struct Mv { int t, a, b; };   // t=0 swap a,b ; t=1 Z[a]=b
    auto apply = [&](State s, const Mv& m) { if (m.t == 0) { swap(s.codes[m.a], s.codes[m.b]); swap(s.Z[m.a], s.Z[m.b]); } else s.Z[m.a] = m.b; return s; };
    vector<Mv> mv;
    for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) mv.push_back({0, a, b});
    int DZ = getenv("DZ") ? atoi(getenv("DZ")) : 2;
    for (int j = 0; j < n; j++) for (int dz = -DZ; dz <= DZ; dz++) { int z = st.Z[j] + dz; if (!dz || z < 0 || z > 127 || bad_char(z)) continue; mv.push_back({1, j, z}); }
    vector<double> mc(mv.size());
    run_par((int)mv.size(), [&](int k) { State s = apply(st, mv[k]); mc[k] = eval_state(s, false) + s.tp() - base - st.tp(); });
    vector<int> ord(mv.size()); for (size_t k = 0; k < ord.size(); k++) ord[k] = (int)k;
    sort(ord.begin(), ord.end(), [&](int a, int b) { return mc[a] < mc[b]; });
    vector<pair<double, State>> bases;
    bases.push_back({0, st});
    for (int k : ord) if (mc[k] < maxcost) bases.push_back({mc[k], apply(st, mv[k])});
    int NP = getenv("NP") ? atoi(getenv("NP")) : 0;   // pairs of the NP cheapest moves (cost estimated as the sum)
    for (int x = 0; x < NP && x < (int)ord.size(); x++) for (int y = x + 1; y < NP && y < (int)ord.size(); y++) {
        const Mv &A = mv[ord[x]], &B = mv[ord[y]];
        if (A.t == 1 && B.t == 1 && A.a == B.a) continue;
        double c = mc[ord[x]] + mc[ord[y]]; if (c >= maxcost) continue;
        bases.push_back({c, apply(apply(st, A), B)});
    }
    sort(bases.begin(), bases.end(), [](auto& a, auto& b) { return a.first < b.first; });
    { size_t NB = getenv("NB") ? atoi(getenv("NB")) : 60; if (bases.size() > NB) bases.resize(NB); }
    printf("%zu bases\n", bases.size()); fflush(stdout);
    int DK = getenv("FIXK") ? 0 : getenv("DK") ? atoi(getenv("DK")) : 12, DW = getenv("DW") ? atoi(getenv("DW")) : 30;
    vector<double> lrs = {st.m.lrc};
    struct Hit { State s; double cost; };
    vector<Hit> hits; mutex mtx;
    run_par((int)bases.size(), [&](int bi) {
        State s = bases[bi].second;
        vector<double> lrl = {st.m.lrc}; if (getenv("LRS")) { lrl.clear(); stringstream ss(getenv("LRS")); string tk; while (getline(ss, tk, ',')) lrl.push_back(stod(tk)); }
        vector<double> epl = {st.m.eps}; if (getenv("EPSS")) { epl.clear(); stringstream ss(getenv("EPSS")); string tk; while (getline(ss, tk, ',')) epl.push_back(stod(tk)); }
        for (double ep : epl) for (double lr : lrl) for (int dk = -DK; dk <= DK; dk++) for (int dw = -DW; dw <= DW; dw++) {
            State t = s; t.m.K = st.m.K + dk; t.m.w0d = st.m.w0d + dw; t.m.lrc = lr; t.m.eps = ep;
            if (t.m.w0d < 100 || t.m.w0d > 999) continue;
            double v = trace(t, 40, nullptr, nullptr);
            if (getenv("VDBG")) { lock_guard<mutex> g(mtx); static double mn = 9, mx = -9; if (v < mn || v > mx) { mn = min(mn, v); mx = max(mx, v); fprintf(stderr, "v range %.5f %.5f (w0d %g lr %g)\n", mn, mx, t.m.w0d, t.m.lrc); } }
            if (fabs(v - LO) > 0.02) continue;
            v = trace(t, 150, nullptr, nullptr);
            if (v >= LO - 1e-9 && v < HI + 1e-9) { lock_guard<mutex> g(mtx); hits.push_back({t, 0}); }
        }
    });
    printf("%zu window hits\n", hits.size()); fflush(stdout);
    run_par((int)hits.size(), [&](int k) { hits[k].cost = eval_state(hits[k].s, false) + hits[k].s.tp(); });
    sort(hits.begin(), hits.end(), [](auto& a, auto& b) { return a.cost < b.cost; });
    int NH = getenv("NH") ? atoi(getenv("NH")) : 300;
    if ((int)hits.size() > NH) hits.resize(NH);
    auto TAIL = tail_digits();
    vector<int> Ts = {1000000, 2000000, 3000000, 4000000, 5000000, 6000000, 7000000, 8000000, 9000000, 10000000};
    struct Win { int h; int pb, th, O; double ideal; };
    vector<Win> wins;
    run_par((int)hits.size(), [&](int k) {
        vector<double> Q; double ideal;
        double v = trace(hits[k].s, N_DEC, &Q, &ideal);
        (void)v;
        for (int th : Ts) for (int O : {296000, 297000}) {
            int pb = try_encode(Q, th, TAIL, O);
            if (pb >= 0) { lock_guard<mutex> g(mtx); wins.push_back({k, pb, th, O, ideal}); }
        }
    });
    sort(wins.begin(), wins.end(), [&](auto& a, auto& b) { int ta = a.pb + hits[a.h].s.tp(), tb = b.pb + hits[b.h].s.tp(); return ta != tb ? ta < tb : a.ideal < b.ideal; });
    printf("%zu wins\n", wins.size());
    FILE* f = fopen(outp.c_str(), "w"); fprintf(f, "[\n");
    int no = min(20, (int)wins.size());
    for (int i = 0; i < no; i++) {
        auto& w = wins[i]; auto& s = hits[w.h].s; int code_b = code0 + s.tp();
        printf("  total %d (code %d pb %d ideal %.3f) th %d O %d K %g w0d %g lr %g\n", code_b + w.pb, code_b, w.pb, w.ideal, w.th, w.O, s.m.K, s.m.w0d, s.m.lrc);
        fprintf(f, " {\"total\":%d,\"pb\":%d,\"ideal\":%.4f,\"th\":%d,\"O\":%d,\"Y\":\"%s\",\"a1c\":%g,\"lr\":%g,\"w0d\":%g,\"a0\":%g,\"eps\":%g,\"a0m\":%d,\"a0o\":%g,\"a0d\":%g,\"lrd\":%g,\"lrm\":%d,\"w0m\":%d,\"codes\":[",
                code_b + w.pb, w.pb, w.ideal, w.th, w.O, Ycur.c_str(), s.m.K, s.m.lrc, s.m.w0d, s.m.a0, s.m.eps, s.m.a0m, s.m.a0o, s.m.a0d, s.m.lrd, s.m.lrm, s.m.w0m);
        for (size_t j = 0; j < s.codes.size(); j++) fprintf(f, "%s%d", j ? "," : "", s.codes[j]);
        fprintf(f, "],\"Z\":[");
        for (size_t j = 0; j < s.Z.size(); j++) fprintf(f, "%s%d", j ? "," : "", s.Z[j]);
        fprintf(f, "]}%s\n", i + 1 < no ? "," : "");
    }
    fprintf(f, "]\n"); fclose(f);
}
