#include "../m/core.h"

// 100% CAUSAL, ZERO-LEAKAGE fast test of at-least-one-child conditioning!
// In DFS, every node nid has a start decision index `start_dec[nid]` (where ci=0 is evaluated).
// At `start_dec[nid]`, NONE of node nid's 26 decisions or child subtrees have happened yet!
// So we record the exact counts (n0, n1) at `start_dec[nid]` for all 26 candidate letters (with k=0, q=-1).
// That is 100% causal (only depends on decisions < start_dec[nid]).

struct NodeInfo {
    int depth;
    int dec_idx[26]; // index in D for ci=0..25
    uint8_t pre_ex[26][10], pre_vc[26][10]; // features for (s, ci, k=0, q=-1)
};
static vector<NodeInfo> NODES;
static vector<int> DEC_NODE; // node id of decision i

static void build_nodes(const string& Y) {
    Ycur = Y;
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y[i]] = i;
    D.clear(); D.reserve(310000);
    NODES.clear(); NODES.reserve(13000);
    DEC_NODE.clear(); DEC_NODE.reserve(310000);
    function<void(string)> rec = [&](string s) {
        int nid = (int)NODES.size();
        NODES.emplace_back();
        int d = (int)s.size();
        NODES[nid].depth = d;
        // Precompute (s, ci, k=0, q=-1) features for all 26 ci
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci]; string sc = s + c;
            auto& ex = NODES[nid].pre_ex[ci];
            auto& vc = NODES[nid].pre_vc[ci];
            ex[0] = ci; vc[0] = cls(ci);
            for (int p = 0; p < 4; p++) {
                int sp = p - (4 - d);
                if (sp < 0) { ex[1+p] = 26; vc[1+p] = cls(-1); }
                else { int ch = yidx[(unsigned char)s[sp]]; ex[1+p] = ch; vc[1+p] = cls(ch); }
            }
            ex[5] = 26; vc[5] = cls(-1);
            ex[6] = d == 4 ? 4 + ci : d; vc[6] = d == 4 ? cls(ci) : cls(-1);
            ex[7] = 0; vc[7] = 1;
            int dbl = 0;
            for (int u = 0; u + 1 < (int)sc.size(); u++) if (sc[u] == sc[u+1]) dbl = 1;
            ex[8] = dbl; vc[8] = 1;
            ex[9] = 0; vc[9] = 1;
        }
        int k = 0, q = -1;
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci]; string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            Dec dec; dec.depth = d; dec.k0 = (k == 0); dec.ci = ci; dec.b = b;
            dec.sk = d * 2 + dec.k0; dec.sk2 = 0;
            dec.ex[0] = ci; dec.vc[0] = cls(ci);
            for (int p = 0; p < 4; p++) {
                int sp = p - (4 - d);
                if (sp < 0) { dec.ex[1+p] = 26; dec.vc[1+p] = cls(-1); }
                else { int ch = yidx[(unsigned char)s[sp]]; dec.ex[1+p] = ch; dec.vc[1+p] = cls(ch); }
            }
            dec.ex[5] = q < 0 ? 26 : yidx[q]; dec.vc[5] = q < 0 ? cls(-1) : cls(yidx[q]);
            dec.ex[6] = d == 4 ? 4 + ci : d; dec.vc[6] = d == 4 ? cls(ci) : cls(-1);
            dec.ex[7] = k; dec.vc[7] = 1;
            int dbl = 0;
            for (int u = 0; u + 1 < (int)sc.size(); u++) if (sc[u] == sc[u+1]) dbl = 1;
            dec.ex[8] = dbl; dec.vc[8] = 1;
            dec.ex[9] = 0; dec.vc[9] = 1;
            int did = (int)D.size();
            NODES[nid].dec_idx[ci] = did;
            D.push_back(dec);
            DEC_NODE.push_back(nid);
            if (b) { if (d < 4) rec(sc); k++; q = c; }
        }
    };
    rec("");
    N_DEC = (int)D.size();
}

struct ColData {
    vector<float> ly;     // [N_DEC]
    vector<float> ly_pre; // [NODES.size() * 26]
};

static ColData build_col_causal(int code, int z, double a0, const MP& m) {
    int dig[10], tmp = code;
    for (int i = 0; i < 10; i++) { dig[i] = tmp % 3; tmp /= 3; }
    double I = I_of(m, z), a1 = A1_of(m, z);
    ColData out;
    out.ly.resize(N_DEC);
    out.ly_pre.resize(NODES.size() * 26);

    uint32_t cap = 1 << 16, mask = cap - 1; int sz = 0, shift = 64 - 16;
    vector<uint64_t> keys(cap, UINT64_MAX); vector<uint32_t> c0(cap), c1(cap);
    auto key_of = [&](const uint8_t ex[10], const uint8_t vc[10]) -> uint64_t {
        uint64_t k = 0;
        for (int j = 0; j < 10; j++) {
            uint64_t v = dig[j] == 1 ? ex[j] : (dig[j] == 2 ? vc[j] : 0);
            k = (k << 5) | v;
        }
        return k;
    };
    auto lookup = [&](uint64_t k, uint32_t& out0, uint32_t& out1) {
        uint32_t p = (uint32_t)((k * 11400714819323198485ULL) >> shift);
        while (keys[p] != UINT64_MAX && keys[p] != k) p = (p + 1) & mask;
        if (keys[p] == UINT64_MAX) { out0 = 0; out1 = 0; }
        else { out0 = c0[p]; out1 = c1[p]; }
    };

    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i];
        // If this is the FIRST decision (ci == 0) of a node, snapshot pre-node counts for all 26 ci!
        if (d.ci == 0) {
            int nid = DEC_NODE[i];
            const auto& nd = NODES[nid];
            for (int ci = 0; ci < 26; ci++) {
                uint64_t k = key_of(nd.pre_ex[ci], nd.pre_vc[ci]);
                uint32_t n0, n1; lookup(k, n0, n1);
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
    NTH = 8;
    load_words();
    string Y; State st = load_state("wordle/exp/m/k3.json", Y);
    build_nodes(Y);
    int n = (int)st.codes.size();
    vector<ColData> cols(n);
    run_par(n, [&](int j) {
        cols[j] = build_col_causal(st.codes[j], st.Z[j], A0_of(st.m, j, st.Z[j]), st.m);
    });
    printf("Built %d causal columns for %zu nodes, %d decs.\n", n, NODES.size(), N_DEC); fflush(stdout);

    const MP& m = st.m;
    const double e = m.eps, e2 = e*e/2, e3 = e*e*e/6, e4 = e2*e2/6, e5 = e4*e/5;
    auto eval = [&](int mode, double alpha, double beta, bool share_k0, bool grad_on_cond) {
        // mode 0: baseline
        // mode 1: Q from k=0 weights (pre-node), t *= (1 - beta*Q[ci+1])^alpha when k==0
        // mode 2: Q from k>0 weights (pre-node), t *= (1 - beta*Q[ci+1])^alpha when k==0
        // mode 3: Q from k=0 weights, additive logit bias alpha * log(1 - beta*Q[ci+1]) (same as mode 1!), ALSO learn weight on log(1-Q[ci+1]) as a 31st mixer input!!
        double W[10][65];
        for (int s = 0; s < 10; s++) {
            for (int j = 0; j < n; j++) W[s][j] = j / m.w0d;
            W[s][n] = alpha; // weight for log(1 - Q[ci+1])
        }
        double nats = 0, nats_d[5] = {}, ly[64];
        vector<array<double, 27>> Qarr(NODES.size());
        for (int i = 0; i < N_DEC; i++) {
            const Dec& d = D[i];
            int nid = DEC_NODE[i];
            if (mode != 0 && d.ci == 0) {
                int qsk = share_k0 ? d.depth * 2 : (mode == 2 ? d.depth * 2 + 0 : d.depth * 2 + 1);
                double* qw = W[qsk];
                double pm[26];
                for (int ci = 0; ci < 26; ci++) {
                    double lt = 0;
                    int off = nid * 26 + ci;
                    for (int j = 0; j < n; j++) lt += qw[j] * cols[j].ly_pre[off];
                    pm[ci] = 1.0 / (1.0 + exp(lt));
                }
                auto& Q = Qarr[nid];
                Q[26] = 1.0;
                for (int ci = 25; ci >= 0; ci--) Q[ci] = Q[ci + 1] * (1.0 - pm[ci]);
            }
            int sk = share_k0 ? d.depth * 2 : d.sk;
            double* w = W[sk];
            double lt = 0;
            for (int j = 0; j < n; j++) { ly[j] = cols[j].ly[i]; lt += w[j] * ly[j]; }
            double lq = 0;
            if (mode != 0 && d.k0) {
                double f = 1.0 - beta * Qarr[nid][d.ci + 1];
                if (f < 1e-9) f = 1e-9;
                lq = log(f);
                lt += (mode == 3 ? w[n] : alpha) * lq;
            }
            double p = 1.0 / (1.0 + exp(lt));
            double c = d.b ? -log(p) : -log1p(-p);
            nats += c; nats_d[d.depth] += c;
            double er;
            if (grad_on_cond || mode == 0 || !d.k0) er = d.b ? 1 - p : -p;
            else {
                double p0 = 1.0 / (1.0 + exp(lt - (mode == 3 ? w[n] : alpha) * lq));
                er = d.b ? 1 - p0 : -p0;
            }
            for (int j = 0; j < n; j++) {
                double x = ly[j];
                double g = x * (e + x * (e2 + x * (e3 + x * (e4 + x * e5))));
                w[j] -= er * g / (m.lrc + j);
            }
            if (mode == 3 && d.k0) {
                w[n] -= er * lq * 0.002;
            }
        }
        double sc = INV_LN2 * INV_LOG2_144;
        printf("mode=%d a=%.2f b=%.2f sh=%d gc=%d -> %.3f (delta=%+.2f) [d2=%.1f d3=%.1f d4=%.1f]\n",
               mode, alpha, beta, (int)share_k0, (int)grad_on_cond, nats*sc, nats*sc - 9284.893,
               nats_d[2]*sc, nats_d[3]*sc, nats_d[4]*sc);
        fflush(stdout);
    };

    eval(0, 0.0, 1.0, false, true);
    eval(1, 1.0, 1.0, false, true);
    eval(1, 0.8, 1.0, false, true);
    eval(1, 0.5, 1.0, false, true);
    eval(1, 0.3, 1.0, false, true);
    eval(2, 1.0, 1.0, false, true);
    eval(2, 0.8, 1.0, false, true);
    eval(2, 0.6, 1.0, false, true);
    eval(2, 1.0, 0.95, false, true);
    eval(2, 1.0, 1.0, true, true);
    eval(1, 1.0, 1.0, true, true);
    eval(1, 0.8, 1.0, true, true);
    eval(3, 0.8, 1.0, false, true);
    eval(3, 0.8, 1.0, true, true);
    eval(2, 1.0, 1.0, false, false);
}
