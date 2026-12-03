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

struct Row {
    vector<pair<int, double>> feats;
    int bit;
};

struct EvalRes {
    double cont, quant, side, total;
    int nk;
};

string sl(const string& v, int j) {
    if (j == 0) return v;
    if (j < 0) return (-j >= (int)v.size()) ? "" : v.substr(-j);
    return (j >= (int)v.size()) ? v : v.substr(v.size() - j);
}

// Generic evaluator taking a feature-generator callback
EvalRes eval_custom(
    const string& ord,
    function<void(int K, const string& s, const string& u, int l,
                  function<void(const string&, const string&, double, double)> emit)> feat_fn,
    double inc0 = 6.0, double inc1 = 6.0, int wb = 3, double ldiv = 7.0, double loff = -0.5,
    int iters = 250, double bias_t0 = 1.0
) {
    unordered_map<string, pair<double, double>> counts;
    counts.reserve(65536);
    unordered_map<string, int> wkid;
    vector<Row> rows;
    rows.reserve(22000);

    auto decide = [&](int K, const string& s, const string& u, int bit, int l) {
        Row row; row.bit = bit;
        vector<pair<double,double>*> used;
        feat_fn(K, s, u, l, [&](const string& ckey, const string& wkey, double p0, double p1) {
            auto it = counts.find(ckey);
            pair<double,double>* ptr = (it == counts.end()) ? &(counts[ckey] = {p0, p1}) : &it->second;
            auto wit = wkid.find(wkey);
            int wid = (wit == wkid.end()) ? (wkid[wkey] = wkid.size()) : wit->second;
            row.feats.push_back({wid, -log(ptr->first / ptr->second)});
            used.push_back(ptr);
        });
        for (auto* ptr : used) {
            if (bit) ptr->second += inc1;
            else ptr->first += inc0;
        }
        rows.push_back(move(row));
    };

    function<void(const string&, const string&)> dfs = [&](const string& s, const string& u) {
        int l = -1;
        while (true) {
            ++l;
            int bit_l = (l == 0) ? (WSET.count(s) ? 1 : 0) : (PSET.count(s + ord[l - 1]) ? 1 : 0);
            decide(l, s, u, bit_l, l);
            if (!bit_l) continue;
            if (l > 0) dfs(s + ord[l - 1], u + (l < 7 ? '1' : '0'));
            int has_more = 0;
            for (int k = l; k < 26; k++) if (PSET.count(s + ord[k])) { has_more = 1; break; }
            decide((~l) >> 3, s, u, has_more, l);
            if (!has_more) break;
        }
    };
    dfs("", "3");

    int nk = wkid.size();
    double bias = -log(bias_t0);
    auto calc_bits = [&](const vector<double>& w) {
        double tot = 0;
        for (const auto& r : rows) {
            double dot = bias;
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
            double dot = bias;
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
    double cont = calc_bits(w) / log2(141.0);
    int nl = 1 << wb;
    vector<double> L(nl);
    for (int i = 0; i < nl; i++) L[i] = i / ldiv + loff;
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
    double quant = best / log2(141.0);
    double side = (nk * wb) / log2(141.0);
    return {cont, quant, side, quant + side, nk};
}

int main() {
    load_words("../golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1/ten-hundred/ten-hundred.txt");
    string ord = "oeiauyrlhntspgwcmdkfbvzxjq";

    auto make_streams = [](vector<int> orders, int mode) {
        return [=](int K, const string& s, const string& u, int l,
                   function<void(const string&, const string&, double, double)> emit) {
            int kt = (K == 0 ? 0 : (K < 0 ? 1 : 2));
            string ks = to_string(K);
            vector<string> vs;
            if (mode == 0) vs = {s, u}; // baseline
            else if (mode == 1) vs = {s, u + sl(s, 1)}; // replace u with u + last_char
            else if (mode == 2) vs = {s, u, u + sl(s, 1)}; // 3 streams: s, u, u+last_char
            else if (mode == 3) vs = {s, u + sl(s, 2)}; // replace u with u + last_2_chars
            else if (mode == 4) vs = {s, u + sl(s, 1), sl(s, 1) + u};
            else if (mode == 5) { // s, and u with last char replacing last bit of u!
                string u2 = u.empty() ? "" : (u.substr(0, u.size()-1) + sl(s, 1));
                vs = {s, u2};
            }
            else if (mode == 6) { // s, u, and s[0]+u
                string f0 = s.empty() ? "" : s.substr(0, 1);
                vs = {s, u, f0 + u};
            }
            else if (mode == 7) { // s, and u_interleaved_tail: u + sl(s,1) for j>1, u for j=1
                vs = {s, u};
            }
            for (int j : orders) {
                for (int vi = 0; vi < (int)vs.size(); vi++) {
                    string v = vs[vi];
                    if (mode == 7 && vi == 1 && j >= 2) v = u + sl(s, 1);
                    bool v_lt_s = (vi > 0 && !s.empty());
                    string tag = (vs.size() == 2) ? (v_lt_s ? "1" : "0") : to_string(vi);
                    bool not_vj = (j < 0) ? true : (j >= (int)v.size());
                    emit(ks + sl(v, j) + to_string(j) + (vs.size()>2 ? ("_"+to_string(vi)) : ""),
                         to_string(kt) + "," + to_string(j) + "," + tag + "," + (not_vj?"1":"0"),
                         3.0, 1.0);
                }
            }
        };
    };

    auto r0 = eval_custom(ord, make_streams({1,2,3,5}, 0));
    auto show = [&](const string& name, EvalRes r, int cd) {
        printf("%-36s cont=%7.2f data=%7.2f side=%5.2f(nk=%2d) cd=%+3d => EST=%7.2f (Δ=%+6.2f)\n",
               name.c_str(), r.cont, r.quant, r.side, r.nk, cd,
               395 + cd + r.total, (cd + r.total) - r0.total);
    };

    show("0: [s,u] {1,2,3,5}", r0, 0);
    show("1: [s, u+s[-1]] {1,2,3,5}", eval_custom(ord, make_streams({1,2,3,5}, 1)), 12);
    show("1b: [s, u+s[-1]] {1,2,3,4}", eval_custom(ord, make_streams({1,2,3,4}, 1)), 12);
    show("1c: [s, u+s[-1]] {1,2,3,6}", eval_custom(ord, make_streams({1,2,3,6}, 1)), 12);
    show("1d: [s, u+s[-1]] {1,2,4,6}", eval_custom(ord, make_streams({1,2,4,6}, 1)), 12);
    show("1e: [s, u+s[-1]] {1,3,4,6}", eval_custom(ord, make_streams({1,3,4,6}, 1)), 12);
    show("2: [s, u, u+s[-1]] {1,2,3,5}", eval_custom(ord, make_streams({1,2,3,5}, 2)), 14);
    show("2b: [s, u, u+s[-1]] {1,2,3}", eval_custom(ord, make_streams({1,2,3}, 2)), 12);
    show("2c: [s, u, u+s[-1]] {1,2,4}", eval_custom(ord, make_streams({1,2,4}, 2)), 12);
    show("3: [s, u+s[-2]] {1,2,3,5}", eval_custom(ord, make_streams({1,2,3,5}, 3)), 12);
    show("5: [s, u[:-1]+s[-1]] {1,2,3,5}", eval_custom(ord, make_streams({1,2,3,5}, 5)), 8);
    show("5b: [s, u[:-1]+s[-1]] {1,2,3,4}", eval_custom(ord, make_streams({1,2,3,4}, 5)), 8);
    show("5c: [s, u[:-1]+s[-1]] {1,2,3,6}", eval_custom(ord, make_streams({1,2,3,6}, 5)), 8);
    show("5d: [s, u[:-1]+s[-1]] {1,2,4,5}", eval_custom(ord, make_streams({1,2,4,5}, 5)), 8);
    show("6: [s, u, s[0]+u] {1,2,3,5}", eval_custom(ord, make_streams({1,2,3,5}, 6)), 10);
    show("7: [s, u+s[-1] for j>=2]", eval_custom(ord, make_streams({1,2,3,5}, 7)), 14);

    // Also test bias_t0
    printf("\n=== BIAS t0 ===\n");
    for (double t0 : {0.5, 0.7, 0.8, 1.0, 1.2, 1.5, 2.0, 3.0}) {
        char buf[64]; sprintf(buf, "t0=%.1f", t0);
        show(buf, eval_custom(ord, make_streams({1,2,3,5}, 0), 6, 6, 3, 7, -0.5, 250, t0), t0==1.0?0:(t0==2.0||t0==3.0?0:1));
    }
    return 0;
}
