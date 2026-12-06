#include "../m/core.h"

// 100% causal test of at-least-one-child conditioning:
// At the start of each node s (before any of its 26 decisions are updated),
// compute the 26 marginal probabilities p[0..25] using the CURRENT counts & weights
// with (k=0, q=undefined) -- OR using the k>0 weight set (unconditioned marginal)!
// Then Q[i] = prod_{m=i}^{25} (1 - p[m]).
// During the 26 decisions of node s, while k == 0, multiply t by (1 - Q[i+1])^alpha (or 1 - beta*Q[i+1]).
// Wait: while k == 0, NO child subtree has been recursed, so the node's decisions 0..first_one are contiguous in D!
// Actually, let's do the FULL exact DFS directly (not precomputed counts) so there is ZERO possibility of leakage!

static double run_causal(const State& st, int mode, double alpha, double beta, bool share_k0) {
    // mode 0: baseline (exact replica)
    // mode 1: Q from k=0 weights (pre-node counts), multiply t by (1 - beta*Q[i+1])^alpha when k==0
    // mode 2: Q from k>0 weights (pre-node counts), multiply t by (1 - beta*Q[i+1])^alpha when k==0
    // mode 3: Q from k=0 weights, recomputed live? No, pre-node is exact & faster.
    // mode 4: exact conditioning with Q computed from CURRENT counts after b=0 updates? Wait: for m > i, counts for m depend on c=Y[m] != Y[0..i-1], mostly unchanged, only letter-free contexts change.
    int n = (int)st.codes.size();
    const MP& m = st.m;
    int dig[64][10];
    double I[64], A1[64], A0[64];
    for (int j = 0; j < n; j++) {
        int tmp = st.codes[j];
        for (int i = 0; i < 10; i++) { dig[j][i] = tmp % 3; tmp /= 3; }
        I[j] = I_of(m, st.Z[j]); A1[j] = A1_of(m, st.Z[j]); A0[j] = A0_of(m, j, st.Z[j]);
    }
    vector<unordered_map<uint64_t, pair<uint32_t, uint32_t>>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].reserve(1 << 16);
    double W[10][64]; bool init[10] = {};
    auto get_w = [&](int sk) -> double* {
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) W[sk][j] = j / m.w0d; }
        return W[sk];
    };

    auto make_dec_feats = [&](const string& s, int ci, int k, int q, uint8_t ex[10], uint8_t vc[10]) {
        int d = (int)s.size();
        char c = Ycur[ci]; string sc = s + c;
        ex[0] = ci; vc[0] = cls(ci);
        for (int p = 0; p < 4; p++) {
            int sp = p - (4 - d);
            if (sp < 0) { ex[1+p] = 26; vc[1+p] = cls(-1); }
            else { int ch = yidx[(unsigned char)s[sp]]; ex[1+p] = ch; vc[1+p] = cls(ch); }
        }
        ex[5] = q < 0 ? 26 : yidx[q]; vc[5] = q < 0 ? cls(-1) : cls(yidx[q]);
        ex[6] = d == 4 ? 4 + ci : d; vc[6] = d == 4 ? cls(ci) : cls(-1);
        ex[7] = k; vc[7] = 1;
        int dbl = 0;
        for (int u = 0; u + 1 < (int)sc.size(); u++) if (sc[u] == sc[u+1]) dbl = 1;
        ex[8] = dbl; vc[8] = 1;
        ex[9] = 0; vc[9] = 1;
    };
    auto key_of = [&](int j, const uint8_t ex[10], const uint8_t vc[10]) -> uint64_t {
        uint64_t k = 0;
        for (int i = 0; i < 10; i++) {
            uint64_t v = dig[j][i] == 1 ? ex[i] : (dig[j][i] == 2 ? vc[i] : 0);
            k = (k << 5) | v;
        }
        return k;
    };

    double nats = 0;
    double nats_d[5] = {};
    function<void(string)> rec = [&](string s) {
        int d = (int)s.size(), k = 0, q = -1;
        double Q[27]; for (int i = 0; i <= 26; i++) Q[i] = 1.0;
        if (mode != 0) {
            // Compute causal marginal p[ci] for all ci=0..25 BEFORE any decision at node s
            double pm[26];
            int qsk = share_k0 ? d * 2 : (mode == 2 ? d * 2 + 0 : d * 2 + 1); // 0 is k>0, 1 is k==0
            double* qw = get_w(qsk);
            for (int ci = 0; ci < 26; ci++) {
                uint8_t ex[10], vc[10];
                make_dec_feats(s, ci, 0, -1, ex, vc);
                double t = 1;
                for (int j = 0; j < n; j++) {
                    uint64_t ky = key_of(j, ex, vc);
                    auto it = cnt[j].find(ky);
                    uint32_t n0 = it == cnt[j].end() ? 0 : it->second.first;
                    uint32_t n1 = it == cnt[j].end() ? 0 : it->second.second;
                    double r = (n0 * I[j] + A0[j]) / (n1 + A1[j]);
                    t *= pow(r, qw[j]);
                }
                pm[ci] = 1.0 / (1.0 + t);
            }
            Q[26] = 1.0;
            for (int ci = 25; ci >= 0; ci--) Q[ci] = Q[ci + 1] * (1.0 - pm[ci]);
        }
        for (int ci = 0; ci < 26; ci++) {
            char c = Ycur[ci]; string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            uint8_t ex[10], vc[10];
            make_dec_feats(s, ci, k, q, ex, vc);
            int sk = share_k0 ? d * 2 : d * 2 + (k == 0);
            double* w = get_w(sk);
            double t = 1, r[64];
            uint64_t kys[64];
            for (int j = 0; j < n; j++) {
                uint64_t ky = key_of(j, ex, vc); kys[j] = ky;
                auto it = cnt[j].find(ky);
                uint32_t n0 = it == cnt[j].end() ? 0 : it->second.first;
                uint32_t n1 = it == cnt[j].end() ? 0 : it->second.second;
                r[j] = (n0 * I[j] + A0[j]) / (n1 + A1[j]);
                t *= pow(r[j], w[j]);
            }
            if (mode != 0 && k == 0) {
                double f = 1.0 - beta * Q[ci + 1];
                if (f < 1e-9) f = 1e-9;
                t *= pow(f, alpha);
            }
            double t1 = t + 1.0;
            double p = 1.0 / t1;
            double cost = -log(b ? p : 1.0 - p);
            nats += cost; nats_d[d] += cost;
            double er = b - p;
            for (int j = 0; j < n; j++) {
                w[j] -= er * (pow(r[j], m.eps) - 1.0) / (m.lrc + j);
                auto& cp = cnt[j][kys[j]];
                if (b) cp.second++; else cp.first++;
            }
            if (b) { if (d < 4) rec(sc); k++; q = c; }
        }
    };
    rec("");
    double sc = INV_LN2 * INV_LOG2_144;
    printf("mode=%d a=%.2f b=%.2f sh=%d -> total=%.3f (d2=%.2f d3=%.2f d4=%.2f)\n",
           mode, alpha, beta, (int)share_k0, nats*sc, nats_d[2]*sc, nats_d[3]*sc, nats_d[4]*sc);
    return nats * sc;
}

int main() {
    load_words();
    string Y; State st = load_state("wordle/exp/m/k3.json", Y);
    Ycur = Y;
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y[i]] = i;
    run_causal(st, 0, 1.0, 1.0, false);
    run_causal(st, 1, 1.0, 1.0, false);
    run_causal(st, 1, 0.7, 1.0, false);
    run_causal(st, 1, 0.5, 1.0, false);
    run_causal(st, 2, 1.0, 1.0, false);
    run_causal(st, 2, 0.7, 1.0, false);
    run_causal(st, 2, 1.0, 0.95, false);
    run_causal(st, 1, 1.0, 1.0, true);
    run_causal(st, 1, 0.8, 1.0, true);
}
