// Local search over src/prog.js under the exact model replica (cm.h).
// usage: opt in.js out.js iters seed [moves=uldrLR] [key=val model cfg ...]
// moves: u = move a statement unit, d = move a delta-block unit (deltas recomputed),
//        r = swap two rows inside a multi-line template literal,
//        g = global swap/rename of single-letter identifiers, l = local rename inside one unit.
// Every improving candidate is validated with `node exp/check.js` before acceptance.
#include "cm.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <thread>
#include <set>
#include <map>
#include <functional>
#include <unistd.h>
#include <mutex>
#include <atomic>

static string rd(const string& f) { ifstream i(f); stringstream s; s << i.rdbuf(); return s.str(); }
static void wr(const string& f, const string& s) { ofstream o(f); o << s; }


// split program into units: lines, merged while backtick count is odd
static vector<string> units_of(const string& P) {
    vector<string> U; string cur; int bt = 0;
    size_t i = 0;
    while (i <= P.size()) {
        size_t j = P.find('\n', i); if (j == string::npos) j = P.size();
        string line = P.substr(i, j - i);
        for (char c : line) if (c == '`') bt ^= 1;
        cur += line;
        if (bt) cur += '\n'; else { U.push_back(cur); cur.clear(); }
        i = j + 1;
    }
    return U;
}
static string join(const vector<string>& U) { string r; for (size_t i = 0; i < U.size(); i++) { if (i) r += '\n'; r += U[i]; } return r; }

struct DeltaInfo { char dv = 0; vector<int> idx; vector<int> cnt; };
static bool is_delta(const string& u, char dv) {
    return u.size() > 6 && isalpha(u[0]) && u[1] == '(' && u[2] == dv && (u[3] == '+' || u[3] == '-') && u[4] == '=';
}
static DeltaInfo delta_of(const vector<string>& U) {
    DeltaInfo d;
    for (auto& u : U) if (u.size() == 3 && isalpha(u[0]) && u[1] == '=' && u[2] == '0') { d.dv = u[0]; break; }
    int cur = 0;
    for (int i = 0; i < (int)U.size(); i++) if (d.dv && is_delta(U[i], d.dv)) {
        size_t c = U[i].find(','); int v = stoi(U[i].substr(5, c - 5)); if (U[i][3] == '-') v = -v;
        cur += v; d.idx.push_back(i); d.cnt.push_back(cur);
    }
    return d;
}
// re-render the delta of every delta unit in order given absolute counts (cnt per unit text index)
static void rewrite_deltas(vector<string>& U, char dv, const map<int, int>& abscnt) {
    int cur = 0;
    for (int i = 0; i < (int)U.size(); i++) if (abscnt.count(i)) {
        string& u = U[i]; size_t c = u.find(',');
        int d = abscnt.at(i) - cur; cur = abscnt.at(i);
        u = u.substr(0, 3) + (d >= 0 ? "+=" + to_string(d) : "-=" + to_string(-d)) + u.substr(c);
    }
}

// identifier positions (single letters, not in strings/templates, not properties)
static vector<int> idpos(const string& s) {
    vector<int> r; bool bt = false, sq = false;
    for (int i = 0; i < (int)s.size(); i++) {
        char c = s[i];
        if (!sq && c == '`') { bt = !bt; continue; }
        if (!bt && c == '\'') { sq = !sq; continue; }
        if (bt || sq) continue;
        if (isalpha(c)) {
            bool pok = i == 0 || (!is_word(s[i - 1]) && (s[i - 1] != '.' || (i >= 2 && s[i - 2] == '.')));
            bool nok = i + 1 == (int)s.size() || !is_word(s[i + 1]);
            if (pok && nok) r.push_back(i);
        }
    }
    return r;
}

static uint64_t rng;
static int rnd(int m) { rng = rng * 6364136223846793005ULL + 1442695040888963407ULL; return (int)((rng >> 33) % (uint64_t)m); }

static string letters = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";

// generate a random candidate; returns "" if move not applicable. desc gets description.
static string mutate(const string& P, const string& moves, string& desc) {
    char mv = moves[rnd(moves.size())];
    vector<string> U = units_of(P);
    int n = U.size();
    if (mv == 'u') {
        int i = rnd(n), j = rnd(n); if (i == j) return "";
        if (rnd(2)) j = max(0, min(n - 1, i + rnd(11) - 5)); if (i == j) return "";
        DeltaInfo d = delta_of(U);
        map<int, int> ab; vector<int> order(n); for (int k = 0; k < n; k++) order[k] = k;
        string it = U[i]; U.erase(U.begin() + i); U.insert(U.begin() + j, it);
        int o = order[i]; order.erase(order.begin() + i); order.insert(order.begin() + j, o);
        map<int, int> cntOf; for (size_t k = 0; k < d.idx.size(); k++) cntOf[d.idx[k]] = d.cnt[k];
        for (int k = 0; k < n; k++) if (cntOf.count(order[k])) ab[k] = cntOf[order[k]];
        if (d.dv) rewrite_deltas(U, d.dv, ab);
        desc = "u " + to_string(i) + "->" + to_string(j);
        return join(U);
    }
    if (mv == 's' || mv == 'b') {
        // s: swap two units; b: move a block of 2..5 consecutive units
        DeltaInfo d = delta_of(U);
        map<int, int> cntOf; for (size_t k = 0; k < d.idx.size(); k++) cntOf[d.idx[k]] = d.cnt[k];
        vector<int> order(n); for (int k = 0; k < n; k++) order[k] = k;
        if (mv == 's') {
            int i = rnd(n), j = rnd(2) ? max(0, min(n - 1, i + rnd(21) - 10)) : rnd(n); if (i == j) return "";
            swap(order[i], order[j]);
            desc = "s " + to_string(i) + "<->" + to_string(j);
        } else {
            int L = 2 + rnd(4), i = rnd(n - L + 1);
            vector<int> blk(order.begin() + i, order.begin() + i + L);
            order.erase(order.begin() + i, order.begin() + i + L);
            int j = rnd(2) ? max(0, min((int)order.size(), i + rnd(21) - 10)) : rnd(order.size() + 1);
            if (j == i) return "";
            order.insert(order.begin() + j, blk.begin(), blk.end());
            desc = "b " + to_string(i) + "+" + to_string(L) + "->" + to_string(j);
        }
        vector<string> V(n); map<int, int> ab;
        for (int k = 0; k < n; k++) { V[k] = U[order[k]]; if (cntOf.count(order[k])) ab[k] = cntOf[order[k]]; }
        if (d.dv) rewrite_deltas(V, d.dv, ab);
        return join(V);
    }
    if (mv == 'd') {
        DeltaInfo d = delta_of(U); int m = d.idx.size(); if (m < 2) return "";
        int a = rnd(m), b = rnd(2) ? max(0, min(m - 1, a + rnd(15) - 7)) : rnd(m); if (a == b) return "";
        // move delta unit a to the slot of delta unit b (within the delta units' slots)
        vector<pair<int, string>> items; for (int k = 0; k < m; k++) items.push_back({d.cnt[k], U[d.idx[k]]});
        auto it = items[a]; items.erase(items.begin() + a); items.insert(items.begin() + b, it);
        map<int, int> ab;
        for (int k = 0; k < m; k++) { U[d.idx[k]] = items[k].second; ab[d.idx[k]] = items[k].first; }
        rewrite_deltas(U, d.dv, ab);
        desc = "d " + to_string(a) + "->" + to_string(b);
        return join(U);
    }
    if (mv == 'r') {
        vector<int> lits; for (int k = 0; k < n; k++) if (U[k].find('\n') != string::npos) lits.push_back(k);
        if (lits.empty()) return "";
        int k = lits[rnd(lits.size())]; string& u = U[k];
        size_t a = u.find('`'), b = u.find('`', a + 1);
        string body = u.substr(a + 1, b - a - 1);
        vector<string> rows; { size_t s = 0; while (true) { size_t e = body.find('\n', s); if (e == string::npos) { rows.push_back(body.substr(s)); break; } rows.push_back(body.substr(s, e - s)); s = e + 1; } }
        int m = rows.size(); if (m < 2) return "";
        int i = rnd(m - 1), j = rnd(m - 1); if (i == j) return "";
        auto it = rows[i]; rows.erase(rows.begin() + i); rows.insert(rows.begin() + j, it);
        string nb; for (int q = 0; q < m; q++) { if (q) nb += '\n'; nb += rows[q]; }
        u = u.substr(0, a + 1) + nb + u.substr(b);
        desc = "r " + to_string(k) + ":" + to_string(i) + "->" + to_string(j);
        return join(U);
    }
    if (mv == 'g') {
        vector<int> ip = idpos(P); set<char> used; for (int p : ip) used.insert(P[p]);
        vector<char> uv(used.begin(), used.end());
        char a = uv[rnd(uv.size())], b = letters[rnd(letters.size())]; if (a == b) return "";
        string Q = P;
        for (int p : ip) { if (P[p] == a) Q[p] = b; else if (P[p] == b) Q[p] = a; }
        desc = string("g ") + a + "<->" + b;
        return Q;
    }
    if (mv == 'l') {
        // swap a locally-bound letter (arrow parameter) with another letter inside one unit
        int k = rnd(n); string& u = U[k];
        vector<int> ip = idpos(u); if (ip.empty()) return "";
        set<char> params;
        for (int p : ip) {
            size_t e = p + 1;
            if (u.compare(e, 2, "=>") == 0) params.insert(u[p]);            // x=>
            else if (u[e] == ',' || u[e] == ')' || u[e] == '=') {             // (x,y)=> / (x=..)=>
                // is this inside an arrow parameter list?  find enclosing '(' and check ')=>' after matching ')'
                int d = 0; int s = p - 1;
                for (; s >= 0; s--) { if (u[s] == ')') d++; else if (u[s] == '(') { if (!d) break; d--; } }
                if (s < 0) continue;
                d = 0; size_t t = s;
                for (; t < u.size(); t++) { if (u[t] == '(') d++; else if (u[t] == ')') { if (!--d) break; } }
                if (t + 2 < u.size() && u.compare(t + 1, 2, "=>") == 0) {
                    // only names directly in the list (not in default values): previous char '(' or ','
                    if (u[p - 1] == '(' || u[p - 1] == ',') params.insert(u[p]);
                }
            }
        }
        if (params.empty()) return "";
        vector<char> pv(params.begin(), params.end());
        char a = pv[rnd(pv.size())], b = letters[rnd(letters.size())]; if (a == b) return "";
        string v = u;
        for (int p : ip) { if (u[p] == a) v[p] = b; else if (u[p] == b) v[p] = a; }
        u = v;
        desc = "l " + to_string(k) + " " + a + "<->" + b;
        return join(U);
    }
    return "";
}

static string tmpdir;
static bool check(const string& P, int tid) {
    string f = tmpdir + "/opt_chk" + to_string(getpid()) + "_" + to_string(tid) + ".js";
    wr(f, P);
    string cmd = "node exp/check.js " + f + " 2>&1 | tail -1";
    FILE* p = popen(cmd.c_str(), "r"); char buf[4096]; string out; while (fgets(buf, sizeof buf, p)) out += buf; pclose(p);
    return out.find("ok 176/176") != string::npos && out.find("missing: \n") != string::npos;
}

int main(int argc, char** argv) {
    if (argc < 5) { fprintf(stderr, "usage\n"); return 1; }
    string in = argv[1], out = argv[2]; long iters = atol(argv[3]); rng = atoll(argv[4]) * 2654435761ULL + 1;
    string moves = argc > 5 ? argv[5] : "uddrgl";
    const char* td = getenv("TMPDIR"); tmpdir = td ? td : "/tmp";
    Model M[2];
    for (int i = 6; i < argc; i++) { setkv(M[0].cfg, argv[i]); setkv(M[1].cfg, argv[i]); }
    // lottery: LOT=margin, LOTCFG="k=v k=v ..." (exact model in template order), LOTB=142, LOTMAX=payload bytes to beat
    double LOT = getenv("LOT") ? atof(getenv("LOT")) : -1;
    int LOTMAX = getenv("LOTMAX") ? atoi(getenv("LOTMAX")) : 99999;
    Model X[2];
    if (LOT >= 0) for (auto& x : X) { x.cfg = M[0].cfg; stringstream ss(getenv("LOTCFG") ? getenv("LOTCFG") : ""); string kv; while (ss >> kv) setkv(x.cfg, kv); x.cfg.fast = getenv("LOTEXACT") != nullptr; }
    int nhit = 0; std::mutex mu;
    auto lottery = [&](Model& x, const string& c, int tid) {
        vector<uint8_t> bits; vector<double> Q;
        int lr, wa; double lm;
        { std::lock_guard<std::mutex> lk(mu); lr = 58 + rnd(15); wa = 6 + rnd(2); lm = rnd(3) == 0 ? .93 : rnd(2) ? .92 : .91; }
        x.cfg.lr = lr; x.cfg.wa = wa; x.cfg.lm = lm;
        double id = x.run(c, &bits, &Q) / log2(142.0);
        static std::atomic<int> ntr{0}; if (++ntr % 200 == 0) fprintf(stderr, "lottery traces %d\n", ntr.load());
        for (int rx = 0; rx < 2; rx++) for (int e = 5; e <= 7; e++) for (int m = 1; m <= 9; m++) {
            double th = m * pow(10, e); if (th > 1.5e7) continue;
            int nb = try_encode(bits, Q, th, 142, 5, rx);
            if (nb > 0 && nb <= LOTMAX) {
                std::lock_guard<std::mutex> lk(mu);
                if (nb > LOTMAX) return;
                if (!check(c, tid + 10)) { fprintf(stderr, "LOTHIT invalid prog\n"); return; }
                char pb[64]; snprintf(pb, 64, "_lr%d_wa%d_lm%g_%s", lr, wa, lm, rx ? "x1" : "o1");
                string fn = string("b8/lothits/hit") + to_string(getpid()) + "_" + to_string(nhit++) + "_" + to_string(nb) + "_" + to_string((int)th) + pb + ".js";
                wr(fn, c); LOTMAX = nb - 1;
                fprintf(stderr, "LOTHIT %s ideal=%.2f payload=%d th=%g\n", fn.c_str(), id, nb, th);
            }
        }
    };
    string P = rd(in);
    const size_t STEP = 1024;
    vector<Model::Snap> S;
    auto resnap = [&]() { S.clear(); return M[0].run(P, nullptr, nullptr, nullptr, 0, &S, STEP) / log2(142.0); };
    auto evalc = [&](Model& m, const string& c) {
        size_t p = 0; while (p < c.size() && p < P.size() && c[p] == P[p]) p++;
        int k = -1; for (int i = 0; i < (int)S.size(); i++) if (S[i].pos <= p) k = i;
        if (k <= 0) return m.run(c) / log2(142.0);
        m.load(S[k]);
        return m.run(c, nullptr, nullptr, nullptr, S[k].pos) / log2(142.0);
    };
    double best = resnap();
    double TEMP = getenv("TEMP") ? atof(getenv("TEMP")) : 0, RESET = getenv("RESET") ? atof(getenv("RESET")) : 3;
    double gbest = best; string Pbest = P; bool verified = true;
    fprintf(stderr, "start %.3f\n", best);
    for (long it = 0; it < iters; it += 2) {
        string d0, d1, c0, c1;
        auto bad = [&](const string& c) { return c.empty() || c == P || c[0] < 'p' || c[0] > 'z'; };
        while (bad(c0 = mutate(P, moves, d0)));
        while (bad(c1 = mutate(P, moves, d1)));
        double v0, v1;
        thread t([&] { v1 = evalc(M[1], c1); if (LOT >= 0 && v1 < best + LOT) lottery(X[1], c1, 1); });
        v0 = evalc(M[0], c0);
        if (LOT >= 0 && v0 < best + LOT) lottery(X[0], c0, 0);
        t.join();
        vector<pair<double, pair<string*, string*>>> cs = {{v0, {&c0, &d0}}, {v1, {&c1, &d1}}};
        sort(cs.begin(), cs.end(), [](auto& a, auto& b) { return a.first < b.first; });
        for (auto& [v, pr] : cs) {
            char mt = (*pr.second)[0];
            bool safe = mt == 'g' || mt == 'd' || mt == 'r';
            double u01 = (rnd(1 << 30) + 0.5) / (1 << 30);
            bool take = v < best - 0.005 || (TEMP > 0 && safe && u01 < exp(-(v - best) / TEMP));
            if (!take) continue;
            if (!safe || v < gbest - 0.005) {
                if (!check(*pr.first, 0)) {
                    fprintf(stderr, "it %ld %s => %.3f  INVALID\n", it, pr.second->c_str(), v);
                    if (safe && P != Pbest) { P = Pbest; best = resnap(); fprintf(stderr, "revert to best %.3f\n", best); }
                    continue;
                }
                verified = true;
            } else verified = false;
            P = *pr.first; best = resnap();
            if (best < gbest - 0.005 && verified) {
                gbest = best; Pbest = P; wr(out, P);
                fprintf(stderr, "it %ld %s => %.3f (%.3f)\n", it, pr.second->c_str(), best, v);
            } else if (TEMP > 0) fprintf(stderr, "it %ld cur %.3f best %.3f\n", it, best, gbest);
            break;
        }
        if (TEMP > 0 && best > gbest + RESET) { P = Pbest; best = resnap(); }
    }
    P = Pbest; best = gbest;
    fprintf(stderr, "final %.3f\n", best);
    wr(out, P);
}
