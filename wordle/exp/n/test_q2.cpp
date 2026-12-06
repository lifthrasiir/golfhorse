#include "../m/core.h"

// Test:
// 1. Single-pass past rejected mass (NO 2nd pass! ~15 B code)
// 2. Two-pass Q[ci+1] + Q[0] + expected child count S = sum p_m + remaining sum S_rem
// 3. Re-tuning Z / w0d / lrc / K / alpha / beta on two-pass Q[ci+1]
// 4. Testing Q computed with `k=1` vs `k=0` features

struct NodeInfo { int depth; uint8_t pre_ex[26][10], pre_vc[26][10]; };
static vector<NodeInfo> NODES;
static vector<int> DEC_NODE;

static void build_nodes(const string& Y, int pre_k) {
    Ycur = Y;
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y[i]] = i;
    D.clear(); D.reserve(310000); NODES.clear(); NODES.reserve(13000); DEC_NODE.clear(); DEC_NODE.reserve(310000);
    function<void(string)> rec = [&](string s) {
        int nid = (int)NODES.size(); NODES.emplace_back();
        int d = (int)s.size(); NODES[nid].depth = d;
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci]; string sc = s + c;
            auto& ex = NODES[nid].pre_ex[ci]; auto& vc = NODES[nid].pre_vc[ci];
            ex[0] = ci; vc[0] = cls(ci);
            for (int p = 0; p < 4; p++) {
                int sp = p - (4 - d);
                if (sp < 0) { ex[1+p] = 26; vc[1+p] = cls(-1); }
                else { int ch = yidx[(unsigned char)s[sp]]; ex[1+p] = ch; vc[1+p] = cls(ch); }
            }
            ex[5] = 26; vc[5] = cls(-1);
            ex[6] = d == 4 ? 4 + ci : d; vc[6] = d == 4 ? cls(ci) : cls(-1);
            ex[7] = pre_k; vc[7] = 1;
            int dbl = 0; for (int u = 0; u + 1 < (int)sc.size(); u++) if (sc[u] == sc[u+1]) dbl = 1;
            ex[8] = dbl; vc[8] = 1; ex[9] = 0; vc[9] = 1;
        }
        int k = 0, q = -1;
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci]; string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            Dec dec; dec.depth = d; dec.k0 = (k == 0); dec.ci = ci; dec.b = b; dec.sk = d * 2 + dec.k0; dec.sk2 = 0;
            dec.ex[0] = ci; dec.vc[0] = cls(ci);
            for (int p = 0; p < 4; p++) {
                int sp = p - (4 - d);
                if (sp < 0) { dec.ex[1+p] = 26; dec.vc[1+p] = cls(-1); }
                else { int ch = yidx[(unsigned char)s[sp]]; dec.ex[1+p] = ch; dec.vc[1+p] = cls(ch); }
            }
            dec.ex[5] = q < 0 ? 26 : yidx[q]; dec.vc[5] = q < 0 ? cls(-1) : cls(yidx[q]);
            dec.ex[6] = d == 4 ? 4 + ci : d; dec.vc[6] = d == 4 ? cls(ci) : cls(-1);
            dec.ex[7] = k; dec.vc[7] = 1;
            int dbl = 0; for (int u = 0; u + 1 < (int)sc.size(); u++) if (sc[u] == sc[u+1]) dbl = 1;
            dec.ex[8] = dbl; dec.vc[8] = 1; dec.ex[9] = 0; dec.vc[9] = 1;
            D.push_back(dec); DEC_NODE.push_back(nid);
            if (b) { if (d < 4) rec(sc); k++; q = c; }
        }
    };
    rec(""); N_DEC = (int)D.size();
}

struct ColData { vector<float> ly, ly_pre; };
static ColData build_col_causal(int code, int z, double a0, const MP& m) {
    int dig[10], tmp = code; for (int i = 0; i < 10; i++) { dig[i] = tmp % 3; tmp /= 3; }
    double I = I_of(m, z), a1 = A1_of(m, z);
    ColData out; out.ly.resize(N_DEC); out.ly_pre.resize(NODES.size() * 26);
    uint32_t cap = 1 << 16, mask = cap - 1; int sz = 0, shift = 64 - 16;
    vector<uint64_t> keys(cap, UINT64_MAX); vector<uint32_t> c0(cap), c1(cap);
    auto key_of = [&](const uint8_t ex[10], const uint8_t vc[10]) -> uint64_t {
        uint64_t k = 0; for (int j = 0; j < 10; j++) { uint64_t v = dig[j] == 1 ? ex[j] : (dig[j] == 2 ? vc[j] : 0); k = (k << 5) | v; } return k;
    };
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i];
        if (d.ci == 0) {
            int nid = DEC_NODE[i]; const auto& nd = NODES[nid];
            for (int ci = 0; ci < 26; ci++) {
                uint64_t k = key_of(nd.pre_ex[ci], nd.pre_vc[ci]);
                uint32_t p = (uint32_t)((k * 11400714819323198485ULL) >> shift);
                while (keys[p] != UINT64_MAX && keys[p] != k) p = (p + 1) & mask;
                uint32_t n0 = keys[p] == UINT64_MAX ? 0 : c0[p], n1 = keys[p] == UINT64_MAX ? 0 : c1[p];
                out.ly_pre[nid * 26 + ci] = (float)(log(n0 * I + a0) - log(n1 + a1));
            }
        }
        uint64_t k = key_of(d.ex, d.vc);
        if (sz * 2 >= (int)cap) {
            uint32_t nc = cap * 2, nm = nc - 1; int nsh = shift - 1;
            vector<uint64_t> nk(nc, UINT64_MAX); vector<uint32_t> n0(nc), n1(nc);
            for (uint32_t a = 0; a < cap; a++) if (keys[a] != UINT64_MAX) {
                uint32_t p = (uint32_t)((keys[a] * 11400714819323198485ULL) >> nsh);
                while (nk[p] != UINT64_MAX) p = (p + 1) & nm;
                nk[p] = keys[a]; n0[p] = c0[a]; n1[p] = c1[a];
            }
            keys.swap(nk); c0.swap(n0); c1.swap(n1); cap = nc; mask = nm; shift = nsh;
        }
        uint32_t p = (uint32_t)((k * 11400714819323198485ULL) >> shift);
        while (keys[p] != UINT64_MAX && keys[p] != k) p = (p + 1) & mask;
        if (keys[p] == UINT64_MAX) { keys[p] = k; c0[p] = c1[p] = 0; sz++; }
        out.ly[i] = (float)(log(c0[p] * I + a0) - log(c1[p] + a1));
        if (d.b) c1[p]++; else c0[p]++;
    }
    return out;
}

int main() {
    NTH = 8; load_words();
    string Y; State st = load_state("wordle/exp/m/k3.json", Y);
    const MP& m = st.m; int n = (int)st.codes.size();
    const double e = m.eps, e2 = e*e/2, e3 = e*e*e/6, e4 = e2*e2/6, e5 = e4*e/5;
    double sc = INV_LN2 * INV_LOG2_144;

    // Part 1: Single-pass past rejected mass (NO 2nd pass!)
    build_nodes(Y, 0);
    vector<ColData> cols(n);
    run_par(n, [&](int j) { cols[j] = build_col_causal(st.codes[j], st.Z[j], A0_of(m, j, st.Z[j]), m); });

    printf("=== PART 1: SINGLE-PASS PAST REJECTED MASS (NO 2nd PASS) ===\n");
    for (double a : {0.0, -0.5, -0.3, -0.1, 0.1, 0.3, 0.5, 1.0}) {
        // Track U = prod_{m < ci} (1 - p_m) for node nid! (Wait: also track sum_{m < ci} p_m and sum_{m < ci} (b_m - p_m)!)
        for (int kind : {0, 1, 2}) {
            double W[10][64]; for (int s = 0; s < 10; s++) for (int j = 0; j < n; j++) W[s][j] = j / m.w0d;
            vector<double> acc(NODES.size(), kind == 0 ? 1.0 : 0.0);
            double nats = 0, ly[64];
            for (int i = 0; i < N_DEC; i++) {
                const Dec& d = D[i]; int nid = DEC_NODE[i]; double* w = W[d.sk];
                double lt = 0; for (int j = 0; j < n; j++) { ly[j] = cols[j].ly[i]; lt += w[j] * ly[j]; }
                if (kind == 0 && d.k0) lt += a * log(max(1e-9, acc[nid]));         // log prod_{m<ci} (1 - p_m)
                else if (kind == 1 && d.k0) lt += a * acc[nid];                    // sum_{m<ci} p_m (while k==0)
                else if (kind == 2) lt += a * acc[nid];                            // sum_{m<ci} (b_m - p_m) (ALL k!)
                double p = 1.0 / (1.0 + exp(lt));
                nats -= d.b ? log(p) : log1p(-p);
                double er = d.b ? 1 - p : -p;
                if (kind == 0) acc[nid] *= (1.0 - p);
                else if (kind == 1) acc[nid] += p;
                else acc[nid] += (d.b - p);
                for (int j = 0; j < n; j++) { double x = ly[j]; w[j] -= er * x * (e + x * (e2 + x * (e3 + x * (e4 + x * e5)))) / (m.lrc + j); }
            }
            double v = nats * sc;
            if (v < 9284.5 || a == 0.0) printf("  kind=%d a=%+.2f -> %.3f (delta=%+.2f)\n", kind, a, v, v - 9284.893);
        }
    }

    printf("\n=== PART 2: TWO-PASS Q[ci+1] + Q[0] + S (sum p_m) + TEMP tau ===\n");
    for (int pre_k : {0, 1}) {
        if (pre_k == 1) {
            build_nodes(Y, 1);
            run_par(n, [&](int j) { cols[j] = build_col_causal(st.codes[j], st.Z[j], A0_of(m, j, st.Z[j]), m); });
        }
        for (double tau : {0.8, 1.0, 1.2}) {
            for (double beta : {0.9, 0.95, 0.98, 1.0}) {
                for (double alpha : {0.7, 0.85, 1.0}) {
                    for (double g_k1 : {0.0, 0.3, -0.3}) { // effect of log(Q[0]) on k>0!
                        double W[10][64]; for (int s = 0; s < 10; s++) for (int j = 0; j < n; j++) W[s][j] = j / m.w0d;
                        double nats = 0, ly[64];
                        vector<array<double, 27>> Qarr(NODES.size());
                        for (int i = 0; i < N_DEC; i++) {
                            const Dec& d = D[i]; int nid = DEC_NODE[i];
                            if (d.ci == 0) {
                                double* qw = W[d.depth * 2 + 0];
                                double pm[26];
                                for (int ci = 0; ci < 26; ci++) {
                                    double lt = 0; int off = nid * 26 + ci;
                                    for (int j = 0; j < n; j++) lt += qw[j] * cols[j].ly_pre[off];
                                    pm[ci] = 1.0 / (1.0 + exp(lt * tau));
                                }
                                auto& Q = Qarr[nid]; Q[26] = 1.0;
                                for (int ci = 25; ci >= 0; ci--) Q[ci] = Q[ci + 1] * (1.0 - pm[ci]);
                            }
                            double* w = W[d.sk]; double lt = 0;
                            for (int j = 0; j < n; j++) { ly[j] = cols[j].ly[i]; lt += w[j] * ly[j]; }
                            if (d.k0) lt += alpha * log(max(1e-9, 1.0 - beta * Qarr[nid][d.ci + 1]));
                            else if (g_k1 != 0.0) lt += g_k1 * log(max(1e-9, Qarr[nid][0]));
                            double p = 1.0 / (1.0 + exp(lt));
                            nats -= d.b ? log(p) : log1p(-p);
                            double er = d.b ? 1 - p : -p;
                            for (int j = 0; j < n; j++) { double x = ly[j]; w[j] -= er * x * (e + x * (e2 + x * (e3 + x * (e4 + x * e5)))) / (m.lrc + j); }
                        }
                        double v = nats * sc;
                        if (v < 9253.5) printf("  pre_k=%d tau=%.1f beta=%.2f alpha=%.2f gk1=%+.1f -> %.3f (delta=%+.2f)\n",
                                               pre_k, tau, beta, alpha, g_k1, v, v - 9284.893);
                    }
                }
            }
        }
    }
}
