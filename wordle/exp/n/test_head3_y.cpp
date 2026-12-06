#include "../m/core.h"

// 1. Check all 720 vowel permutations of Y (first 6 letters) for ideal cost AND code-value v0!
//    Compare v0 against HEAD3 targets: (56/144 + 63/144^2 + 58/144^3) / R0 for R0 = 1..9!
// 2. Check all single-letter moves (insertions) in Y (26*25 = 650 moves, keeping vowels in 0..5 or moving consonants in 6..25)

static double trace_v0(const State& s, int Nlim) {
    int n = (int)s.codes.size(); const MP& m = s.m;
    vector<shared_ptr<Cnt>> C; for (int c : s.codes) C.push_back(CACHE.get_cnt(c));
    double I[64], A1[64], A0[64];
    for (int j = 0; j < n; j++) { I[j] = I_of(m, s.Z[j]); A1[j] = A1_of(m, s.Z[j]); A0[j] = A0_of(m, j, s.Z[j]); }
    double W[10][64]; bool init[10] = {};
    double lo = 0, wd = 1, r[64];
    for (int i = 0; i < Nlim; i++) {
        const Dec& d = D[i]; double* w = W[d.sk];
        if (!init[d.sk]) { init[d.sk] = true; for (int j = 0; j < n; j++) w[j] = j / m.w0d; }
        double t = 1;
        for (int j = 0; j < n; j++) { r[j] = (C[j]->n0[i] * I[j] + A0[j]) / (C[j]->n1[i] + A1[j]); t *= pow(r[j], w[j]); }
        ++t; double p = 1 / t;
        if (d.b) wd *= p; else { lo += wd * p; wd *= 1 - p; }
        for (int j = 0; j < n; j++) w[j] -= (d.b - 1 / t) * (pow(r[j], m.eps) - 1) / (m.lrc + j);
    }
    return lo;
}

int main() {
    NTH = 8; load_words();
    string Y0; State st = load_state("wordle/exp/m/k3.json", Y0);
    build_decisions(Y0);
    double base = eval_state(st, false);
    double v0_base = trace_v0(st, 150);
    double H3 = 56.0/144 + 63.0/(144.0*144) + 58.0/(144.0*144*144);
    printf("BASE Y=%s data=%.4f v0=%.6f\n", Y0.c_str(), base, v0_base);
    printf("HEAD3 targets H3/R0: ");
    for (int r = 1; r <= 9; r++) printf("R=%d:%.5f ", r, H3 / r);
    printf("\n\n");

    // Check all 720 vowel permutations!
    string vow = Y0.substr(0, 6), cons = Y0.substr(6);
    sort(vow.begin(), vow.end());
    struct Res { string Y; double data, v0; int bestR; double dist; };
    vector<Res> all;
    do {
        string Y = vow + cons;
        build_decisions(Y);
        CACHE.cnt.clear(); CACHE.cnt_lru.clear(); CACHE.ly.clear(); CACHE.ly_lru.clear();
        double d = eval_state(st, false);
        double v0 = trace_v0(st, 150);
        int br = 1; double bd = 1e9;
        for (int r = 1; r <= 9; r++) {
            double dd = fabs(v0 - H3 / r);
            if (dd < bd) { bd = dd; br = r; }
        }
        all.push_back({Y, d, v0, br, bd});
    } while (next_permutation(vow.begin(), vow.end()));

    sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.data < b.data; });
    printf("=== TOP 10 VOWEL PERMS BY IDEAL DATA ===\n");
    for (int i = 0; i < 10; i++) {
        auto& r = all[i];
        printf("  %s  data=%.4f (%+.3f)  v0=%.6f  nearest R=%d (dist=%.5f)\n",
               r.Y.substr(0,6).c_str(), r.data, r.data - base, r.v0, r.bestR, r.dist);
    }
    printf("\n=== CLOSEST TO HEAD3 TARGET (H3/R0) AMONG DATA <= base + 1.5 ===\n");
    sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.dist < b.dist; });
    int shown = 0;
    for (auto& r : all) {
        if (r.data <= base + 1.5) {
            printf("  %s  data=%.4f (%+.3f)  v0=%.6f  R=%d (target=%.6f diff=%+.6f)\n",
                   r.Y.substr(0,6).c_str(), r.data, r.data - base, r.v0, r.bestR, H3/r.bestR, r.v0 - H3/r.bestR);
            if (++shown >= 15) break;
        }
    }

    // Also test consonant single-moves (insertions) on Y0!
    printf("\n=== CONSONANT MOVE SEARCH (6..25) ===\n");
    double best_c = base; string best_Y = Y0;
    for (int i = 6; i < 26; i++) for (int j = 6; j < 26; j++) if (i != j) {
        string Y = Y0; char ch = Y[i]; Y.erase(Y.begin() + i); Y.insert(Y.begin() + j, ch);
        build_decisions(Y);
        CACHE.cnt.clear(); CACHE.cnt_lru.clear(); CACHE.ly.clear(); CACHE.ly_lru.clear();
        double d = eval_state(st, false);
        if (d < best_c - 0.05) {
            best_c = d; best_Y = Y;
            printf("  move %d->%d (%c): %s data=%.4f (%+.3f)\n", i, j, ch, Y.c_str(), d, d - base);
            fflush(stdout);
        }
    }
    printf("Done.\n");
}
