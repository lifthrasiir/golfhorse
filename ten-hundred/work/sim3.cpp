#include <bits/stdc++.h>
using namespace std;

vector<string> WORDS;
unordered_set<string> WSET, PSET;

void load_words(const string& path) {
    ifstream fin(path);
    string w;
    while (fin >> w) {
        WORDS.push_back(w);
        WSET.insert(w);
        for (size_t i = 0; i <= w.size(); i++) PSET.insert(w.substr(0, i));
    }
}

string sl(const string& v, int j) {
    if (j == 0) return v;
    if (j < 0) return (-j >= (int)v.size()) ? "" : v.substr(-j);
    return (j >= (int)v.size()) ? v : v.substr(v.size() - j);
}

struct Row { vector<pair<int, double>> feats; int bit; };

struct TestCfg {
    string ord = "oeiauyrlhntspgwcmdkfbvzxjq";
    vector<int> orders = {1, 2, 3, 5};
    bool drop_plus_j = false;
    bool u_starts_empty = false; // u="" instead of "3"
    double p0 = 3.0, p1 = 1.0, inc = 6.0;
    double p0_E = -1, p1_E = -1, p0_M = -1, p1_M = -1; // optional type-specific
    int m_mode = 0; // 0: ~l>>3, 1: ~l/5, 2: ~l/6, 3: ~l/7, 4: ~l/9, 5: ~l/10, 6: l>7?-2:-1, 7: l>9?-2:-1, 8: -(l>0)-(l>7)-(l>15)
    int nl = 8;
    vector<double> levels; // if empty, use i/7 - 0.5
};

pair<double, double> eval_cfg(const TestCfg& cfg, int iters = 250) {
    unordered_map<string, pair<double, double>> counts;
    counts.reserve(65536);
    unordered_map<string, int> wkid;
    vector<Row> rows;
    rows.reserve(22000);

    auto decide = [&](int K, const string& s, const string& u, int bit) {
        Row row; row.bit = bit;
        vector<pair<double,double>*> used;
        int kt = (K == 0 ? 0 : (K < 0 ? 1 : 2));
        string ks = to_string(K);
        double pp0 = cfg.p0, pp1 = cfg.p1;
        if (kt == 0 && cfg.p0_E > 0) { pp0 = cfg.p0_E; pp1 = cfg.p1_E; }
        if (kt == 1 && cfg.p0_M > 0) { pp0 = cfg.p0_M; pp1 = cfg.p1_M; }

        for (int j : cfg.orders) {
            for (int vi = 0; vi < 2; vi++) {
                const string& v = (vi == 0 ? s : u);
                bool v_lt_s = (vi == 1 && !s.empty() && !v.empty());
                bool not_vj = (j >= (int)v.size());
                string ckey = ks + sl(v, j) + (cfg.drop_plus_j ? "" : to_string(j));
                if (cfg.drop_plus_j && vi == 1 && v.empty()) ckey = ks; // exact JS behavior
                string wkey = to_string(kt) + "," + to_string(j) + "," + (v_lt_s?"1":"0") + "," + (not_vj?"1":"0");
                auto it = counts.find(ckey);
                pair<double,double>* ptr = (it == counts.end()) ? &(counts[ckey] = {pp0, pp1}) : &it->second;
                auto wit = wkid.find(wkey);
                int wid = (wit == wkid.end()) ? (wkid[wkey] = wkid.size()) : wit->second;
                row.feats.push_back({wid, -log(ptr->first / ptr->second)});
                used.push_back(ptr);
            }
        }
        for (auto* ptr : used) {
            if (bit) ptr->second += cfg.inc;
            else ptr->first += cfg.inc;
        }
        rows.push_back(move(row));
    };

    function<void(const string&, const string&)> dfs = [&](const string& s, const string& u) {
        int l = -1;
        while (true) {
            ++l;
            int bit_l = (l == 0) ? (WSET.count(s) ? 1 : 0) : (PSET.count(s + cfg.ord[l - 1]) ? 1 : 0);
            decide(l, s, u, bit_l);
            if (!bit_l) continue;
            if (l > 0) dfs(s + cfg.ord[l - 1], u + (l < 7 ? '1' : '0'));
            int has_more = 0;
            for (int k = l; k < 26; k++) if (PSET.count(s + cfg.ord[k])) { has_more = 1; break; }
            int mk = (~l) >> 3;
            if (cfg.m_mode == 1) mk = (~l) / 5 - 1;
            else if (cfg.m_mode == 2) mk = (~l) / 6 - 1;
            else if (cfg.m_mode == 3) mk = (~l) / 7 - 1;
            else if (cfg.m_mode == 4) mk = (~l) / 9 - 1;
            else if (cfg.m_mode == 5) mk = (~l) / 10 - 1;
            else if (cfg.m_mode == 6) mk = (l > 7 ? -2 : -1);
            else if (cfg.m_mode == 7) mk = (l > 9 ? -2 : -1);
            else if (cfg.m_mode == 8) mk = -(l > 0) - (l > 7) - (l > 15) - 1;
            decide(mk, s, u, has_more);
            if (!has_more) break;
        }
    };
    dfs("", cfg.u_starts_empty ? "" : "3");

    int nk = wkid.size();
    auto calc_bits = [&](const vector<double>& w) {
        double tot = 0;
        for (const auto& r : rows) {
            double dot = 0;
            for (const auto& f : r.feats) dot += w[f.first] * f.second;
            if (r.bit) tot += (dot > 20 ? 0.0 : (dot < -20 ? -dot : log1p(exp(-dot))));
            else tot += (dot < -20 ? 0.0 : (dot > 20 ? dot : log1p(exp(dot))));
        }
        return tot / log(2.0);
    };

    vector<double> w(nk, 0.2), m(nk, 0.0), v(nk, 0.0), g(nk, 0.0);
    double b1p = 1.0, b2p = 1.0;
    for (int it = 1; it <= iters; it++) {
        fill(g.begin(), g.end(), 0.0);
        for (const auto& r : rows) {
            double dot = 0;
            for (const auto& f : r.feats) dot += w[f.first] * f.second;
            double d = 1.0 / (1.0 + exp(-dot)) - r.bit;
            for (const auto& f : r.feats) g[f.first] += d * f.second;
        }
        b1p *= 0.9; b2p *= 0.999;
        double s1 = 1.0 / (1.0 - b1p), s2 = 1.0 / (1.0 - b2p);
        for (int k = 0; k < nk; k++) {
            m[k] = 0.9 * m[k] + 0.1 * g[k];
            v[k] = 0.999 * v[k] + 0.001 * g[k] * g[k];
            w[k] -= 0.02 * (m[k] * s1) / (sqrt(v[k] * s2) + 1e-8);
        }
    }

    vector<double> L = cfg.levels;
    if (L.empty()) {
        for (int i = 0; i < cfg.nl; i++) L.push_back(i / 7.0 - 0.5);
    }
    int nl = L.size();
    vector<int> q(nk); vector<double> wq(nk);
    for (int k = 0; k < nk; k++) {
        int bi = 0;
        for (int i = 1; i < nl; i++) if (fabs(L[i] - w[k]) < fabs(L[bi] - w[k])) bi = i;
        q[k] = bi; wq[k] = L[bi];
    }
    double best = calc_bits(wq);
    for (int pass = 0; pass < 4; pass++) {
        bool imp = false;
        for (int k = 0; k < nk; k++) {
            int oq = q[k];
            for (int d : {-3,-2,-1,1,2,3}) {
                int ni = oq + d; if (ni < 0 || ni >= nl) continue;
                wq[k] = L[ni]; double c = calc_bits(wq);
                if (c < best - 1e-9) { best = c; q[k] = ni; oq = ni; imp = true; }
                else wq[k] = L[oq];
            }
        }
        if (!imp) break;
    }
    double lg142 = log2(142.0);
    return {best / lg142, (nk * log2((double)nl)) / lg142};
}

int main() {
    load_words("../golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1/ten-hundred/ten-hundred.txt");
    TestCfg base;
    auto [bd, bs] = eval_cfg(base);
    double btot = 394 + bd + bs;
    printf("BASE (@142, code=394): data=%.2f side=%.2f => TOTAL=%.2f\n", bd, bs, btot);

    auto run = [&](const string& name, TestCfg c, int cd = 0) {
        auto [d, s] = eval_cfg(c);
        double tot = 394 + cd + d + s;
        printf("%-32s data=%7.2f side=%5.2f cd=%+3d => TOTAL=%7.2f (Δ=%+6.2f)\n",
               name.c_str(), d, s, cd, tot, tot - btot);
    };

    { TestCfg c = base; c.drop_plus_j = true; run("drop +j in ckey", c, -2); }
    { TestCfg c = base; c.u_starts_empty = true; run("u starts empty", c, 0); }

    printf("\n--- M-keys ---\n");
    for (int m = 1; m <= 8; m++) {
        TestCfg c = base; c.m_mode = m;
        run("m_mode=" + to_string(m), c, m<=5?1:2);
    }

    printf("\n--- Level formulas (8 levels, 7 levels, 6 levels, 5 levels) ---\n");
    auto test_lev = [&](const string& name, int nl, function<double(int)> f, int cd=0) {
        TestCfg c = base; c.nl = nl;
        for (int i = 0; i < nl; i++) {
            double v = f(i);
            if (fabs(v) < 1e-9) return;
            c.levels.push_back(v);
        }
        run(name, c, cd);
    };
    test_lev("8: m/7-.5", 8, [](int m){return m/7.0-.5;}, 0);
    test_lev("8: m/8-.4", 8, [](int m){return m/8.0-.4;}, 0);
    test_lev("8: m/8-.5", 8, [](int m){return m/8.0-.5;}, 0);
    test_lev("8: m/6-.5", 8, [](int m){return m/6.0-.5;}, 0);
    test_lev("8: m/6-.6", 8, [](int m){return m/6.0-.6;}, 0);
    test_lev("8: m/7-.4", 8, [](int m){return m/7.0-.4;}, 0);
    test_lev("8: m/7-.6", 8, [](int m){return m/7.0-.6;}, 0);
    test_lev("8: m/9-.4", 8, [](int m){return m/9.0-.4;}, 0);
    test_lev("7: m/6-.4", 7, [](int m){return m/6.0-.4;}, 2);
    test_lev("7: m/5-.5", 7, [](int m){return m/5.0-.5;}, 2);
    test_lev("6: m/5-.5", 6, [](int m){return m/5.0-.5;}, 2);
    test_lev("6: m/5-.4", 6, [](int m){return m/5.0-.4;}, 2);
    test_lev("6: m/4-.5", 6, [](int m){return m/4.0-.5;}, 2);
    test_lev("5: m/4-.4", 5, [](int m){return m/4.0-.4;}, 2);
    test_lev("5: m/3-.5", 5, [](int m){return m/3.0-.5;}, 2);

    printf("\n--- Type-dependent priors ---\n");
    { TestCfg c = base; c.p0_E = 1; c.p1_E = 1; run("E=[1,1], M/L=[3,1]", c, 4); }
    { TestCfg c = base; c.p0_E = 2; c.p1_E = 1; run("E=[2,1], M/L=[3,1]", c, 4); }
    { TestCfg c = base; c.p0_M = 1; c.p1_M = 1; run("M=[1,1], E/L=[3,1]", c, 4); }
    { TestCfg c = base; c.p0_M = 2; c.p1_M = 2; run("M=[2,2], E/L=[3,1]", c, 4); }
    { TestCfg c = base; c.p0_E = 2; c.p1_E = 2; c.p0_M = 2; c.p1_M = 2; run("E/M=[2,2], L=[3,1]", c, 5); }
    return 0;
}
