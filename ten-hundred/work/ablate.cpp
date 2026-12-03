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
string sl(const string& v, int j) {
    if (j == 0) return v;
    return (j >= (int)v.size()) ? v : v.substr(v.size() - j);
}

struct FeatDef {
    string name;
    int len_thresh; // for !v[j] weight split: -1 = no split, >=0 = split on s.size() <= len_thresh (or u)
    bool use_u_len;
    function<string(const string& s, const string& u, int prev_l, int nch)> fn;
};

struct Row { vector<pair<int, double>> feats; int bit; };

pair<double, int> eval_feats(const string& ord, const vector<FeatDef>& fdefs, int iters = 250) {
    unordered_map<string, pair<double, double>> counts;
    counts.reserve(65536);
    unordered_map<string, int> wkid;
    vector<Row> rows;
    rows.reserve(22000);

    auto decide = [&](int K, const string& s, const string& u, int bit, int prev_l, int nch) {
        Row row; row.bit = bit;
        vector<pair<double,double>*> used;
        int kt = (K == 0 ? 0 : (K < 0 ? 1 : 2));
        string ks = to_string(K);
        for (int fi = 0; fi < (int)fdefs.size(); fi++) {
            const auto& fd = fdefs[fi];
            string ctx = fd.fn(s, u, prev_l, nch);
            string ckey = ks + "|" + to_string(fi) + "|" + ctx;
            bool short_flag = false;
            if (fd.len_thresh >= 0) {
                int len = fd.use_u_len ? (int)u.size() : (int)s.size();
                short_flag = (fd.len_thresh >= len);
            }
            string wkey = to_string(kt) + "," + to_string(fi) + "," + (short_flag ? "1" : "0");
            auto it = counts.find(ckey);
            pair<double,double>* ptr = (it == counts.end()) ? &(counts[ckey] = {3.0, 1.0}) : &it->second;
            auto wit = wkid.find(wkey);
            int wid = (wit == wkid.end()) ? (wkid[wkey] = wkid.size()) : wit->second;
            row.feats.push_back({wid, -log(ptr->first / ptr->second)});
            used.push_back(ptr);
        }
        for (auto* ptr : used) { if (bit) ptr->second += 6.0; else ptr->first += 6.0; }
        rows.push_back(move(row));
    };

    function<void(const string&, const string&)> dfs = [&](const string& s, const string& u) {
        int l = -1, prev_l = -1, nch = 0;
        while (true) {
            ++l;
            int bit_l = (l == 0) ? (WSET.count(s) ? 1 : 0) : (PSET.count(s + ord[l - 1]) ? 1 : 0);
            decide(l, s, u, bit_l, prev_l, nch);
            if (!bit_l) continue;
            if (l > 0) { dfs(s + ord[l - 1], u + (l < 7 ? '1' : '0')); nch++; }
            prev_l = l;
            int has_more = 0;
            for (int k = l; k < 26; k++) if (PSET.count(s + ord[k])) { has_more = 1; break; }
            decide((~l) >> 3, s, u, has_more, prev_l, nch);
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
    // Quantize m/7-.4
    vector<double> L(8); for (int i = 0; i < 8; i++) L[i] = i / 7.0 - 0.4;
    vector<int> q(nk); vector<double> wq(nk);
    for (int k = 0; k < nk; k++) {
        int bi = 0;
        for (int i = 1; i < 8; i++) if (fabs(L[i] - w[k]) < fabs(L[bi] - w[k])) bi = i;
        q[k] = bi; wq[k] = L[bi];
    }
    double best = calc_bits(wq);
    for (int pass = 0; pass < 3; pass++) {
        bool imp = false;
        for (int k = 0; k < nk; k++) {
            int oq = q[k];
            for (int d : {-2,-1,1,2}) {
                int ni = oq + d; if (ni < 0 || ni >= 8) continue;
                wq[k] = L[ni]; double c = calc_bits(wq);
                if (c < best - 1e-9) { best = c; q[k] = ni; oq = ni; imp = true; }
                else wq[k] = L[oq];
            }
        }
        if (!imp) break;
    }
    double lg142 = log2(142.0);
    return {best / lg142 + (nk * 3.0) / lg142, nk};
}

int main() {
    load_words("../golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1/ten-hundred/ten-hundred.txt");
    string ord = "oeiauyrlhntspgwcmdkfbvzxjq";

    vector<FeatDef> base = {
        {"s[-1]", 1, false, [](const string& s, const string& u, int, int){ return sl(s,1); }},
        {"u[-1]", 1, true,  [](const string& s, const string& u, int, int){ return sl(u,1); }},
        {"s[-2]", 2, false, [](const string& s, const string& u, int, int){ return sl(s,2); }},
        {"u[-2]", 2, true,  [](const string& s, const string& u, int, int){ return sl(u,2); }},
        {"s[-3]", 3, false, [](const string& s, const string& u, int, int){ return sl(s,3); }},
        {"u[-3]", 3, true,  [](const string& s, const string& u, int, int){ return sl(u,3); }},
        {"s[-5]", 5, false, [](const string& s, const string& u, int, int){ return sl(s,5); }},
        {"u[-5]", 5, true,  [](const string& s, const string& u, int, int){ return sl(u,5); }},
    };

    auto [b0, nk0] = eval_feats(ord, base);
    printf("BASE (8 feats, nk=%d): payload142=%.2f\n\n", nk0, b0);

    printf("=== LEAVE-ONE-OUT ABLATION ===\n");
    for (int i = 0; i < (int)base.size(); i++) {
        vector<FeatDef> sub;
        for (int j = 0; j < (int)base.size(); j++) if (j != i) sub.push_back(base[j]);
        auto [c, nk] = eval_feats(ord, sub);
        printf("  drop %-8s (nk=%2d): payload142=%7.2f (Δ=%+6.2f)\n", base[i].name.c_str(), nk, c, c - b0);
    }

    printf("\n=== ADD-ONE CANDIDATES ===\n");
    vector<FeatDef> cands = {
        {"ord0('')", -1, false, [](const string&, const string&, int, int){ return ""; }},
        {"s[-4]", 4, false, [](const string& s, const string&, int, int){ return sl(s,4); }},
        {"u[-4]", 4, true,  [](const string&, const string& u, int, int){ return sl(u,4); }},
        {"u[-6]", 6, true,  [](const string&, const string& u, int, int){ return sl(u,6); }},
        {"len(s)", -1, false, [](const string& s, const string&, int, int){ return to_string(s.size()); }},
        {"s[0]", -1, false, [](const string& s, const string&, int, int){ return s.empty()?"":s.substr(0,1); }},
        {"s[-2,-1](skip1)", -1, false, [](const string& s, const string&, int, int){ return s.size()<2?"":s.substr(s.size()-2,1); }},
        {"u[-2]+s[-1]", 2, false, [](const string& s, const string& u, int, int){ return sl(u,2)+sl(s,1); }},
        {"u[-3]+s[-1]", 3, false, [](const string& s, const string& u, int, int){ return sl(u,3)+sl(s,1); }},
        {"u[-4]+s[-1]", 4, false, [](const string& s, const string& u, int, int){ return sl(u,4)+sl(s,1); }},
        {"u[-5]+s[-1]", 5, false, [](const string& s, const string& u, int, int){ return sl(u,5)+sl(s,1); }},
        {"len+s[-1]", -1, false, [](const string& s, const string&, int, int){ return to_string(s.size())+sl(s,1); }},
        {"u[-2]+s[-2]", 3, false, [](const string& s, const string& u, int, int){ return sl(u,2)+sl(s,2); }},
        {"u[-3]+s[-2]", 3, false, [](const string& s, const string& u, int, int){ return sl(u,3)+sl(s,2); }},
        {"s[0]+len", -1, false, [](const string& s, const string&, int, int){ return (s.empty()?"":s.substr(0,1))+to_string(s.size()); }},
        {"nch", -1, false, [](const string&, const string&, int, int nch){ return to_string(nch); }},
        {"nch>0", -1, false, [](const string&, const string&, int, int nch){ return nch>0?"1":"0"; }},
        {"prev_l>>2", -1, false, [](const string&, const string&, int pl, int){ return to_string(pl>>2); }},
    };
    for (const auto& cd : cands) {
        auto sub = base; sub.push_back(cd);
        auto [c, nk] = eval_feats(ord, sub);
        printf("  add %-16s (nk=%2d): payload142=%7.2f (Δ=%+6.2f)\n", cd.name.c_str(), nk, c, c - b0);
    }
    return 0;
}
