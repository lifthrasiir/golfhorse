#include <bits/stdc++.h>
using namespace std;

// Fast exact simulator for ten-hundred trie-DFS semi-static logistic mixer
struct ModelCfg {
    string ord = "oeiauyrlhntspgwcmdkfbvzxjq";
    vector<int> orders = {1, 2, 3, 5};
    double p0 = 3.0, p1 = 1.0;
    double inc0 = 6.0, inc1 = 6.0;
    double decay0 = 1.0, decay1 = 1.0; // multiply opposite count by decay
    int vthresh = 7; // l < vthresh is vowel (1-based l: 1..6 => vthresh=7)
    int mshift = 3;  // ~l >> mshift
    int wb = 3;
    double lev_div = 7.0, lev_off = -0.5;
    int wkey_mode = 0; // 0: [K/0, j, v<s, !v[j]], 1: [K/0, j, v<s, !s[j]], 2: [K/0, j, v<s], 3: [K/0, j, v<s, !v[j], K>6], 4: [K/0, j, v<s, s.len>2]
    int class_mode = 0; // 0: l<vthresh (2 classes), 1: l/7 (4 classes), 2: l/9 (3 classes)
    bool add_depth = false;
    bool add_ord0 = false;
    bool add_prev_sib = false;
    bool add_su_mix = false; // u.slice(-j) + s.slice(-1)
    bool use_count_prior_j = false; // [j, 1]
    double bias_t0 = 1.0;
};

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

struct Row {
    vector<pair<int, double>> feats; // (wkey_id, stretch = -log(c0/c1))
    int bit;
    int type; // 0=E, 1=M, 2=L
};

struct EvalResult {
    double cont_b141;
    double quant_b141;
    double side_b141;
    double total_b141;
    int nk;
    int nbits;
};

EvalResult evaluate(const ModelCfg& cfg, int iters = 250, bool do_quant = true, bool do_pair = false) {
    unordered_map<string, pair<double, double>> counts;
    counts.reserve(65536);
    unordered_map<string, int> wkid;
    vector<Row> rows;
    rows.reserve(22000);

    auto get_slice = [](const string& v, int j) -> string {
        if (j == 0) return v;
        if (j < 0) {
            int pos = -j;
            if (pos >= (int)v.size()) return "";
            return v.substr(pos);
        }
        if (j >= (int)v.size()) return v;
        return v.substr(v.size() - j);
    };

    auto decide = [&](int K, const string& s, const string& u, int bit, int prev_l) {
        Row row;
        row.bit = bit;
        row.type = (K == 0 ? 0 : (K < 0 ? 1 : 2));
        vector<pair<double,double>*> used;

        string kstr = to_string(K);
        int ktype = (K == 0 ? 0 : (K < 0 ? 1 : 2));

        auto add_feat = [&](const string& ckey, const string& wkey, double p0, double p1) {
            auto it = counts.find(ckey);
            pair<double,double>* ptr;
            if (it == counts.end()) {
                ptr = &(counts[ckey] = {p0, p1});
            } else {
                ptr = &it->second;
            }
            int wid;
            auto wit = wkid.find(wkey);
            if (wit == wkid.end()) {
                wid = wkid.size();
                wkid[wkey] = wid;
            } else wid = wit->second;
            row.feats.push_back({wid, -log(ptr->first / ptr->second)});
            used.push_back(ptr);
        };

        for (int j : cfg.orders) {
            for (int vi = 0; vi < 2; vi++) {
                const string& v = (vi == 0 ? s : u);
                // JS: v < s: for s='' and u="3", "3" < "" is false! For s="a" and u="30", "30" < "a" is true!
                bool v_lt_s = (vi == 1 && !s.empty());
                bool not_vj;
                if (j < 0) not_vj = true; // v[-9] is undefined => !v[-9] is true
                else not_vj = (j >= (int)v.size());
                bool not_sj = (j < 0) ? true : (j >= (int)s.size());

                string ckey = kstr + get_slice(v, j) + to_string(j);
                string wkey;
                if (cfg.wkey_mode == 0) {
                    wkey = to_string(ktype) + "," + to_string(j) + "," + (v_lt_s?"1":"0") + "," + (not_vj?"1":"0");
                } else if (cfg.wkey_mode == 1) {
                    wkey = to_string(ktype) + "," + to_string(j) + "," + (v_lt_s?"1":"0") + "," + (not_sj?"1":"0");
                } else if (cfg.wkey_mode == 2) {
                    wkey = to_string(ktype) + "," + to_string(j) + "," + (v_lt_s?"1":"0");
                } else if (cfg.wkey_mode == 3) {
                    wkey = to_string(ktype) + "," + to_string(j) + "," + (v_lt_s?"1":"0") + "," + (not_vj?"1":"0") + "," + (K>6?"1":"0");
                } else if (cfg.wkey_mode == 4) {
                    wkey = to_string(ktype) + "," + to_string(j) + "," + (v_lt_s?"1":"0") + "," + (s.size()>2?"1":"0");
                }
                double pp0 = cfg.use_count_prior_j ? max(1.0, (double)abs(j)) : cfg.p0;
                add_feat(ckey, wkey, pp0, cfg.p1);
            }
        }
        if (cfg.add_depth) {
            string ckey = "D" + kstr + "_" + to_string(s.size());
            string wkey = "D" + to_string(ktype) + "," + (s.size()>2?"1":"0");
            add_feat(ckey, wkey, cfg.p0, cfg.p1);
        }
        if (cfg.add_ord0) {
            string ckey = "Z" + kstr;
            string wkey = "Z" + to_string(ktype);
            add_feat(ckey, wkey, cfg.p0, cfg.p1);
        }
        if (cfg.add_prev_sib) {
            string ckey = "P" + kstr + "_" + to_string(prev_l);
            string wkey = "P" + to_string(ktype);
            add_feat(ckey, wkey, cfg.p0, cfg.p1);
        }
        if (cfg.add_su_mix) {
            string ckey = "X" + kstr + "_" + get_slice(u, 3) + get_slice(s, 1);
            string wkey = "X" + to_string(ktype) + "," + (s.size()>2?"1":"0");
            add_feat(ckey, wkey, cfg.p0, cfg.p1);
        }

        // Update counts
        for (auto* ptr : used) {
            if (bit) {
                ptr->second += cfg.inc1;
                ptr->first *= cfg.decay0;
            } else {
                ptr->first += cfg.inc0;
                ptr->second *= cfg.decay1;
            }
        }
        rows.push_back(move(row));
    };

    function<void(const string&, const string&)> dfs = [&](const string& s, const string& u) {
        int l = -1;
        while (true) {
            ++l;
            int bit_l;
            if (l == 0) bit_l = WSET.count(s) ? 1 : 0;
            else bit_l = PSET.count(s + cfg.ord[l - 1]) ? 1 : 0;
            decide(l, s, u, bit_l, l);
            if (!bit_l) continue;
            // Found! Recurse if l > 0
            if (l > 0) {
                string nu = u;
                if (cfg.class_mode == 0) nu += (l < cfg.vthresh ? '1' : '0');
                else if (cfg.class_mode == 1) nu += char('0' + (l / 7));
                else if (cfg.class_mode == 2) nu += char('0' + (l / 9));
                dfs(s + cfg.ord[l - 1], nu);
            }
            // M decision: is there any remaining child after l?
            int has_more = 0;
            for (int k = l; k < 26; k++) {
                if (PSET.count(s + cfg.ord[k])) { has_more = 1; break; }
            }
            int mk = (~l) >> cfg.mshift;
            decide(mk, s, u, has_more, l);
            if (!has_more) break;
        }
    };

    dfs("", "3");

    int nk = wkid.size();
    double bias = -log(cfg.bias_t0);
    auto calc_cost_bits = [&](const vector<double>& w) {
        double tot = 0.0;
        for (const auto& r : rows) {
            double dot = bias;
            for (const auto& f : r.feats) dot += w[f.first] * f.second;
            if (r.bit) tot += (dot > 20 ? 0.0 : (dot < -20 ? -dot : log1p(exp(-dot))));
            else tot += (dot < -20 ? 0.0 : (dot > 20 ? dot : log1p(exp(dot))));
        }
        return tot / log(2.0);
    };

    // Adam optimization
    vector<double> w(nk, 0.2), m(nk, 0.0), v(nk, 0.0), g(nk, 0.0);
    double b1 = 0.9, b2 = 0.999, b1p = 1.0, b2p = 1.0;
    for (int it = 1; it <= iters; it++) {
        fill(g.begin(), g.end(), 0.0);
        for (const auto& r : rows) {
            double dot = bias;
            for (const auto& f : r.feats) dot += w[f.first] * f.second;
            double p = 1.0 / (1.0 + exp(-dot));
            double d = p - r.bit;
            for (const auto& f : r.feats) g[f.first] += d * f.second;
        }
        b1p *= b1; b2p *= b2;
        double s1 = 1.0 / (1.0 - b1p), s2 = 1.0 / (1.0 - b2p);
        for (int k = 0; k < nk; k++) {
            m[k] = b1 * m[k] + (1.0 - b1) * g[k];
            v[k] = b2 * v[k] + (1.0 - b2) * g[k] * g[k];
            w[k] -= 0.02 * (m[k] * s1) / (sqrt(v[k] * s2) + 1e-8);
        }
    }
    double cont_bits = calc_cost_bits(w);
    double lg141 = log2(141.0);
    double quant_bits = cont_bits;

    if (do_quant) {
        int nl = 1 << cfg.wb;
        vector<double> L(nl);
        for (int i = 0; i < nl; i++) L[i] = i / cfg.lev_div + cfg.lev_off;
        vector<int> q(nk);
        vector<double> wq(nk);
        for (int k = 0; k < nk; k++) {
            int bi = 0;
            for (int i = 1; i < nl; i++) if (fabs(L[i] - w[k]) < fabs(L[bi] - w[k])) bi = i;
            q[k] = bi; wq[k] = L[bi];
        }
        double best = calc_cost_bits(wq);
        for (int pass = 0; pass < 4; pass++) {
            bool imp = false;
            for (int k = 0; k < nk; k++) {
                int orig_q = q[k];
                for (int d : {-3,-2,-1,1,2,3}) {
                    int ni = orig_q + d;
                    if (ni < 0 || ni >= nl) continue;
                    wq[k] = L[ni];
                    double c = calc_cost_bits(wq);
                    if (c < best - 1e-9) { best = c; q[k] = ni; orig_q = ni; imp = true; }
                    else wq[k] = L[orig_q];
                }
            }
            if (!imp) break;
        }
        quant_bits = best;
    }

    double side_b = (nk * cfg.wb) / lg141;
    return {cont_bits / lg141, quant_bits / lg141, side_b, quant_bits / lg141 + side_b, nk, (int)rows.size()};
}

int main() {
    load_words("../golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1/ten-hundred/ten-hundred.txt");
    ModelCfg base;
    auto r0 = evaluate(base, 300, true);
    printf("VERIFY BASELINE: nbits=%d nk=%d cont=%.2f quant=%.2f side=%.2f TOTAL141=%.2f (+395=%.2f)\n",
           r0.nbits, r0.nk, r0.cont_b141, r0.quant_b141, r0.side_b141, r0.total_b141, r0.total_b141 + 395);

    auto run = [&](const string& name, ModelCfg c, int code_d = 0) {
        auto r = evaluate(c, 250, true);
        printf("%-36s data=%7.2f side=%5.2f(nk=%2d) codeΔ=%+3d => EST=%7.2f (Δ=%+6.2f)\n",
               name.c_str(), r.quant_b141, r.side_b141, r.nk, code_d,
               395 + code_d + r.total_b141, (code_d + r.total_b141) - r0.total_b141);
    };

    printf("\n=== 1. PRIORS & ASYMMETRIC INCREMENTS ===\n");
    for (auto [p0, p1, i0, i1, cd] : vector<tuple<double,double,double,double,int>>{
        {2,1, 1,2, 1}, {3,1, 1,2, 1}, {2,1, 2,3, 4}, {3,1, 4,8, 4}, {3,1, 5,8, 4},
        {3,1, 5,9, 4}, {3,1, 4,9, 4}, {3,1, 6,9, 4}, {3,1, 7,5, 4}, {3,1, 8,5, 4},
        {3,1, 6,8, 4}, {3,1, 5,7, 4}, {4,1, 8,8, 0}, {4,1, 7,7, 0}, {5,2, 9,9, 0},
        {2,1, 5,5, 0}, {3,2, 8,8, 0}, {1,1, 4,4, 0}, {3,1, 5,5, 0}, {3,1, 7,7, 0},
        {4,1, 6,9, 4}, {5,1, 8,8, 0}, {3,1, 6,12, 5}, {2,1, 3,6, 4}
    }) {
        ModelCfg c = base; c.p0=p0; c.p1=p1; c.inc0=i0; c.inc1=i1;
        char buf[64]; sprintf(buf, "p=[%.0f,%.0f] inc=(%.0f,%.0f)", p0, p1, i0, i1);
        run(buf, c, cd);
    }

    printf("\n=== 2. COUNT DECAY ===\n");
    for (double dec : {0.98, 0.95, 0.92, 0.90, 0.85}) {
        ModelCfg c = base; c.decay0 = dec; c.decay1 = dec;
        char buf[64]; sprintf(buf, "decay=%.2f (both)", dec);
        run(buf, c, 12);
    }

    printf("\n=== 3. ORDERS ===\n");
    for (auto [ords, name, cd] : vector<tuple<vector<int>,string,int>>{
        {{1,2,3,4}, "[1,2,3,4]", 0},
        {{1,2,3,6}, "[1,2,3,6]", 0},
        {{1,2,4,6}, "[1,2,4,6]", 0},
        {{0,1,2,3}, "[0,1,2,3]", 0},
        {{0,1,2,4}, "[0,1,2,4]", 0},
        {{0,1,2,5}, "[0,1,2,5]", 0},
        {{-9,1,2,3}, "[-9,1,2,3]", 1},
        {{-9,1,2,4}, "[-9,1,2,4]", 1},
        {{-9,1,2,5}, "[-9,1,2,5]", 1},
        {{-9,1,2,3,5}, "[-9,1,2,3,5]", 3},
        {{0,1,2,3,5}, "[0,1,2,3,5]", 2},
        {{1,2,3}, "[1,2,3]", -2},
        {{0,1,2}, "[0,1,2]", -2},
    }) {
        ModelCfg c = base; c.orders = ords;
        run("ord=" + name, c, cd);
    }

    printf("\n=== 4. EXTRA FEATURES / WEIGHT KEYS / M-KEY / CLASS ===\n");
    { ModelCfg c = base; c.add_depth = true; run("+depth", c, 15); }
    { ModelCfg c = base; c.add_ord0 = true; run("+ord0 (single)", c, 10); }
    { ModelCfg c = base; c.add_prev_sib = true; run("+prev_sib", c, 15); }
    { ModelCfg c = base; c.add_su_mix = true; run("+u3+s1 mix", c, 20); }
    { ModelCfg c = base; c.use_count_prior_j = true; run("prior=[j,1]", c, 0); }
    { ModelCfg c = base; c.wkey_mode = 1; run("wkey=!s[j]", c, 0); }
    { ModelCfg c = base; c.wkey_mode = 2; run("wkey=no !v[j]", c, -6); }
    { ModelCfg c = base; c.wkey_mode = 3; run("wkey=+K>6", c, 4); }
    { ModelCfg c = base; c.wkey_mode = 4; run("wkey=s.len>2", c, 4); }
    { ModelCfg c = base; c.mshift = 2; run("M=~l>>2", c, 0); }
    { ModelCfg c = base; c.mshift = 4; run("M=~l>>4", c, 0); }
    { ModelCfg c = base; c.vthresh = 6; run("vowel l<6", c, 0); }
    { ModelCfg c = base; c.vthresh = 8; run("vowel l<8", c, 0); }
    { ModelCfg c = base; c.class_mode = 1; run("4-class l/7|0", c, 0); }
    { ModelCfg c = base; c.class_mode = 2; run("3-class l/9|0", c, 0); }
    return 0;
}
