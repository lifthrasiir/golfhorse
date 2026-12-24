#include <algorithm>
#include <mutex>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>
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
#include <chrono>
#include <filesystem>
#include <cstdlib>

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

// o: swap the operands of a random binary operator (validated by check.js before acceptance)
static string opswap(const string& P, string& desc) {
    static const string ops = "*+<>&|^"; vector<int> c;
    for (int i = 1; i + 1 < (int)P.size(); i++) if (ops.find(P[i]) != string::npos && P[i - 1] != '\n') c.push_back(i);
    if (c.empty()) return "";
    int i = c[rnd(c.size())], w = 1; if (P[i] == P[i + 1]) { w = 2; if (P[i] == '*' || P[i] == '<' || P[i] == '>') return ""; }
    if (P[i - 1] == P[i] || P[i - 1] == '=' || P[i + w] == '=') return "";
    int l = i, r = i + w, N = P.size();
    // left atom: (word | balanced bracket)+ joined by '.' or '**'
    auto lb = [&](int e) { int d = 0, k = e; for (; k >= 0 && P[k] != '\n'; k--) { if (P[k] == ')' || P[k] == ']') d++; else if (P[k] == '(' || P[k] == '[') if (!--d) return k; } return -1; };
    auto rb = [&](int e) { int d = 0, k = e; for (; k < N && P[k] != '\n'; k++) { if (P[k] == '(' || P[k] == '[') d++; else if (P[k] == ')' || P[k] == ']') if (!--d) return k; } return -1; };
    while (l > 0) {
        char x = P[l - 1];
        if (is_word(x) || x == '.') l--;
        else if ((x == ')' || x == ']') && !(l < i && is_word(P[l]) )) { int k = lb(l - 1); if (k < 0) return ""; l = k; }
        else if (l > 1 && x == '*' && P[l - 2] == '*' && l < i) l -= 2;
        else break;
    }
    while (l > 0 && (P[l - 1] == '~' || P[l - 1] == '!')) l--;
    while (r < N && (P[r] == '~' || P[r] == '-' || P[r] == '!')) r++;
    int r0 = r;
    while (r < N) {
        char x = P[r];
        if (is_word(x) || x == '.') r++;
        else if (x == '(' || x == '[') { int k = rb(r); if (k < 0) return ""; r = k + 1; }
        else if (r + 1 < N && x == '*' && P[r + 1] == '*' && r > r0) r += 2;
        else break;
    }
    if (l == i || r == r0) return "";
    string op = P.substr(i, w); if (op == "<") op = ">"; else if (op == ">") op = "<";
    desc = "o " + P.substr(l, r - l);
    return P.substr(0, l) + P.substr(i + w, r - i - w) + op + P.substr(l, i - l) + P.substr(r);
}

static string tag;
static bool check(const string& P) {
    string f = "chk_" + tag + ".js"; wr(f, P);
    FILE* p = popen(("timeout 90 node exp/check.js " + f + " 2>&1 | tail -1").c_str(), "r"); char buf[4096]; string out; while (fgets(buf, sizeof buf, p)) out += buf; pclose(p);
    return out.find("ok 176/176") != string::npos;
}

// oa start.js seed seconds moves [cfg...]   env TEMP RESET SYNC(s)
int main(int argc, char** argv) {
    if (argc < 5) return 1;
    string P = rd(argv[1]), moves = argv[4]; tag = argv[2]; rng = atoll(argv[2]) * 2654435761ULL + 1; double limit = atof(argv[3]);
    for (int i = 0; i < 20; i++) rnd(2);
    auto env = [](const char* k, double d) { return getenv(k) ? atof(getenv(k)) : d; };
    double TEMP = env("TEMP", .05), RESET = env("RESET", 1.5), SYNC = env("SYNC", 1800);
    Model M; for (int i = 5; i < argc; i++) setkv(M.cfg, argv[i]);
    auto T0 = std::chrono::steady_clock::now(); auto el = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - T0).count(); };
    vector<Model::Snap> S;
    auto resnap = [&] { S.clear(); return M.run(P, nullptr, nullptr, nullptr, 0, &S, 1024) / log2(142.0); };
    auto evalc = [&](const string& c) {
        size_t p = 0; while (p < c.size() && p < P.size() && c[p] == P[p]) p++;
        int k = -1; for (int i = 0; i < (int)S.size(); i++) if (S[i].pos <= p) k = i;
        if (k <= 0) return M.run(c) / log2(142.0);
        M.load(S[k]); return M.run(c, nullptr, nullptr, nullptr, S[k].pos) / log2(142.0);
    };
    double best = resnap(), gbest = best, start = best, last = 0; string Pb = P; set<string> badset; long it = 0;
    auto save = [&] { wr("best_" + tag + ".tmp", Pb); rename(("best_" + tag + ".tmp").c_str(), ("best_" + tag + ".js").c_str()); char b[64]; snprintf(b, 64, "%.4f\n", gbest); wr("score_" + tag + ".txt", b); };
    if (!check(P)) { printf("seed %s: START PROGRAM FAILS check.js\n", tag.c_str()); return 1; }
    save(); fprintf(stderr, "start %.3f\n", best);
    for (; el() < limit; it++) {
        string d, c; do { d.clear(); int k = rnd(moves.size()); c = moves[k] == 'o' ? opswap(P, d) : mutate(P, string(1, moves[k]), d); } while (c.empty() || c == P || c[0] < 'p' || c[0] > 'z');
        double v = evalc(c); char mt = d[0]; bool safe = mt == 'g' || mt == 'd' || mt == 'r';
        double u = (rnd(1 << 30) + .5) / (1 << 30);
        if (v < best - .005 || (TEMP > 0 && safe && u < exp(-(v - best) / TEMP))) {
            bool ok = true;
            if (!safe || v < gbest - .005) {
                ok = !badset.count(c) && check(c);
                if (!ok) { badset.insert(c); if (safe && P != Pb) { P = Pb; best = resnap(); } }
            }
            if (ok) {
                P = c; best = resnap();
                if (best < gbest - .005) { gbest = best; Pb = P; save(); fprintf(stderr, "%.0fs it %ld %s => %.3f\n", el(), it, d.c_str(), best); }
            }
        }
        if (best > gbest + RESET) { P = Pb; best = resnap(); }
        if (el() - last > SYNC) {   // adopt a clearly better state from another seed
            last = el(); double mn = gbest - .25; string who;
            for (auto& e : std::filesystem::directory_iterator(".")) { string f = e.path().filename().string(); if (f.rfind("score_", 0) == 0) { double x = atof(rd(f).c_str()); if (x > 0 && x < mn) { mn = x; who = f.substr(6, f.size() - 10); } } }
            if (!who.empty()) { string q = rd("best_" + who + ".js"); if (check(q)) { P = q; best = resnap(); if (best < gbest) { gbest = best; Pb = P; save(); } fprintf(stderr, "%.0fs sync from %s => %.3f\n", el(), who.c_str(), best); } }
        }
    }
    unlink(("chk_" + tag + ".js").c_str());
    printf("seed %s: start %.3f best %.3f  iterations %ld\n", tag.c_str(), start, gbest, it);
}
