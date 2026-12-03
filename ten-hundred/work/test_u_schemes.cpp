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

void test_u(const string& name, function<string(const string&, int, char)> u_fn, int code_delta, array<int,4> orders = {1,2,3,5}) {
    string ord = "oeiauyrlhntspgwcmdkfbvjxzq";
    unordered_map<string, pair<double, double>> counts;
    counts.reserve(32768);
    int wmap[3][4][2][2]; memset(wmap, -1, sizeof(wmap));
    int nk = 0;
    vector<Row> rows; rows.reserve(22000);
    auto decide = [&](int K, const string& s, const string& u, int bit) {
        Row row; row.bit = bit; pair<double,double>* used[8];
        int idx = 0, kt = (K == 0 ? 0 : (K < 0 ? 1 : 2));
        string ks = to_string(K);
        for (int oi = 0; oi < 4; oi++) {
            int j = orders[oi];
            for (int vi = 0; vi < 2; vi++) {
                const string& v = (vi == 0 ? s : u);
                int vlen = (int)v.size();
                bool v_lt_s = (vi == 1 && v < s);
                bool not_vj = (j >= vlen);
                string ckey = ks + (j >= vlen ? v : v.substr(vlen - j)) + to_string(j);
                auto it = counts.find(ckey);
                pair<double,double>* ptr = (it == counts.end()) ? &(counts[ckey] = {3.0, 1.0}) : &it->second;
                int& wid = wmap[kt][oi][v_lt_s?1:0][not_vj?1:0];
                if (wid < 0) wid = nk++;
                row.wid[idx] = wid; row.st[idx] = -log(ptr->first / ptr->second);
                used[idx] = ptr; idx++;
            }
        }
        for (int i = 0; i < 8; i++) { if (bit) used[i]->second += 6.0; else used[i]->first += 6.0; }
        rows.push_back(row);
    };
    function<void(const string&, const string&)> dfs = [&](const string& s, const string& u) {
        int l = -1;
        while (true) {
            ++l;
            int bit_l = (l == 0) ? (WSET.count(s) ? 1 : 0) : (PSET.count(s + ord[l - 1]) ? 1 : 0);
            decide(l, s, u, bit_l);
            if (!bit_l) continue;
            if (l > 0) dfs(s + ord[l - 1], u_fn(u, l, ord[l - 1]));
            int has_more = 0;
            for (int k = l; k < 26; k++) if (PSET.count(s + ord[k])) { has_more = 1; break; }
            decide((~l) >> 3, s, u, has_more);
            if (!has_more) break;
        }
    };
    dfs("", "2");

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
    double Lvals[8]; for (int i = 0; i < 8; i++) Lvals[i] = 0.6 - i / 7.0;
    auto calc_bits = [&](const vector<int>& q) {
        double tot = 0;
        for (const auto& r : rows) {
            double dot = 0; for (int i = 0; i < 8; i++) dot += Lvals[q[r.wid[i]]] * r.st[i];
            if (r.bit) tot += (dot > 20 ? 0.0 : (dot < -20 ? -dot : log1p(exp(-dot))));
            else tot += (dot < -20 ? 0.0 : (dot > 20 ? dot : log1p(exp(dot))));
        }
        return tot / log(2.0);
    };
    vector<int> q(nk);
    for (int k = 0; k < nk; k++) {
        int bi = 0;
        for (int i = 1; i < 8; i++) if (fabs(Lvals[i] - w[k]) < fabs(Lvals[bi] - w[k])) bi = i;
        q[k] = bi;
    }
    double bc = calc_bits(q);
    for (int pass = 0; pass < 4; pass++) {
        bool imp = false;
        for (int k = 0; k < nk; k++) {
            int oq = q[k];
            for (int d : {-2,-1,1,2}) {
                int ni = oq + d; if (ni < 0 || ni >= 8) continue;
                q[k] = ni; double c = calc_bits(q);
                if (c < bc - 1e-9) { bc = c; oq = ni; imp = true; }
                else q[k] = oq;
            }
        }
        if (!imp) break;
    }
    double lg142 = log2(142.0);
    double data = bc / lg142, side = nk * 3.0 / lg142;
    printf("%-30s nk=%2d data=%7.2f side=%5.2f cd=%+3d => TOT=%7.2f\n",
           name.c_str(), nk, data, side, code_delta, 395 + code_delta + data + side);
}

int main() {
    load_words("../golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1/ten-hundred/ten-hundred.txt");
    test_u("BASE u+ +(l<7)", [](const string& u, int l, char){ return u + (l<7?'1':'0'); }, 0);
    test_u("REV +(l<7)+u",   [](const string& u, int l, char){ return string(1, l<7?'1':'0') + u; }, -1);
    test_u("u+(l<7?a:0) exactV", [](const string& u, int l, char a){ return u + (l<7?a:'0'); }, 2);
    test_u("u+(l<6?a:0) exact5V", [](const string& u, int l, char a){ return u + (l<6?a:'0'); }, 2);
    test_u("u+(l<8?a:0) exact7", [](const string& u, int l, char a){ return u + (l<8?a:'0'); }, 2);
    test_u("u+(l<7?0:a) exactC", [](const string& u, int l, char a){ return u + (l<7?'0':a); }, 2);
    test_u("u+(l<10?a:0)", [](const string& u, int l, char a){ return u + (l<10?a:'0'); }, 3);
    test_u("u+(l<13?a:0)", [](const string& u, int l, char a){ return u + (l<13?a:'0'); }, 3);
    test_u("u+(l<7?1:l<13?2:0)", [](const string& u, int l, char){ return u + (l<7?'1':(l<13?'2':'0')); }, 7);
    test_u("u+(l<7?1:l<15?2:0)", [](const string& u, int l, char){ return u + (l<7?'1':(l<15?'2':'0')); }, 7);
    test_u("u+(l<7?1:l<12?2:0)", [](const string& u, int l, char){ return u + (l<7?'1':(l<12?'2':'0')); }, 7);
    test_u("u+(l<7?a:0) {1,2,3,4}", [](const string& u, int l, char a){ return u + (l<7?a:'0'); }, 2, {1,2,3,4});
    test_u("u+(l<7?a:0) {1,2,3,6}", [](const string& u, int l, char a){ return u + (l<7?a:'0'); }, 2, {1,2,3,6});
    test_u("u+(l<7?a:0) {1,2,4,6}", [](const string& u, int l, char a){ return u + (l<7?a:'0'); }, 2, {1,2,4,6});
    return 0;
}
