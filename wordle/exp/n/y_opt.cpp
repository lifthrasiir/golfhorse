// Fast parallel iterative Y optimization (all consonant moves + swaps + vowel moves + swaps)
// Note: keeps vowels in 0..5 so Y.search(x)<6 class is preserved!
#include "../m/core.h"

// Thread-safe eval of a given Y string (builds its own D and counts in parallel!)
static double eval_Y(const State& st, const string& Y) {
    int loc_yidx[128]; memset(loc_yidx, -1, sizeof(loc_yidx));
    for (int i = 0; i < 26; i++) loc_yidx[(unsigned char)Y[i]] = i;
    vector<Dec> locD; locD.reserve(310000);
    function<void(string)> rec = [&](string s) {
        int k = 0, q = -1, d = (int)s.size();
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci]; string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            Dec dec; dec.depth = d; dec.k0 = (k == 0); dec.ci = ci; dec.b = b;
            dec.sk = d * 2 + dec.k0; dec.sk2 = 0;
            dec.ex[0] = ci; dec.vc[0] = (ci < 6) + 2;
            for (int p = 0; p < 4; p++) {
                int sp = p - (4 - d);
                if (sp < 0) { dec.ex[1+p] = 26; dec.vc[1+p] = 3; }
                else { int ch = loc_yidx[(unsigned char)s[sp]]; dec.ex[1+p] = ch; dec.vc[1+p] = (ch < 6) + 2; }
            }
            dec.ex[5] = q < 0 ? 26 : loc_yidx[q]; dec.vc[5] = q < 0 ? 3 : ((loc_yidx[q] < 6) + 2);
            dec.ex[6] = d == 4 ? 4 + ci : d; dec.vc[6] = d == 4 ? ((ci < 6) + 2) : 3;
            dec.ex[7] = k; dec.vc[7] = 1;
            int dbl = 0; for (int u = 0; u + 1 < (int)sc.size(); u++) if (sc[u] == sc[u+1]) dbl = 1;
            dec.ex[8] = dbl; dec.vc[8] = 1; dec.ex[9] = 0; dec.vc[9] = 1;
            locD.push_back(dec);
            if (b) { if (d < 4) rec(sc); k++; q = c; }
        }
    };
    rec("");
    int nd = (int)locD.size(), n = (int)st.codes.size();
    const MP& m = st.m;
    vector<vector<float>> lys(n, vector<float>(nd));
    for (int j = 0; j < n; j++) {
        int dig[10], tmp = st.codes[j]; for (int i = 0; i < 10; i++) { dig[i] = tmp % 3; tmp /= 3; }
        double I = I_of(m, st.Z[j]), a1 = A1_of(m, st.Z[j]), a0 = A0_of(m, j, st.Z[j]);
        uint32_t cap = 1 << 16, mask = cap - 1; int sz = 0, shift = 64 - 16;
        vector<uint64_t> keys(cap, UINT64_MAX); vector<uint32_t> c0(cap), c1(cap);
        double l0[256], l1[256]; for (int a = 0; a < 256; a++) { l0[a] = log(a * I + a0); l1[a] = log(a + a1); }
        auto& v = lys[j];
        for (int i = 0; i < nd; i++) {
            const auto& d = locD[i]; uint64_t k = 0;
            for (int u = 0; u < 9; u++) { uint64_t vv = dig[u] == 1 ? d.ex[u] : (dig[u] == 2 ? d.vc[u] : 0); k = (k << 5) | vv; }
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
            uint32_t a = c0[p], b = c1[p];
            v[i] = (float)((a < 256 ? l0[a] : log(a * I + a0)) - (b < 256 ? l1[b] : log(b + a1)));
            if (d.b) c1[p]++; else c0[p]++;
        }
    }
    double W[10][64]; for (int s = 0; s < 10; s++) for (int j = 0; j < n; j++) W[s][j] = j / m.w0d;
    const double e = m.eps, e2 = e*e/2, e3 = e*e*e/6, e4 = e2*e2/6, e5 = e4*e/5;
    double nats = 0, ly[64];
    for (int i = 0; i < nd; i++) {
        const Dec& d = locD[i]; double* w = W[d.sk]; double lt = 0;
        for (int j = 0; j < n; j++) { ly[j] = lys[j][i]; lt += w[j] * ly[j]; }
        double p = 1.0 / (1.0 + exp(lt));
        nats -= d.b ? log(p) : log1p(-p);
        double er = d.b ? 1 - p : -p;
        for (int j = 0; j < n; j++) { double x = ly[j]; w[j] -= er * x * (e + x * (e2 + x * (e3 + x * (e4 + x * e5)))) / (m.lrc + j); }
    }
    return nats * INV_LN2 * INV_LOG2_144;
}

int main(int argc, char** argv) {
    NTH = 10; load_words();
    string in = argv[1], outp = argv[2];
    string Y; State st = load_state(in, Y);
    double cur = eval_Y(st, Y);
    printf("START Y=%s data=%.4f tp=%d obj=%.4f\n", Y.c_str(), cur, st.tp(), cur + st.tp()); fflush(stdout);

    for (int round = 1; round <= 10; round++) {
        unordered_set<string> seen; seen.insert(Y);
        vector<string> cands;
        // All single-letter moves within 0..5 and within 6..25
        for (int i = 0; i < 6; i++) for (int j = 0; j < 6; j++) if (i != j) {
            string y = Y; char ch = y[i]; y.erase(y.begin()+i); y.insert(y.begin()+j, ch);
            if (seen.insert(y).second) cands.push_back(y);
        }
        for (int i = 6; i < 26; i++) for (int j = 6; j < 26; j++) if (i != j) {
            string y = Y; char ch = y[i]; y.erase(y.begin()+i); y.insert(y.begin()+j, ch);
            if (seen.insert(y).second) cands.push_back(y);
        }
        // All single swaps within 0..5 and within 6..25
        for (int i = 0; i < 6; i++) for (int j = i + 1; j < 6; j++) {
            string y = Y; swap(y[i], y[j]);
            if (seen.insert(y).second) cands.push_back(y);
        }
        for (int i = 6; i < 26; i++) for (int j = i + 1; j < 26; j++) {
            string y = Y; swap(y[i], y[j]);
            if (seen.insert(y).second) cands.push_back(y);
        }
        // 2-char block moves within 6..25
        for (int i = 6; i < 25; i++) for (int j = 6; j < 25; j++) if (abs(i - j) > 1) {
            string y = Y; string blk = y.substr(i, 2); y.erase(i, 2);
            int ins = j > i ? j - 1 : j;
            if (ins >= 6 && ins <= 24) { y.insert(ins, blk); if (seen.insert(y).second) cands.push_back(y); }
        }
        vector<double> sc(cands.size());
        run_par((int)cands.size(), [&](int k) { sc[k] = eval_Y(st, cands[k]); });
        int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
        printf("Round %d (%zu cands): best %s data=%.4f (%+.4f)\n", round, cands.size(), cands[b].c_str(), sc[b], sc[b] - cur); fflush(stdout);
        if (sc[b] < cur - 0.01) {
            Y = cands[b]; cur = sc[b]; Ycur = Y;
            save_state(outp, st, cur);
        } else break;
    }
    printf("FINAL Y=%s data=%.4f obj=%.4f\n", Y.c_str(), cur, cur + st.tp());
}
