#include <bits/stdc++.h>
using namespace std;

struct Trie {
    int ch[6000][26];
    bool end[6000];
    int sz = 1;
    void add(const string& w, const int* ord) {
        int u = 0;
        for (char c : w) {
            int ci = ord[c - 'a'];
            if (!ch[u][ci]) ch[u][ci] = sz++;
            u = ch[u][ci];
        }
        end[u] = true;
    }
};

static const string ALPHA = "oeiauyrlhntspgwcmdkfbvjxzq";
static int ORD[26];
static Trie T;

struct Dec {
    int b;
    int K; // 0 = E, 1..26 = L, <0 = M
    int l;
    string s, u;
    int k_so_far; // number of 1-decisions so far at this node (including E)
    int is_word;  // whether E was 1
};
vector<Dec> decs;

void gen_decs(int node, string s, string u) {
    int k = 0;
    int isw = T.end[node] ? 1 : 0;
    // l = 0: E
    int has_any_child = 0;
    for (int i = 0; i < 26; i++) if (T.ch[node][i]) has_any_child = 1;
    decs.push_back({isw, 0, 0, s, u, k, isw});
    if (isw) {
        k++;
        // M(~0>>3 = -1)
        decs.push_back({has_any_child, -1, 0, s, u, k, isw});
        if (!has_any_child) return;
    }
    for (int l = 1; l <= 26; l++) {
        int has = T.ch[node][l-1] ? 1 : 0;
        decs.push_back({has, l, l, s, u, k, isw});
        if (has) {
            gen_decs(T.ch[node][l-1], s + ALPHA[l-1], u + (l < 7 ? '1' : '0'));
            k++;
            int more = 0;
            for (int j = l; j < 26; j++) if (T.ch[node][j]) { more = 1; break; }
            decs.push_back({more, (~l)>>3, l, s, u, k, isw});
            if (!more) return;
        }
    }
}

string slice_end(const string& v, int j) {
    if ((int)v.size() <= j) return v;
    return v.substr(v.size() - j);
}

// Evaluate online learning with given feature & weight key extractor
double eval_online(int mode, double w0, double lr, double alpha_exp, int p0=3, int p1=1, int inc=6, bool use_log=false) {
    unordered_map<string, pair<int,int>> cnt;
    cnt.reserve(65536);
    unordered_map<string, double> W;
    W.reserve(1024);

    double bits = 0;
    vector<pair<pair<int,int>*, double*>> refs;
    vector<double> qs;
    refs.reserve(16);
    qs.reserve(16);

    int js_default[4] = {3, 2, 1, 5};
    for (auto& d : decs) {
        refs.clear();
        qs.clear();
        double logt = 0;
        int K = d.K;
        string ks = to_string(K);
        string k0 = (K == 0) ? "N" : (K > 0 ? "P" : "M");
        string a = d.s.empty() ? "" : d.s.substr(d.s.size()-1);

        auto add_feat = [&](const string& ckey, const string& wkey) {
            auto it = cnt.find(ckey);
            if (it == cnt.end()) it = cnt.emplace(ckey, make_pair(p0, p1)).first;
            auto wit = W.find(wkey);
            if (wit == W.end()) wit = W.emplace(wkey, w0).first;
            double q = (double)it->second.first / it->second.second;
            logt += wit->second * log(q);
            refs.push_back({&it->second, &wit->second});
            qs.push_back(q);
        };

        if (mode == 0 || mode == 1 || mode == 2 || mode == 3 || mode == 4) {
            // Standard 8 features: [3,2,1,5] x [s, u]
            for (int ji = 0; ji < 4; ji++) {
                int j = js_default[ji];
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0) ? d.s : d.u;
                    string ckey = ks + "|" + slice_end(v, j) + "|" + to_string(j);
                    string wkey;
                    int short_v = ((int)v.size() <= j) ? 1 : 0;
                    if (mode == 0) wkey = k0 + to_string(j) + to_string(vi) + to_string(short_v); // 45 weights
                    else if (mode == 1) wkey = k0 + to_string(j) + to_string(vi); // 24 weights
                    else if (mode == 2) wkey = k0 + to_string(j) + to_string(vi) + to_string(short_v) + to_string(min((int)d.s.size(), 5)); // len
                    else if (mode == 3) wkey = k0 + to_string(j) + to_string(vi) + to_string(short_v) + to_string(d.k_so_far > 0);
                    else if (mode == 4) wkey = to_string(K > 0 ? (K < 7 ? 1 : 2) : (K == 0 ? 0 : -1)) + to_string(j) + to_string(vi) + to_string(short_v);
                    add_feat(ckey, wkey);
                }
            }
        } else if (mode == 5) {
            // [1,2,3,5] x [s, u, u+a] (12 features!)
            string ua = d.u + a;
            for (int ji = 0; ji < 4; ji++) {
                int j = js_default[ji];
                for (int vi = 0; vi < 3; vi++) {
                    const string& v = (vi == 0) ? d.s : (vi == 1 ? d.u : ua);
                    string ckey = ks + "|" + slice_end(v, j) + "|" + to_string(j) + "|" + to_string(vi);
                    int short_v = ((int)v.size() <= j) ? 1 : 0;
                    string wkey = k0 + to_string(j) + to_string(vi) + to_string(short_v);
                    add_feat(ckey, wkey);
                }
            }
        } else if (mode == 6) {
            // [1,2,3,5] x [s, u] + k_so_far feature!
            for (int ji = 0; ji < 4; ji++) {
                int j = js_default[ji];
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0) ? d.s : d.u;
                    string ckey = ks + "|" + slice_end(v, j) + "|" + to_string(j);
                    int short_v = ((int)v.size() <= j) ? 1 : 0;
                    string wkey = k0 + to_string(j) + to_string(vi) + to_string(short_v);
                    add_feat(ckey, wkey);
                }
            }
            // extra feature: (K, min(k_so_far, 3), d.s.size())
            add_feat("K" + ks + "|k" + to_string(min(d.k_so_far, 4)), "KF" + k0);
            add_feat("K" + ks + "|k" + to_string(d.k_so_far > 0) + "|l" + to_string(min((int)d.s.size(), 5)), "KF2" + k0);
        } else if (mode == 7) {
            // [1,2,3,5] x [s, u] + u.slice(-j)+a for j=2,3,4
            for (int ji = 0; ji < 4; ji++) {
                int j = js_default[ji];
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0) ? d.s : d.u;
                    string ckey = ks + "|" + slice_end(v, j) + "|" + to_string(j);
                    int short_v = ((int)v.size() <= j) ? 1 : 0;
                    string wkey = k0 + to_string(j) + to_string(vi) + to_string(short_v);
                    add_feat(ckey, wkey);
                }
            }
            for (int j : {2, 3, 4}) {
                string ckey = ks + "|ua|" + slice_end(d.u, j) + a + "|" + to_string(j);
                string wkey = k0 + "ua" + to_string(j);
                add_feat(ckey, wkey);
            }
        } else if (mode == 8) {
            // [1,2,3,5] x [s, u+a] (8 features, replacing u with u+a!)
            string ua = d.u + a;
            for (int ji = 0; ji < 4; ji++) {
                int j = js_default[ji];
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0) ? d.s : ua;
                    string ckey = ks + "|" + slice_end(v, j) + "|" + to_string(j) + "|" + to_string(vi);
                    int short_v = ((int)v.size() <= j) ? 1 : 0;
                    string wkey = k0 + to_string(j) + to_string(vi) + to_string(short_v);
                    add_feat(ckey, wkey);
                }
            }
        } else if (mode == 9) {
            // [1,2,3,5] x [s, u] with v.slice(-j) + (vi?a:"")
            for (int ji = 0; ji < 4; ji++) {
                int j = js_default[ji];
                for (int vi = 0; vi < 2; vi++) {
                    const string& v = (vi == 0) ? d.s : d.u;
                    string ckey = ks + "|" + slice_end(v, j) + (vi ? a : "") + "|" + to_string(j) + "|" + to_string(vi);
                    int short_v = ((int)v.size() <= j) ? 1 : 0;
                    string wkey = k0 + to_string(j) + to_string(vi) + to_string(short_v);
                    add_feat(ckey, wkey);
                }
            }
        }

        double t = exp(logt);
        double p = 1.0 / (1.0 + t);
        if (p < 1e-12) p = 1e-12;
        if (p > 1 - 1e-12) p = 1 - 1e-12;
        bits -= log2(d.b ? p : (1.0 - p));

        double err = d.b - p;
        for (size_t i = 0; i < refs.size(); i++) {
            double grad = use_log ? log(qs[i]) : (1.0 - pow(qs[i], -alpha_exp));
            *(refs[i].second) -= lr * err * grad;
            if (d.b) refs[i].first->second += inc;
            else refs[i].first->first += inc;
        }
    }
    return bits / log2(142.0);
}

int main() {
    string repo = "/working_dir/c_7154b2c5e39c6fad/artifacts/file_generation/ttl=63d/intermediate/golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1";
    ifstream f(repo + "/ten-hundred/ten-hundred.txt");
    for (int i = 0; i < 26; i++) ORD[ALPHA[i] - 'a'] = i;
    string w;
    while (f >> w) T.add(w, ORD);
    gen_decs(0, "", "1");
    cout << "Decisions: " << decs.size() << "\n";

    cout << "=== Online learning sweep (mode 0: 45 weights, exact log) ===\n";
    for (double w0 : {0.0, 0.1, 0.2, 0.25}) {
        for (double lr : {0.005, 0.01, 0.015, 0.02, 0.03}) {
            double b = eval_online(0, w0, lr, 0.1, 3, 1, 6, true);
            printf("  w0=%.2f lr=%.3f -> %.2f B (@142)\n", w0, lr, b);
        }
    }
    cout << "=== Online learning sweep (mode 0: log-free 1-q^-0.1) ===\n";
    for (double w0 : {0.1, 0.2}) {
        for (double lr : {0.05, 0.1, 0.15, 0.2, 0.25}) {
            double b = eval_online(0, w0, lr, 0.1, 3, 1, 6, false);
            printf("  w0=%.2f 1/lr=%.1f -> %.2f B (@142)\n", w0, 1.0/lr, b);
        }
    }
    cout << "=== Modes 0..9 comparison (w0=0.2, log-free 1-q^-0.1, lr=0.15) ===\n";
    for (int m = 0; m <= 9; m++) {
        double best = 1e9, blr = 0;
        for (double lr : {0.05, 0.1, 0.15, 0.2, 0.25}) {
            double b = eval_online(m, 0.2, lr, 0.1, 3, 1, 6, false);
            if (b < best) { best = b; blr = lr; }
        }
        printf("  mode %d: best %.2f B (@142) at lr=%.2f\n", m, best, blr);
    }
}
