#include "../m/core.h"

// Screen 20+ novel features (both DFS-visible trie lookbacks and string/phonotactic features)
// Test each as:
// (A) replacement for Element 8 (replacing `dbl`) on top of k3.json (and nodbl.json)
// (B) 10th element (adding one context using the new feature with several simple base patterns)

struct ExtraFeats {
    vector<vector<uint8_t>> ex; // [feat_id][dec_idx]
    vector<string> names;
};

static ExtraFeats compute_extra_feats(const string& Y) {
    ExtraFeats ef;
    ef.names = {
        "dbl_orig",       // 0: /(.)\1/.test(s+c)
        "any_rep",        // 1: /(.).*\1/.test(s+c)
        "aba_rep",        // 2: /(.).\1/.test(s+c)
        "set_size",       // 3: new Set(s+c).size
        "dbl_pos",        // 4: (s+c).search(/(.)\1/) + 1 (0=none, 1..4=pos+1)
        "dbl_split",      // 5: /(.)\1/.test(s) + 2*(d>0 && s[d-1]==c)
        "dbl_and_rep",    // 6: /(.)\1/.test(s+c) + 2*/(.).*\1/.test(s+c)
        "vcount",         // 7: number of vowels in s+c
        "suf4_seen",      // 8: has s (depth 4) appeared as w[1..4] of any earlier 5-letter word?
        "suf4_cnt",       // 9: min(7, count of earlier 5-letter words ending in s)
        "sh1_seen",       // 10: has s.slice(1)+c appeared as an earlier prefix in DFS?
        "sib_seen",       // 11: has s.slice(0,-1)+c appeared as an earlier prefix in DFS?
        "del_sum_dfs",    // 12: count of single-char deletions of s+c already seen as prefixes in DFS
        "suf3_c_seen",    // 13: has s.slice(1)+c (or s.slice(2)+c) appeared as suffix of earlier 5-letter word?
        "sibmask_lo",     // 14: bitmask of which of {u,i,o,e,a,y,w,s} were children of s so far (top 5 bits / hash)
        "has_s_child",    // 15: whether 's' was already a child of s (or 'e' or 'y' mask: 3 bits)
        "q2_prev",        // 16: second-to-last child letter q2 (26 if none)
        "prev_w_match",   // 17: last printed word has same char at pos d?
        "parent_k",       // 18: parent's k (capped at 15)
        "suf1_has_c",     // 19: if s.slice(1) was already visited as a prefix in DFS, did it have child c? (0=unseen, 1=no, 2=yes)
        "suf2_has_c",     // 20: same for s.slice(2)
        "s_is_stem",      // 21: has s (length 3 or 4) been seen as suffix of earlier word OR s+'s'/'e'/'d'
        "dbl_char_vc",    // 22: 0=no dbl, 1=vowel dbl, 2=consonant dbl
        "rep_char_vc",    // 23: 0=no rep, 1=vowel rep, 2=consonant rep
        "consec_vc",      // 24: run length of same V/C class ending at c (1..5)
        "c_in_s_pos",     // 25: s.search(c) + 1 (0..4)
    };
    int NF = (int)ef.names.size();
    ef.ex.assign(NF, vector<uint8_t>());
    for (int f = 0; f < NF; f++) ef.ex[f].reserve(310000);

    unordered_set<string> seen_pre;
    unordered_map<string, int> seen_suf4, seen_suf3, seen_suf2;
    unordered_map<string, uint32_t> node_mask; // completed DFS nodes -> child bitmask
    string last_w = "     ";
    auto isv = [&](char ch) { int idx = yidx[(unsigned char)ch]; return idx >= 0 && idx < 6; };

    function<void(string, int)> rec = [&](string s, int pk) {
        int d = (int)s.size(), k = 0, q = -1, q2 = -1;
        uint32_t mask = 0;
        seen_pre.insert(s);
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci]; string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;

            int dbl = 0, dbl_pos = 0, dbl_vc = 0;
            for (int u = 0; u + 1 < (int)sc.size(); u++) if (sc[u] == sc[u+1]) { dbl = 1; dbl_pos = u + 1; dbl_vc = isv(sc[u]) ? 1 : 2; break; }
            int dbl_s = 0;
            for (int u = 0; u + 1 < d; u++) if (s[u] == s[u+1]) dbl_s = 1;
            int any_rep = 0, rep_vc = 0, aba = 0;
            for (int u = 0; u < (int)sc.size(); u++) for (int v = u + 1; v < (int)sc.size(); v++) if (sc[u] == sc[v]) {
                any_rep = 1; rep_vc = isv(sc[u]) ? 1 : 2;
                if (v == u + 2) aba = 1;
            }
            int distinct = 0; uint32_t sm = 0;
            for (char ch : sc) { uint32_t bit = 1u << (ch - 'a'); if (!(sm & bit)) { sm |= bit; distinct++; } }
            int vcnt = 0; for (char ch : sc) if (isv(ch)) vcnt++;
            int run = 1; bool cv = isv(c);
            for (int u = d - 1; u >= 0; u--) { if (isv(s[u]) == cv) run++; else break; }

            int suf4_c = (d == 4) ? min(7, seen_suf4[s]) : 0;
            int sh1 = (d > 0) ? (int)seen_pre.count(s.substr(1) + c) : 0;
            int sib = (d > 0) ? (int)seen_pre.count(s.substr(0, d - 1) + c) : 0;
            int dsum = 0;
            for (int u = 0; u < d; u++) dsum += seen_pre.count(s.substr(0, u) + s.substr(u + 1) + c);
            int suf3c = (d >= 2) ? (seen_suf4.count(sc.substr(sc.size() >= 4 ? sc.size() - 4 : 0)) > 0 ? 1 : 0) : 0;
            if (d == 3) suf3c = seen_suf4.count(sc) > 0 ? 1 : 0;
            else if (d == 4) suf3c = seen_suf3.count(sc.substr(2)) > 0 ? 1 : 0;

            // mask of {e, a, y, s, d}: indices in Y
            int keymask = ((mask >> yidx['e']) & 1) | (((mask >> yidx['y']) & 1) << 1) | (((mask >> yidx['s']) & 1) << 2) | (((mask >> yidx['a']) & 1) << 3);
            int s1hc = 0, s2hc = 0;
            if (d >= 1) { auto it = node_mask.find(s.substr(1)); if (it != node_mask.end()) s1hc = 1 + ((it->second >> ci) & 1); }
            if (d >= 2) { auto it = node_mask.find(s.substr(2)); if (it != node_mask.end()) s2hc = 1 + ((it->second >> ci) & 1); }
            int cpos = 0; auto fpos = s.find(c); if (fpos != string::npos) cpos = 1 + (int)fpos;

            ef.ex[0].push_back(dbl);
            ef.ex[1].push_back(any_rep);
            ef.ex[2].push_back(aba);
            ef.ex[3].push_back(distinct);
            ef.ex[4].push_back(dbl_pos);
            ef.ex[5].push_back(dbl_s + 2 * (d > 0 && s[d-1] == c));
            ef.ex[6].push_back(dbl + 2 * any_rep);
            ef.ex[7].push_back(vcnt);
            ef.ex[8].push_back(suf4_c > 0);
            ef.ex[9].push_back(suf4_c);
            ef.ex[10].push_back(sh1);
            ef.ex[11].push_back(sib);
            ef.ex[12].push_back(dsum);
            ef.ex[13].push_back(suf3c);
            ef.ex[14].push_back(keymask);
            ef.ex[15].push_back(((mask >> yidx['s']) & 1) + 2 * ((mask >> yidx['e']) & 1) + 4 * ((mask >> yidx['y']) & 1));
            ef.ex[16].push_back(q2 < 0 ? 26 : yidx[q2]);
            ef.ex[17].push_back(last_w[d] == c);
            ef.ex[18].push_back(min(15, pk));
            ef.ex[19].push_back(s1hc);
            ef.ex[20].push_back(s2hc);
            ef.ex[21].push_back(d == 4 ? (seen_suf4.count(s) > 0) : (d == 3 ? (seen_suf3.count(s) > 0) : 0));
            ef.ex[22].push_back(dbl_vc);
            ef.ex[23].push_back(rep_vc);
            ef.ex[24].push_back(run);
            ef.ex[25].push_back(cpos);

            if (b) {
                mask |= (1u << ci);
                seen_pre.insert(sc);
                if (d < 4) rec(sc, k);
                else {
                    last_w = sc;
                    seen_suf4[sc.substr(1)]++;
                    seen_suf3[sc.substr(2)]++;
                    seen_suf2[sc.substr(3)]++;
                }
                k++; q2 = q; q = c;
            }
        }
        node_mask[s] = mask;
    };
    rec("", 0);
    return ef;
}

int main() {
    NTH = 8;
    load_words();
    string Y; State st = load_state("wordle/exp/m/k3.json", Y);
    build_decisions(Y);
    auto ef = compute_extra_feats(Y);
    double base = eval_state(st);
    printf("BASE k3.json: data=%.4f tp=%d obj=%.4f\n\n", base, st.tp(), base + st.tp());
    auto lys = get_lys(st);

    // Test each feature as a NEW 10th element added to several base patterns (single context addition!)
    // Base patterns (code without digit 9): 0 (just feat), 1 (c + feat), 2 (c:V + feat), 729 (d||c + feat),
    // 730 (c + d||c + feat), 1459 (c + d||c:V + feat), 82 (c + p3 + feat), 811 (c + p3 + d||c + feat), 2188 (c + k + feat)
    vector<int> bpats = {0, 1, 2, 729, 730, 1459, 82, 811, 2188, 1540};
    vector<int> zs = {40, 60, 75, 95};
    printf("=== ADDING 1 CONTEXT WITH NEW 10TH ELEMENT (raw data delta, excl T+P+code) ===\n");
    for (int f = 0; f < (int)ef.names.size(); f++) {
        // Put ef.ex[f] into D[i].ex[9]
        for (int i = 0; i < N_DEC; i++) D[i].ex[9] = ef.ex[f][i];
        CACHE.cnt.clear(); CACHE.cnt_lru.clear(); CACHE.ly.clear(); CACHE.ly_lru.clear();
        // Actually reuse lys for existing 30 contexts!
        vector<tuple<int, int>> jobs;
        for (int bp : bpats) for (int z : zs) jobs.push_back({bp + 19683, z});
        vector<double> sc(jobs.size());
        run_par((int)jobs.size(), [&](int k) {
            auto [code, z] = jobs[k];
            auto C = build_cnt(code);
            MP m = st.m; int n = (int)st.codes.size();
            double I = I_of(m, z), a1 = A1_of(m, z), a0 = A0_of(m, n, z);
            vector<float> v(N_DEC);
            for (int i = 0; i < N_DEC; i++) v[i] = (float)(log(C->n0[i] * I + a0) - log(C->n1[i] + a1));
            vector<const float*> L; for (auto& p : lys) L.push_back(p->data()); L.push_back(v.data());
            sc[k] = eval_ly(L, m) - base;
        });
        int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
        printf("  [%2d] %-14s best_delta=%+7.2f B  (base_pat=%4d z=%d)\n", f, ef.names[f].c_str(), sc[b], get<0>(jobs[b]) - 19683, get<1>(jobs[b]));
        fflush(stdout);
    }

    // ALSO test replacing Element 8 (dbl) directly in k3.json for each feature (same contexts, Z retune on dbl contexts)!
    printf("\n=== REPLACING ELEMENT 8 (dbl) DIRECTLY IN k3.json ===\n");
    for (int f = 0; f < (int)ef.names.size(); f++) {
        for (int i = 0; i < N_DEC; i++) D[i].ex[8] = ef.ex[f][i];
        CACHE.cnt.clear(); CACHE.cnt_lru.clear(); CACHE.ly.clear(); CACHE.ly_lru.clear();
        double v = eval_state(st, false);
        printf("  [%2d] %-14s direct_swap=%+7.2f B (data %.2f)\n", f, ef.names[f].c_str(), v - base, v);
        fflush(stdout);
    }
}
