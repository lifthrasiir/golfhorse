// Test parent_k as 10th element (dig 9 in {0, 1}) via full joint search from k3.json
#include "../m/core.h"

static void build_decisions_pk(const string& Y) {
    Ycur = Y;
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y[i]] = i;
    D.clear(); D.reserve(310000);
    function<void(string, int)> rec = [&](string s, int pk) {
        int k = 0, q = -1, d = (int)s.size();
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
            dec.ex[9] = pk; dec.vc[9] = 1;
            D.push_back(dec);
            if (b) { if (d < 4) rec(sc, k); k++; q = c; }
        }
    };
    rec("", 27); // at depth 0, P is undefined (distinct from 0..25)
    N_DEC = (int)D.size();
}

int main() {
    NTH = 8;
    load_words();
    string Y; State st = load_state("wordle/exp/m/k3.json", Y);
    build_decisions_pk(Y);
    double cur = eval_state(st), obj = cur + st.tp();
    printf("START data=%.4f tp=%d obj=%.4f\n", cur, st.tp(), obj); fflush(stdout);

    // Step 1: Greedy pass setting digit 9 = 1 on any existing context, with full Z scan
    vector<int> valid_Z; for (int z = 0; z < 128; z++) if (!bad_char(z)) valid_Z.push_back(z);
    for (int pass = 0; pass < 2; pass++) {
        bool imp = false;
        for (int j = 0; j < (int)st.codes.size(); j++) {
            int od = (st.codes[j] / 19683) % 3;
            int nd = 1 - od;
            int nc = st.codes[j] + (nd - od) * 19683;
            if (!valid_code(nc)) continue;
            auto lys = get_lys(st);
            vector<double> sc(valid_Z.size());
            run_par((int)valid_Z.size(), [&](int k) {
                State s = st; s.codes[j] = nc; s.Z[j] = valid_Z[k];
                auto l = CACHE.get_ly(nc, s.Z[j], A0_of(s.m, j, s.Z[j]), s.m, false);
                vector<const float*> L; for (auto& p : lys) L.push_back(p->data()); L[j] = l->data();
                sc[k] = eval_ly(L, s.m) + s.tp();
            });
            int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[b] < obj - 0.02) {
                st.codes[j] = nc; st.Z[j] = valid_Z[b];
                cur = sc[b] - st.tp(); obj = sc[b]; imp = true;
                printf("  [FLIP9 j=%d code=%d z=%d] obj=%.4f (data=%.4f tp=%d)\n", j, nc, st.Z[j], obj, cur, st.tp());
                fflush(stdout);
            }
        }
        if (!imp) break;
    }

    // Step 2: Scan adding new contexts with digit 9 = 1 (all 9-element codes with valid_code)
    // Screen all codes with dig8=0 and dig7=0 first (2187 codes) + existing codes + neighbors
    vector<int> cands;
    unordered_set<int> used(st.codes.begin(), st.codes.end());
    for (int c = 0; c < 13122; c++) {
        int nc = c + 19683;
        if (valid_code(nc) && !used.count(nc) && (c / 6561) % 3 == 0) cands.push_back(nc);
    }
    printf("Scanning %zu dig9=1 add candidates...\n", cands.size()); fflush(stdout);
    auto lys = get_lys(st);
    int n = (int)st.codes.size();
    vector<double> sc(cands.size());
    run_par((int)cands.size(), [&](int k) {
        auto C = build_cnt(cands[k]);
        MP m = st.m; int z = 65; double I = I_of(m, z), a1 = A1_of(m, z), a0 = A0_of(m, n, z);
        vector<float> v(N_DEC);
        for (int i = 0; i < N_DEC; i++) v[i] = (float)(log(C->n0[i] * I + a0) - log(C->n1[i] + a1));
        vector<const float*> L; for (auto& p : lys) L.push_back(p->data()); L.push_back(v.data());
        sc[k] = eval_ly(L, m) + st.tp() + 1 + utf8_len(cands[k]);
    });
    vector<int> idx(cands.size()); for (size_t i = 0; i < idx.size(); i++) idx[i] = (int)i;
    sort(idx.begin(), idx.end(), [&](int a, int b) { return sc[a] < sc[b]; });
    for (int i = 0; i < 15; i++) printf("  top add %d: code=%d obj=%.4f (delta=%+.2f)\n", i, cands[idx[i]], sc[idx[i]], sc[idx[i]] - obj);
    fflush(stdout);

    // Greedily add up to 5 best dig9 contexts (trying pos & z)
    for (int step = 0; step < 5; step++) {
        vector<tuple<int,int,int>> jobs; int nn = (int)st.codes.size();
        unordered_set<int> u2(st.codes.begin(), st.codes.end());
        int cnt = 0;
        for (int ii : idx) {
            int c = cands[ii]; if (u2.count(c)) continue; if (++cnt > 20) break;
            for (int pos : {0, nn/3, 2*nn/3, nn}) for (int z : {25, 45, 60, 75, 95}) jobs.push_back({c, pos, z});
        }
        vector<double> r(jobs.size());
        run_par((int)jobs.size(), [&](int k) {
            auto [c, pos, z] = jobs[k]; State s = st;
            s.codes.insert(s.codes.begin() + pos, c); s.Z.insert(s.Z.begin() + pos, z);
            r[k] = eval_state(s, false) + s.tp();
        });
        int b = (int)(min_element(r.begin(), r.end()) - r.begin());
        if (r[b] < obj - 0.05) {
            auto [c, pos, z] = jobs[b];
            st.codes.insert(st.codes.begin() + pos, c); st.Z.insert(st.Z.begin() + pos, z);
            cur = r[b] - st.tp(); obj = r[b];
            printf("  [ADD code=%d pos=%d z=%d] obj=%.4f (data=%.4f tp=%d n=%zu)\n", c, pos, z, obj, cur, st.tp(), st.codes.size());
            fflush(stdout);
        } else break;
    }
    // Drop any now-redundant contexts
    for (;;) {
        int nn = (int)st.codes.size();
        vector<double> r(nn);
        run_par(nn, [&](int j) { State s = st; s.codes.erase(s.codes.begin()+j); s.Z.erase(s.Z.begin()+j); r[j] = eval_state(s, false) + s.tp(); });
        int b = (int)(min_element(r.begin(), r.end()) - r.begin());
        if (r[b] < obj - 0.01) {
            st.codes.erase(st.codes.begin()+b); st.Z.erase(st.Z.begin()+b);
            cur = r[b] - st.tp(); obj = r[b];
            printf("  [DROP %d] obj=%.4f (data=%.4f tp=%d n=%zu)\n", b, obj, cur, st.tp(), st.codes.size());
            fflush(stdout);
        } else break;
    }
    printf("FINAL pk obj=%.4f (delta=%+.2f vs 9370.8934, code cost=+8 => net=%+.2f)\n", obj, obj - 9370.8934, obj - 9370.8934 + 8);
    save_state("wordle/exp/n/pk1.json", st, cur);
}
