// Deep diagnostic of wordle model: decode all 30 contexts, learned weights,
// surprisal by depth / !k / letter / decile / bit, and top surprising decisions.
#include "../m/core.h"

int main(int argc, char** argv) {
    string in = argc > 1 ? argv[1] : "wordle/exp/n/ppj_s1_14.json";
    load_words(); string Y; State st = load_state(in, Y); build_decisions(Y);
    int n = (int)st.codes.size();
    const char* ename[9] = {"c","p0","p1","p2","p3","q","d|c","k","dbl"};
    const char* dsym = ".EV";

    vector<shared_ptr<Cnt>> C;
    for (int c : st.codes) C.push_back(CACHE.get_cnt(c));
    double I[64], A1[64], A0[64];
    for (int j = 0; j < n; j++) { I[j] = I_of(st.m, st.Z[j]); A1[j] = A1_of(st.m, st.Z[j]); A0[j] = A0_of(st.m, j, st.Z[j]); }
    double W[10][64]; bool init[10] = {};
    double by_d[5] = {}, by_dk[10] = {}, by_b[2] = {}, by_c[26] = {}, by_c_d4[26] = {}, by_dec[10] = {};
    long cnt_d[5] = {}, cnt_dk[10] = {}, cnt_c[26] = {}, cnt_b[2] = {};
    double tot = 0, r[64];

    // Also track how much early warm-up costs vs oracle static weights from the end
    vector<double> dec_cost(N_DEC);
    for (int i = 0; i < N_DEC; i++) {
        const Dec& d = D[i]; double* w = W[d.sk];
        if (!init[d.sk]) { init[d.sk] = true; for (int j = 0; j < n; j++) w[j] = j / st.m.w0d; }
        double t = 1;
        for (int j = 0; j < n; j++) { r[j] = (C[j]->n0[i] * I[j] + A0[j]) / (C[j]->n1[i] + A1[j]); t *= pow(r[j], w[j]); }
        ++t; double p = 1.0 / t;
        double cost = -(d.b ? log(p) : log1p(-p)) * INV_LN2 * INV_LOG2_144;
        dec_cost[i] = cost; tot += cost;
        by_d[d.depth] += cost; cnt_d[d.depth]++;
        by_dk[d.sk] += cost; cnt_dk[d.sk]++;
        by_b[d.b] += cost; cnt_b[d.b]++;
        by_c[d.ci] += cost; cnt_c[d.ci]++;
        if (d.depth == 4) by_c_d4[d.ci] += cost;
        int decile = min(9, (int)((long long)i * 10 / N_DEC));
        by_dec[decile] += cost;
        for (int j = 0; j < n; j++) w[j] -= (d.b - 1.0 / t) * (pow(r[j], st.m.eps) - 1.0) / (st.m.lrc + j);
    }

    printf("TOTAL ideal = %.4f B (N_DEC=%d, n=%d, tp=%d)\n\n", tot, N_DEC, n, st.tp());
    printf("=== 30 CONTEXTS ===\n");
    printf(" j  code utf8   Z      I       a1   c p0 p1 p2 p3  q dc  k db | W[d3,k+] W[d4,k0] W[d4,k+]\n");
    for (int j = 0; j < n; j++) {
        int c = st.codes[j], z = st.Z[j];
        char pat[10]; int tmp = c;
        for (int u = 0; u < 9; u++) { pat[u] = dsym[tmp % 3]; tmp /= 3; }
        printf("%2d %5d   %dB %3d %6.4f %8.4f   %c  %c  %c  %c  %c  %c  %c  %c  %c | %8.4f %8.4f %8.4f\n",
               j, c, utf8_len(c), z, I[j], A1[j],
               pat[0], pat[1], pat[2], pat[3], pat[4], pat[5], pat[6], pat[7], pat[8],
               W[6][j], W[9][j], W[8][j]);
    }
    printf("\n=== BY DEPTH ===\n");
    for (int d = 0; d < 5; d++)
        printf("  d=%d: %8.2f B (%6ld decs, %.4f B/dec)  [k=0: %7.2f (%5ld), k>0: %7.2f (%5ld)]\n",
               d, by_d[d], cnt_d[d], by_d[d]/cnt_d[d], by_dk[d*2+1], cnt_dk[d*2+1], by_dk[d*2], cnt_dk[d*2]);
    printf("\n=== BY BIT ===\n");
    printf("  b=0: %.2f B (%ld decs)   b=1: %.2f B (%ld decs)\n", by_b[0], cnt_b[0], by_b[1], cnt_b[1]);
    printf("\n=== BY DECILE (time) ===\n");
    for (int k = 0; k < 10; k++) printf("  decile %d: %7.2f B\n", k, by_dec[k]);
    printf("\n=== BY LETTER (top 15 by total cost) ===\n");
    vector<int> co(26); for (int k = 0; k < 26; k++) co[k] = k;
    sort(co.begin(), co.end(), [&](int a, int b) { return by_c[a] > by_c[b]; });
    for (int k = 0; k < 15; k++) {
        int ci = co[k];
        printf("  %c (idx %2d): total %6.2f B  (d4: %6.2f B, %5ld decs)\n", Y[ci], ci, by_c[ci], by_c_d4[ci], cnt_c[ci]);
    }
    // Check oracle static weights (using final W from the end of DFS, evaluated over all N_DEC!)
    double tot_static = 0;
    for (int i = 0; i < N_DEC; i++) {
        const Dec& d = D[i]; double* w = W[d.sk]; double t = 1;
        for (int j = 0; j < n; j++) { double rj = (C[j]->n0[i] * I[j] + A0[j]) / (C[j]->n1[i] + A1[j]); t *= pow(rj, w[j]); }
        double p = 1.0 / (1.0 + t);
        tot_static += -(d.b ? log(p) : log1p(-p)) * INV_LN2 * INV_LOG2_144;
    }
    printf("\n=== WARM-UP GAP ===\n");
    printf("  Online W: %.2f B   vs   Final-W (oracle static): %.2f B   (gap = %.2f B)\n", tot, tot_static, tot - tot_static);
}
