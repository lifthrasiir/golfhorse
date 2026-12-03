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

bool solve_spd(int n, vector<double>& A, vector<double>& b, vector<double>& x) {
    vector<double> L(n * n, 0.0);
    for (int i = 0; i < n; i++) {
        for (int j = 0; j <= i; j++) {
            double s = A[i * n + j];
            for (int k = 0; k < j; k++) s -= L[i * n + k] * L[j * n + k];
            if (i == j) { if (s <= 1e-12) return false; L[i * n + j] = sqrt(s); }
            else L[i * n + j] = s / L[j * n + j];
        }
    }
    vector<double> y(n);
    for (int i = 0; i < n; i++) {
        double s = b[i]; for (int k = 0; k < i; k++) s -= L[i * n + k] * y[k];
        y[i] = s / L[i * n + i];
    }
    x.assign(n, 0.0);
    for (int i = n - 1; i >= 0; i--) {
        double s = y[i]; for (int k = i + 1; k < n; k++) s -= L[k * n + i] * x[k];
        x[i] = s / L[i * n + i];
    }
    return true;
}

struct Row { int wid[8]; double st[8]; uint8_t bit; };

void test_wkey(const string& name, int wmode, int code_delta, double cap = 1e9, double p0_u = 3.0, double p1_u = 1.0) {
    string ord = "oeiauyrlhntspgwcmdkfbvzxjq";
    const int orders[4] = {1, 2, 3, 5};
    unordered_map<string, pair<double, double>> counts;
    counts.reserve(32768);
    unordered_map<string, int> wkid;
    vector<Row> rows; rows.reserve(22000);

    auto decide = [&](int K, const string& s, const string& u, int bit) {
        Row row; row.bit = bit;
        pair<double,double>* used[8];
        int idx = 0, kt = (K == 0 ? 0 : (K < 0 ? 1 : 2));
        string ks = to_string(K);
        for (int oi = 0; oi < 4; oi++) {
            int j = orders[oi];
            for (int vi = 0; vi < 2; vi++) {
                const string& v = (vi == 0 ? s : u);
                int vlen = (int)v.size();
                bool v_lt_s = (vi == 1 && !s.empty());
                string ckey = ks + (j >= vlen ? v : v.substr(vlen - j)) + to_string(j);
                auto it = counts.find(ckey);
                pair<double,double>* ptr;
                if (it == counts.end()) ptr = &(counts[ckey] = {vi ? p0_u : 3.0, vi ? p1_u : 1.0});
                else ptr = &it->second;

                int flag = 0;
                if (wmode == 0) flag = (j >= vlen); // !v[j]
                else if (wmode == 1) flag = (j - 1 >= vlen); // !v[j-1]
                else if (wmode == 2) flag = (j + 1 >= vlen); // !v[j+1]
                else if (wmode == 3) flag = (j - 1 >= (int)s.size()); // !s[j-1]
                else if (wmode == 4) flag = ((ptr->first + ptr->second) > 20); // count > 20
                else if (wmode == 5) flag = (j >= vlen) + 2 * (vlen == 0);
                else if (wmode == 6) flag = (j >= vlen) + 2 * ((ptr->first + ptr->second) > 10);
                else if (wmode == 7) flag = (j >= (int)u.size()); // !u[j]

                string wkey = to_string(kt) + "," + to_string(j) + "," + (v_lt_s?"1":"0") + "," + to_string(flag);
                auto wit = wkid.find(wkey);
                int wid = (wit == wkid.end()) ? (wkid[wkey] = wkid.size()) : wit->second;
                row.wid[idx] = wid;
                row.st[idx] = -log(ptr->first / ptr->second);
                used[idx] = ptr;
                idx++;
            }
        }
        for (int i = 0; i < 8; i++) {
            if (bit) used[i]->second += 6.0;
            else used[i]->first += 6.0;
            if (used[i]->first + used[i]->second > cap) {
                used[i]->first *= 0.8; used[i]->second *= 0.8;
            }
        }
        rows.push_back(row);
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
    dfs("", "2");

    int nk = wkid.size();
    auto calc_bits = [&](const vector<double>& w) {
        double tot = 0;
        for (const auto& r : rows) {
            double dot = 0; for (int i = 0; i < 8; i++) dot += w[r.wid[i]] * r.st[i];
            if (r.bit) tot += (dot > 20 ? 0.0 : (dot < -20 ? -dot : log1p(exp(-dot))));
            else tot += (dot < -20 ? 0.0 : (dot > 20 ? dot : log1p(exp(dot))));
        }
        return tot / log(2.0);
    };

    vector<double> w(nk, 0.0), g(nk), H(nk * nk), step;
    for (int it = 0; it < 7; it++) {
        fill(g.begin(), g.end(), 0.0); fill(H.begin(), H.end(), 0.0);
        for (int k = 0; k < nk; k++) H[k * nk + k] = 1e-3;
        for (const auto& r : rows) {
            double dot = 0; for (int i = 0; i < 8; i++) dot += w[r.wid[i]] * r.st[i];
            double p = 1.0 / (1.0 + exp(-dot)), d = p - r.bit, ww = p * (1.0 - p);
            for (int i = 0; i < 8; i++) {
                int wi = r.wid[i]; double si = r.st[i], wsi = ww * si;
                g[wi] += d * si;
                for (int j = i; j < 8; j++) {
                    int wj = r.wid[j]; double val = wsi * r.st[j];
                    if (wi == wj) H[wi * nk + wi] += val;
                    else { H[wi * nk + wj] += val; H[wj * nk + wi] += val; }
                }
            }
        }
        if (!solve_spd(nk, H, g, step)) break;
        for (int k = 0; k < nk; k++) w[k] -= step[k];
    }

    double L[8]; for (int i = 0; i < 8; i++) L[i] = i / 7.0 - 0.4;
    vector<int> q(nk); vector<double> wq(nk);
    for (int k = 0; k < nk; k++) {
        int bi = 0;
        for (int i = 1; i < 8; i++) if (fabs(L[i] - w[k]) < fabs(L[bi] - w[k])) bi = i;
        q[k] = bi; wq[k] = L[bi];
    }
    double best = calc_bits(wq);
    for (int pass = 0; pass < 4; pass++) {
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
    double data = best / lg142, side = (nk * 3.0) / lg142;
    printf("%-28s nk=%2d cont=%7.2f data=%7.2f side=%5.2f cd=%+3d => EST=%7.2f\n",
           name.c_str(), nk, calc_bits(w)/lg142, data, side, code_delta, 395 + code_delta + data + side);
}

int main() {
    load_words("../golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1/ten-hundred/ten-hundred.txt");
    test_wkey("BASE !v[j]", 0, 0);
    test_wkey("!v[j-1]", 1, 2);
    test_wkey("!v[j+1]", 2, 2);
    test_wkey("!s[j-1]", 3, 2);
    test_wkey("!u[j]", 7, 0);
    test_wkey("count>20", 4, 8);
    test_wkey("!v[j] + count>10", 6, 10);
    test_wkey("cap=100", 0, 10, 100);
    test_wkey("cap=200", 0, 10, 200);
    test_wkey("cap=500", 0, 10, 500);
    test_wkey("u prior [2,1]", 0, 4, 1e9, 2.0, 1.0);
    test_wkey("u prior [4,1]", 0, 4, 1e9, 4.0, 1.0);
    test_wkey("u prior [5,1]", 0, 4, 1e9, 5.0, 1.0);
    test_wkey("u prior [2,2]", 0, 4, 1e9, 2.0, 2.0);
    return 0;
}
