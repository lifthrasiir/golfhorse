// Fast C++ RegPack optimizer with 1-byte AND 2-byte UTF-8 token support!
// Compile: /opt/homebrew/opt/llvm/bin/clang++ -O3 -mcpu=native -std=c++20 -pthread pack.cpp -o pack_cpp
// Usage: ./pack_cpp code.js [million-iters] [num-threads] > packed.js
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using namespace std;

struct Cand {
    string s;
    int L;
    vector<int> pos;
    int non_ov;
};

struct Edge { int len; int idx; };

struct Token {
    string utf8;
    int byte_len; // 1 or 2
};

struct Packer {
    string code;
    int N;
    vector<Cand> cands;
    unordered_map<string, int> by_sub;

    Packer(const string& c) : code(c), N((int)c.size()) {
        unordered_set<string> seen;
        for (int L = 2; L <= N / 2; L++) {
            bool any = false;
            for (int i = 0; i + L <= N; i++) {
                string s = code.substr(i, L);
                if (seen.count(s)) continue;
                seen.insert(s);
                vector<int> pos;
                size_t p = code.find(s, 0);
                while (p != string::npos) {
                    pos.push_back((int)p);
                    p = code.find(s, p + 1);
                }
                if (pos.size() < 2) continue;
                int non_ov = 0, last = -1000000;
                for (int q : pos) if (q >= last + L) { non_ov++; last = q; }
                if (non_ov < 2) continue;
                any = true;
                int id = (int)cands.size();
                by_sub[s] = id;
                cands.push_back({s, L, move(pos), non_ov});
            }
            if (!any) break;
        }
    }

    // DP parse cost of code[a,b) using dictionary D (sorted by length or unsorted)
    // tok_cost[q] = byte length of token for D[q] (1 or 2)
    int parse_cost(const vector<int>& D, const vector<int>& tok_cost, int a, int b,
                   vector<pair<int,int>>* seq_out = nullptr) const {
        int n = b - a;
        // Pre-allocate static/thread_local buffers for speed
        thread_local vector<int> f, from, via;
        thread_local vector<int> head, nxt, elen, eidx, ecost;
        if ((int)f.size() < n + 1) { f.resize(n + 1); from.resize(n + 1); via.resize(n + 1); head.resize(n + 1); }
        fill(f.begin(), f.begin() + n + 1, 1000000000);
        fill(head.begin(), head.begin() + n + 1, -1);
        f[0] = 0;
        nxt.clear(); elen.clear(); eidx.clear(); ecost.clear();

        int M = (int)D.size();
        for (int q = 0; q < M; q++) {
            const Cand& d = cands[D[q]];
            if (d.L >= n) continue;
            int tc = tok_cost[q];
            for (int p : d.pos) {
                if (p < a) continue;
                if (p + d.L > b) break;
                int st = p - a;
                int e = (int)nxt.size();
                nxt.push_back(head[st]);
                elen.push_back(d.L);
                eidx.push_back(q);
                ecost.push_back(tc);
                head[st] = e;
            }
        }

        for (int i = 0; i < n; i++) {
            int fi = f[i];
            if (fi + 1 < f[i + 1]) {
                f[i + 1] = fi + 1;
                if (seq_out) { from[i + 1] = i; via[i + 1] = -1; }
            }
            for (int e = head[i]; e >= 0; e = nxt[e]) {
                int L = elen[e];
                int c = fi + ecost[e];
                if (c < f[i + L]) {
                    f[i + L] = c;
                    if (seq_out) { from[i + L] = i; via[i + L] = eidx[e]; }
                }
            }
        }
        if (seq_out) {
            seq_out->clear();
            for (int i = n; i > 0; i = from[i]) {
                if (via[i] < 0) seq_out->push_back({a + i - 1, -1});
                else seq_out->push_back({a + from[i], via[i]});
            }
            reverse(seq_out->begin(), seq_out->end());
        }
        return f[n];
    }

    // Given dictionary D, assign 1-byte tokens to the entries with highest usage count (or shortest/most frequent)
    // Exact byte cost: sum of parse(main) + sum_q (parse(D[q]) + tok_cost[q])
    // Note: if n_tok1 >= D.size(), all tokens cost 1 byte!
    int total_cost(const vector<int>& D, int n_tok1, vector<int>* out_tc = nullptr) const {
        int M = (int)D.size();
        vector<int> tc(M, 1);
        if (M > n_tok1) {
            // Greedy: assign 1-byte tokens to the n_tok1 entries with largest non_ov (or actual usage)
            // First estimate with non_ov (fast!)
            vector<int> ord(M);
            for (int i = 0; i < M; i++) ord[i] = i;
            sort(ord.begin(), ord.end(), [&](int a, int b) {
                return cands[D[a]].non_ov > cands[D[b]].non_ov;
            });
            for (int i = n_tok1; i < M; i++) tc[ord[i]] = 2;
        }
        if (out_tc) *out_tc = tc;
        int c = parse_cost(D, tc, 0, N);
        for (int q = 0; q < M; q++) {
            const Cand& d = cands[D[q]];
            c += parse_cost(D, tc, d.pos[0], d.pos[0] + d.L) + tc[q];
        }
        return c;
    }

    // Refine token assignment using ACTUAL DP usage counts
    int exact_cost_refined(const vector<int>& D, int n_tok1, vector<int>& best_tc) const {
        int M = (int)D.size();
        vector<int> tc(M, 1);
        if (M > n_tok1) {
            vector<int> ord(M);
            for (int i = 0; i < M; i++) ord[i] = i;
            sort(ord.begin(), ord.end(), [&](int a, int b) { return cands[D[a]].non_ov > cands[D[b]].non_ov; });
            for (int i = n_tok1; i < M; i++) tc[ord[i]] = 2;
            // 2 iterations of re-assigning 1-byte tokens to most-used entries
            for (int it = 0; it < 2; it++) {
                vector<int> uses(M, 1); // +1 for definition delimiter
                vector<pair<int,int>> seq;
                parse_cost(D, tc, 0, N, &seq);
                for (auto& pr : seq) if (pr.second >= 0) uses[pr.second]++;
                for (int q = 0; q < M; q++) {
                    const Cand& d = cands[D[q]];
                    parse_cost(D, tc, d.pos[0], d.pos[0] + d.L, &seq);
                    for (auto& pr : seq) if (pr.second >= 0) uses[pr.second]++;
                }
                sort(ord.begin(), ord.end(), [&](int a, int b) { return uses[a] > uses[b]; });
                fill(tc.begin(), tc.end(), 1);
                for (int i = n_tok1; i < M; i++) tc[ord[i]] = 2;
            }
        }
        best_tc = tc;
        int c = parse_cost(D, tc, 0, N);
        for (int q = 0; q < M; q++) {
            const Cand& d = cands[D[q]];
            c += parse_cost(D, tc, d.pos[0], d.pos[0] + d.L) + tc[q];
        }
        return c;
    }
};

struct ClassSpec {
    string cls;
    vector<Token> toks;
    int n_tok1;
};

ClassSpec mk_class(const string& code, int minGap, int extra2, bool allow_dollar = true) {
    bool bad[128] = {};
    for (unsigned char ch : code) if (ch < 128) bad[ch] = true;
    bad['\r'] = bad['`'] = bad['\\'] = true;
    if (!allow_dollar) bad['$'] = true;

    auto build_cls = [&](const bool fr[128]) -> string {
        string cls = "[^";
        for (int c = 32; c < 127;) {
            if (fr[c]) { c++; continue; }
            int e = c;
            while (e + 1 < 127 && !fr[e + 1]) e++;
            auto esc = [](int ch) -> string {
                char ch2 = (char)ch;
                if (ch2 == ']' || ch2 == '\\') return string("\\") + ch2;
                return string(1, ch2);
            };
            if (e == c) cls += esc(c);
            else if (e == c + 1) cls += esc(c) + esc(e);
            else cls += esc(c) + "-" + esc(e);
            c = e + 1;
        }
        cls += "]";
        return cls;
    };

    bool freed[128] = {};
    for (int c = 32; c < 127;) {
        if (bad[c]) { c++; continue; }
        int e = c;
        while (e < 127 && !bad[e]) e++;
        // Trailing run touching 127 (like ~ = 126) costs ZERO extra regex bytes!
        if (e - c >= minGap || e == 127) for (int k = c; k < e; k++) freed[k] = true;
        c = e;
    }
    if (minGap == 1) {
        // Drop isolated 1-char freed tokens that add >= 3 regex bytes (e.g. '_' splitting [-} into [-^`-})
        bool changed = true;
        while (changed) {
            changed = false;
            int base_len = (int)build_cls(freed).size();
            for (int c = 33; c < 126; c++) {
                if (!freed[c] || freed[c - 1] || freed[c + 1]) continue;
                freed[c] = false;
                int new_len = (int)build_cls(freed).size();
                if (base_len - new_len >= 3) {
                    changed = true;
                    break;
                }
                freed[c] = true;
            }
        }
    }
    string cls = build_cls(freed);

    vector<Token> toks;
    for (int c = 0; c < 32; c++) if (c != 13) toks.push_back({string(1, (char)c), 1});
    toks.push_back({string(1, (char)127), 1});
    for (int c = 32; c < 127; c++) if (freed[c]) toks.push_back({string(1, (char)c), 1});
    int n_tok1 = (int)toks.size();

    // Add 2-byte UTF-8 tokens U+00A1..U+00FF etc. (avoid control/NBSP issues, start at U+0100)
    for (int k = 0; k < extra2; k++) {
        int cp = 0x100 + k;
        string u;
        u.push_back((char)(0xC0 | (cp >> 6)));
        u.push_back((char)(0x80 | (cp & 0x3F)));
        toks.push_back({u, 2});
    }
    return {cls, toks, n_tok1};
}

static inline uint32_t xorshift(uint32_t& s) {
    s = (s ^ (s >> 15)) * 0x2c1b3c6du + 0x9e3779b9u;
    return s;
}

int main(int argc, char** argv) {
    if (argc < 2) return 1;
    ifstream f(argv[1]);
    stringstream ss; ss << f.rdbuf();
    string code = ss.str();
    while (!code.empty() && code.back() == '\n') code.pop_back();

    long long iters = (argc > 2 ? stoll(argv[2]) : 10) * 1000000LL;
    int n_threads = argc > 3 ? stoi(argv[3]) : 6;
    int extra2 = argc > 4 ? stoi(argv[4]) : 30;
    int only_gap = argc > 5 ? stoi(argv[5]) : 1;

    Packer pk(code);
    fprintf(stderr, "code=%d cands=%zu iters=%lldM threads=%d extra2=%d gap=%d\n", pk.N, pk.cands.size(), iters / 1000000, n_threads, extra2, only_gap);

    vector<int> gaps = only_gap > 0 ? vector<int>{only_gap} : vector<int>{2, 3, 99};
    int global_best_tot = 1000000000;
    string global_best_out;

    for (int g : gaps) {
        ClassSpec cs = mk_class(code, g, extra2, true);
        // Verify class doesn't contain invalid range (quick check)
        int max_tok = (int)cs.toks.size();

        mutex mtx;
        int best_cost = 1000000000;
        vector<int> best_D;

        vector<thread> ths;
        for (int tid = 0; tid < n_threads; tid++) {
            ths.emplace_back([&, tid]() {
                uint32_t rng = (uint32_t)(1234567 + (tid + (getenv("SEED") ? atoi(getenv("SEED")) : 0)) * 99991 + g * 131);
                auto R = [&]() -> double { return (double)xorshift(rng) / 4294967296.0; };

                vector<int> D;
                int cur = pk.total_cost(D, cs.n_tok1);
                int lbest = cur;
                vector<int> lbest_D = D;
                double T0 = 2.5, T1 = 0.03, T = T0;
                int NC = (int)pk.cands.size();

                for (long long it = 0; it < iters; it++) {
                    if ((it & 255) == 0) T = T0 * pow(T1 / T0, (double)it / (double)iters);
                    vector<int> nd = D;
                    double r = R();
                    if (r < 0.35 || D.empty()) {
                        if ((int)nd.size() >= max_tok) continue;
                        int c = (int)(R() * NC);
                        if (find(nd.begin(), nd.end(), c) != nd.end()) continue;
                        nd.push_back(c);
                    } else if (r < 0.55) {
                        int q = (int)(R() * nd.size());
                        nd.erase(nd.begin() + q);
                    } else if (r < 0.85) {
                        int q = (int)(R() * nd.size());
                        const Cand& d = pk.cands[nd[q]];
                        int p = d.pos[(int)(R() * d.pos.size())];
                        int m = (int)(R() * 4);
                        int a = p + (m == 0 ? -1 : m == 1 ? 1 : 0);
                        int b = p + d.L + (m == 2 ? -1 : m == 3 ? 1 : 0);
                        if (a < 0 || b > pk.N || b - a < 2) continue;
                        auto it2 = pk.by_sub.find(code.substr(a, b - a));
                        if (it2 == pk.by_sub.end()) continue;
                        int c = it2->second;
                        if (find(nd.begin(), nd.end(), c) != nd.end()) continue;
                        nd[q] = c;
                    } else {
                        // Replace one entry with a random candidate
                        int q = (int)(R() * nd.size());
                        int c = (int)(R() * NC);
                        if (find(nd.begin(), nd.end(), c) != nd.end()) continue;
                        nd[q] = c;
                    }
                    int nc = pk.total_cost(nd, cs.n_tok1);
                    if (nc <= cur || R() < exp((double)(cur - nc) / T)) {
                        D = move(nd);
                        cur = nc;
                        if (cur < lbest) { lbest = cur; lbest_D = D; }
                    }
                }
                // Refine token assignment on lbest_D
                vector<int> btc;
                int rc = pk.exact_cost_refined(lbest_D, cs.n_tok1, btc);
                lock_guard<mutex> lk(mtx);
                if (rc < best_cost) { best_cost = rc; best_D = lbest_D; }
            });
        }
        for (auto& th : ths) th.join();

        // Sort best_D by length (shortest first so expansion order is valid!)
        sort(best_D.begin(), best_D.end(), [&](int a, int b) { return pk.cands[a].L < pk.cands[b].L; });
        vector<int> tc;
        int final_c = pk.exact_cost_refined(best_D, cs.n_tok1, tc);

        // Assign actual token strings: 1-byte tokens to tc[q]==1, 2-byte tokens to tc[q]==2
        // Avoid placing '$' immediately before '{' in J!
        int i1 = 0, i2 = cs.n_tok1;
        vector<string> tok_str(best_D.size());
        for (size_t q = 0; q < best_D.size(); q++) {
            tok_str[q] = (tc[q] == 1) ? cs.toks[i1++].utf8 : cs.toks[i2++].utf8;
        }
        auto render = [&](int a, int b) -> string {
            vector<pair<int,int>> seq;
            pk.parse_cost(best_D, tc, a, b, &seq);
            string out;
            for (auto& pr : seq) {
                if (pr.second < 0) out.push_back(code[pr.first]);
                else out += tok_str[pr.second];
            }
            return out;
        };
        auto build_J = [&]() {
            string J;
            for (size_t q = 0; q < best_D.size(); q++) {
                const Cand& d = pk.cands[best_D[q]];
                J += render(d.pos[0], d.pos[0] + d.L) + tok_str[q];
            }
            J += render(0, pk.N);
            return J;
        };
        string J = build_J();
        if (J.find("${") != string::npos) {
            // Swap '$' token with another 1-byte token until '${' disappears!
            int d_idx = -1;
            for (size_t q = 0; q < tok_str.size(); q++) if (tok_str[q] == "$") d_idx = (int)q;
            if (d_idx >= 0) {
                for (size_t q = 0; q < tok_str.size(); q++) {
                    if ((int)q == d_idx || tok_str[q].size() != 1) continue;
                    swap(tok_str[d_idx], tok_str[q]);
                    J = build_J();
                    if (J.find("${") == string::npos) break;
                    swap(tok_str[d_idx], tok_str[q]);
                }
            }
        }
        string out = "for(J=`" + J + "`;G=/" + cs.cls + "/.exec(J);)with(J.split(G))J=join(shift());(0,eval)(J)";
        int tot = (int)out.size();
        fprintf(stderr, "gap %d %s n1=%d dict=%zu (2b=%d) body=%d packed=%d\n",
                g, cs.cls.c_str(), cs.n_tok1, best_D.size(), i2 - cs.n_tok1, final_c, tot);
        if (tot < global_best_tot) { global_best_tot = tot; global_best_out = out; }
    }
    fwrite(global_best_out.data(), 1, global_best_out.size(), stdout);
    return 0;
}
