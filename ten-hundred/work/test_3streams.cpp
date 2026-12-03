#include <bits/stdc++.h>
using namespace std;

vector<string> WORDS;
unordered_set<string> WSET, PSET;
void load_words(const string& path) {
    ifstream fin(path); string w;
    while (fin >> w) {
        WORDS.push_back(w); WSET.insert(w);
        for (size_t i = 0; i <= w.size(); i++) PSET.insert(w.substr(0, i));
    }
}
inline string sl(const string& v, int j) {
    if (j == 0) return v;
    return (j >= (int)v.size()) ? v : v.substr(v.size() - j);
}

struct Row { vector<pair<int, double>> feats; int bit; };

// Exact JS simulation of [orders].flatMap(j => vs.map(v => ...)) with EXACT JS key/collision/wkey semantics!
void test_variant(
    const string& name,
    const vector<int>& orders,
    int vs_mode, // 0: [s,u], 1: [s,u,u+a], 2: [s,u,u+a] (distinct wkey), 3: [s,u,u+s[-2:]], 4: [s, j==2?u+a:u], 5: [s, j==3?u+a:u], 6: [s, j==5?u+a:u], 7: [s, j%2?u:u+a], 8: [s, j%2?u+a:u], 9: [s, u, u+s[0]], 10: [s, u, s.len+u], 11: [s, u+a, u]
    int code_delta,
    double loff = -0.4,
    double ldiv = 7.0,
    int wb = 3,
    double p0 = 3.0, double p1 = 1.0, double inc = 6.0
) {
    string ord = "oeiauyrlhntspgwcmdkfbvzxjq";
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
        string a = s.empty() ? "" : s.substr(s.size() - 1);

        for (int j : orders) {
            vector<string> vs;
            if (vs_mode == 0) vs = {s, u};
            else if (vs_mode == 1 || vs_mode == 2) vs = {s, u, u + a};
            else if (vs_mode == 3) vs = {s, u, u + sl(s, 2)};
            else if (vs_mode == 4) vs = {s, (j == 2 ? u + a : u)};
            else if (vs_mode == 5) vs = {s, (j == 3 ? u + a : u)};
            else if (vs_mode == 6) vs = {s, (j == 5 ? u + a : u)};
            else if (vs_mode == 7) vs = {s, (j % 2 ? u : u + a)};
            else if (vs_mode == 8) vs = {s, (j % 2 ? u + a : u)};
            else if (vs_mode == 9) vs = {s, u, u + (s.empty() ? "" : s.substr(0, 1))};
            else if (vs_mode == 10) vs = {s, u, to_string(s.size()) + u};
            else if (vs_mode == 11) vs = {s, u + a, u};

            for (int vi = 0; vi < (int)vs.size(); vi++) {
                const string& v = vs[vi];
                bool v_lt_s = (v < s); // exact JS string comparison!
                bool not_vj = (j >= (int)v.size());
                string ckey = ks + sl(v, j) + to_string(j);
                string wkey;
                if (vs_mode == 2) wkey = to_string(kt) + "," + to_string(j) + "," + to_string(vi) + "," + (not_vj?"1":"0");
                else wkey = to_string(kt) + "," + to_string(j) + "," + (v_lt_s?"1":"0") + "," + (not_vj?"1":"0");
                auto it = counts.find(ckey);
                pair<double,double>* ptr = (it == counts.end()) ? &(counts[ckey] = {p0, p1}) : &it->second;
                auto wit = wkid.find(wkey);
                int wid = (wit == wkid.end()) ? (wkid[wkey] = wkid.size()) : wit->second;
                row.feats.push_back({wid, -log(ptr->first / ptr->second)});
                used.push_back(ptr);
            }
        }
        for (auto* ptr : used) {
            if (bit) ptr->second += inc;
            else ptr->first += inc;
        }
        rows.push_back(move(row));
    };

    function<void(const string&, const string&)> dfs = [&](const string& s, const string& u) {
        int l = -1;
        while (true) {
            ++l;
            int bit_l = (l == 0) ? (WSET.count(s) ? 1 : 0) : (PSET.count(s + ord[l - 1]) ? 1 : 0);
            decide(l, s, u, bit_l);
            if (!bit_l) continue;
            if (l > 0) dfs(s + ord[l - 1], u + (l < 7 ? '1' : '0'));
            int has_more = 0;
            for (int k = l; k < 26; k++) if (PSET.count(s + ord[k])) { has_more = 1; break; }
            decide((~l) >> 3, s, u, has_more);
            if (!has_more) break;
        }
    };
    dfs("", "3");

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
    for (int it = 1; it <= 300; it++) {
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
    int nl = 1 << wb;
    vector<double> L(nl); for (int i = 0; i < nl; i++) L[i] = i / ldiv + loff;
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
            for (int d : {-2,-1,1,2}) {
                int ni = oq + d; if (ni < 0 || ni >= nl) continue;
                wq[k] = L[ni]; double c = calc_bits(wq);
                if (c < best - 1e-9) { best = c; q[k] = ni; oq = ni; imp = true; }
                else wq[k] = L[oq];
            }
        }
        if (!imp) break;
    }
    double lg142 = log2(142.0);
    double data = best / lg142;
    double side = (nk * wb) / lg142;
    double tot = 395 + code_delta + data + side;
    printf("%-34s cont=%7.2f data=%7.2f side=%5.2f(nk=%2d) cd=%+3d => EST=%7.2f\n",
           name.c_str(), calc_bits(w)/lg142, data, side, nk, code_delta, tot);
}

int main() {
    load_words("../golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1/ten-hundred/ten-hundred.txt");
    test_variant("BASE [s,u] {1,2,3,5}",          {1,2,3,5}, 0, 0);
    test_variant("[s,u,u+a] {1,2,3,5} shared_w",  {1,2,3,5}, 1, 12);
    test_variant("[s,u,u+a] {1,2,3,4} shared_w",  {1,2,3,4}, 1, 12);
    test_variant("[s,u,u+a] {1,2,3,6} shared_w",  {1,2,3,6}, 1, 12);
    test_variant("[s,u,u+a] {1,2,3} shared_w",    {1,2,3},   1, 10);
    test_variant("[s,u,u+a] {1,2,4} shared_w",    {1,2,4},   1, 10);
    test_variant("[s,u,u+a] {1,2,5} shared_w",    {1,2,5},   1, 10);
    test_variant("[s,u,u+a] {1,3,5} shared_w",    {1,3,5},   1, 10);
    test_variant("[s,u,u+a] {2,3,5} shared_w",    {2,3,5},   1, 10);
    test_variant("[s,u,u+a] {1,2,3,5} split_w",   {1,2,3,5}, 2, 16);
    test_variant("[s,u,u+s[-2:]] {1,2,3,5} sh_w", {1,2,3,5}, 3, 14);
    test_variant("[s,j==2?u+a:u] {1,2,3,5}",      {1,2,3,5}, 4, 16);
    test_variant("[s,j==3?u+a:u] {1,2,3,5}",      {1,2,3,5}, 5, 16);
    test_variant("[s,j==5?u+a:u] {1,2,3,5}",      {1,2,3,5}, 6, 16);
    test_variant("[s,j%2?u:u+a] {1,2,3,5}",       {1,2,3,5}, 7, 16);
    test_variant("[s,j%2?u:u+a] {1,2,3,4,6}",     {1,2,3,4,6}, 7, 18);
    test_variant("[s,j%2?u+a:u] {1,2,3,5}",       {1,2,3,5}, 8, 16);
    test_variant("[s,u,u+s[0]] {1,2,3,5} sh_w",   {1,2,3,5}, 9, 10);
    test_variant("[s,u,len+u] {1,2,3,5} sh_w",    {1,2,3,5}, 10, 12);
    return 0;
}
