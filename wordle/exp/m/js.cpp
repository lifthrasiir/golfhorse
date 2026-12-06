// Joint search over contexts/Z/order/params on the fast replica (core.h).
// usage: js in.json out.json [rounds] [sa_batches]   env: NTH, SEED, T0, NOADD, PARAMS=1 (tune K/w0d/lrc), MAXN
#include "core.h"
#include <random>
#include <chrono>

static double now_s() { return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count(); }

int main(int argc, char** argv) {
    if (getenv("NTH")) NTH = atoi(getenv("NTH"));
    string in = argv[1], out = argv[2];
    int rounds = argc > 3 ? atoi(argv[3]) : 3, sa = argc > 4 ? atoi(argv[4]) : 0;
    parse_sets(); init_posord(); load_words(); string Y; State st = load_state(in, Y);
    if (getenv("YOV")) Y = getenv("YOV");
    build_decisions(Y);
    // optional overrides of model params from env
    auto envd = [](const char* k, double& v) { if (getenv(k)) v = atof(getenv(k)); };
    auto envi = [](const char* k, int& v) { if (getenv(k)) v = atoi(getenv(k)); };
    envd("K", st.m.K); envd("LRC", st.m.lrc); envd("W0D", st.m.w0d); envd("A0", st.m.a0); envd("EPS", st.m.eps);
    envi("A0M", st.m.a0m); envd("A0O", st.m.a0o); envd("A0D", st.m.a0d); envd("LRD", st.m.lrd); envi("LRM", st.m.lrm); envi("W0M", st.m.w0m);
    MP old = st.m;
    envi("IMOD", st.m.imod); envd("IB", st.m.ib); envd("A1B", st.m.a1b);
    if (getenv("REMAP")) {   // map each z to the new formula's nearest (log I, log a1); old formula has base 2
        double ob = getenv("OLDBASE") ? atof(getenv("OLDBASE")) : 2.0;
        for (auto& z : st.Z) {
            double ti = log(pow(ob, old.ib - z % old.imod)), ta = log(A1_of(old, z));
            double bd = 1e18; int bz = z;
            for (int y = 0; y < 128; y++) if (!bad_char(y)) { double dd = pow(log(I_of(st.m, y)) - ti, 2) + pow(log(A1_of(st.m, y)) - ta, 2); if (dd < bd) { bd = dd; bz = y; } }
            z = bz;
        }
    }
    int maxn = getenv("MAXN") ? atoi(getenv("MAXN")) : 40;
    vector<int> valid_Z; for (int z = 0; z < 128; z++) if (!bad_char(z) && !(st.m.a0m == 2 && z == 0)) valid_Z.push_back(z);
    vector<int> all_codes; for (int c = 1; c < 13122; c++) if (valid_code(c)) all_codes.push_back(c);

    double cur = eval_state(st), obj = cur + st.tp();
    printf("START n=%zu data=%.4f tp=%d obj=%.4f\n", st.codes.size(), cur, st.tp(), obj); fflush(stdout);
    save_state(out, st, cur);
    double t_start = now_s();
    auto accept = [&](const State& s, double d, const char* tag) {
        double o = d + s.tp();
        printf("  [%s] obj %.4f -> %.4f (data %.4f tp %d n %zu) %.0fs\n", tag, obj, o, d, s.tp(), s.codes.size(), now_s() - t_start); fflush(stdout);
        st = s; cur = d; obj = o; save_state(out, st, cur);
    };

    auto tune_z = [&]() {
        for (int j = 0; j < (int)st.codes.size(); j++) {
            // other columns fixed
            auto lys = get_lys(st);
            vector<double> sc(valid_Z.size());
            run_par((int)valid_Z.size(), [&](int k) {
                State s = st; s.Z[j] = valid_Z[k];
                auto l = CACHE.get_ly(s.codes[j], s.Z[j], A0_of(s.m, j, s.Z[j]), s.m, false);
                vector<const float*> L; for (auto& p : lys) L.push_back(p->data()); L[j] = l->data();
                sc[k] = eval_ly(L, s.m);
            });
            int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[b] < cur - 0.003) { State s = st; s.Z[j] = valid_Z[b]; CACHE.get_ly(s.codes[j], s.Z[j], A0_of(s.m, j, s.Z[j]), s.m); char t[32]; snprintf(t, 32, "Z%d=%d", j, s.Z[j]); accept(s, sc[b], t); }
        }
    };
    auto tune_params = [&]() {
        if (!getenv("PARAMS")) return;
        for (int pass = 0; pass < 3; pass++) {
            bool imp = false;
            vector<State> cs;
            if (!getenv("FIXK")) for (double dK : {-6, -3, -2, -1, 1, 2, 3, 6}) { State s = st; s.m.K += dK; if (s.m.K >= 100 && s.m.K <= 999) cs.push_back(s); }
            if (!getenv("FIXW")) for (double dw : {-20, -10, -5, -2, 2, 5, 10, 20}) { State s = st; s.m.w0d += dw; if (s.m.w0d >= 100 && s.m.w0d <= 999) cs.push_back(s); }
            if (!getenv("FIXLR")) for (double dl : {-1, 1}) { State s = st; s.m.lrc += dl; if (s.m.lrc >= 1 && s.m.lrc <= 9) cs.push_back(s); }
            vector<double> sc(cs.size());
            run_par((int)cs.size(), [&](int k) { sc[k] = eval_state(cs[k], false); });
            int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (!cs.empty() && sc[b] < cur - 0.003) { char t[64]; snprintf(t, 64, "P K=%g w0d=%g lr=%g", cs[b].m.K, cs[b].m.w0d, cs[b].m.lrc); accept(cs[b], sc[b], t); imp = true; }
            if (!imp) break;
        }
    };
    auto order = [&](int steps) {
        for (int step = 0; step < steps; step++) {
            int n = (int)st.codes.size();
            vector<pair<int, int>> pr; for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) pr.push_back({a, b});
            auto lys = get_lys(st);
            vector<double> sc(pr.size());
            run_par((int)pr.size(), [&](int k) {
                int a = pr[k].first, b = pr[k].second;
                State s = st; swap(s.codes[a], s.codes[b]); swap(s.Z[a], s.Z[b]);
                if (s.m.a0m == 1) { sc[k] = eval_state(s, false); return; }
                vector<const float*> L; for (auto& p : lys) L.push_back(p->data()); swap(L[a], L[b]);
                sc[k] = eval_ly(L, s.m);
            });
            int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[b] < cur - 0.01) { State s = st; swap(s.codes[pr[b].first], s.codes[pr[b].second]); swap(s.Z[pr[b].first], s.Z[pr[b].second]); accept(s, sc[b], "ORD"); }
            else break;
        }
    };
    auto mutate = [&]() {
        if (getenv("NOMUT")) return;
        for (int pass = 0; pass < 4; pass++) {
            int n = (int)st.codes.size();
            unordered_set<int> used(st.codes.begin(), st.codes.end());
            vector<pair<int, int>> jobs;
            for (int j = 0; j < n; j++) for (int pos = 0; pos < 9; pos++) {
                int od = (st.codes[j] / POW3[pos]) % 3;
                for (int nd = 0; nd < 3; nd++) { if (nd == od) continue; int nc = st.codes[j] + (nd - od) * POW3[pos]; if (valid_code(nc) && !used.count(nc)) jobs.push_back({j, nc}); }
            }
            auto lys = get_lys(st);
            struct R { double o; int z; };
            vector<R> res(jobs.size());
            run_par((int)jobs.size(), [&](int k) {
                int j = jobs[k].first, nc = jobs[k].second;
                vector<const float*> L; for (auto& p : lys) L.push_back(p->data());
                State s = st; s.codes[j] = nc;
                R best{1e18, 0};
                for (int z : {st.Z[j], 40, 60, 75, 90}) {
                    s.Z[j] = z;
                    auto l = CACHE.get_ly(nc, z, A0_of(s.m, j, z), s.m, false); L[j] = l->data();
                    double o = eval_ly(L, s.m) + s.tp();
                    if (o < best.o) best = {o, z};
                }
                res[k] = best;
            });
            int b = 0; for (int k = 1; k < (int)res.size(); k++) if (res[k].o < res[b].o) b = k;
            if (res[b].o < obj - 0.02) {
                State s = st; s.codes[jobs[b].first] = jobs[b].second; s.Z[jobs[b].first] = res[b].z;
                char t[64]; snprintf(t, 64, "MUT j=%d %d->%d", jobs[b].first, st.codes[jobs[b].first], jobs[b].second);
                accept(s, res[b].o - s.tp(), t);
            } else break;
        }
    };
    auto drop = [&]() {
        for (;;) {
            int n = (int)st.codes.size();
            vector<double> sc(n);
            run_par(n, [&](int j) { State s = st; s.codes.erase(s.codes.begin() + j); s.Z.erase(s.Z.begin() + j); sc[j] = eval_state(s, false) + s.tp(); });
            int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[b] < obj - 0.01) { State s = st; s.codes.erase(s.codes.begin() + b); s.Z.erase(s.Z.begin() + b); accept(s, sc[b] - s.tp(), "DROP"); }
            else break;
        }
    };
    vector<int> pool;
    auto add_scan = [&]() {
        if (getenv("NOADD")) return;
        unordered_set<int> used(st.codes.begin(), st.codes.end());
        vector<int> cands; for (int c : all_codes) if (!used.count(c)) cands.push_back(c);
        auto lys = get_lys(st);
        int n = (int)st.codes.size();
        vector<double> sc(cands.size());
        run_par((int)cands.size(), [&](int k) {
            auto C = build_cnt(cands[k]);
            // ly for z=72 at position n (end)
            MP m = st.m; int z = 72; double I = I_of(m, z), a1 = A1_of(m, z), a0 = A0_of(m, n, z);
            vector<float> v(N_DEC);
            for (int i = 0; i < N_DEC; i++) v[i] = (float)(log(C->n0[i] * I + a0) - log(C->n1[i] + a1));
            vector<const float*> L; for (auto& p : lys) L.push_back(p->data()); L.push_back(v.data());
            sc[k] = eval_ly(L, m) + st.tp() + 1 + utf8_len(cands[k]);
        });
        vector<int> idx(cands.size()); for (size_t i = 0; i < idx.size(); i++) idx[i] = (int)i;
        sort(idx.begin(), idx.end(), [&](int a, int b) { return sc[a] < sc[b]; });
        pool.clear(); for (int i = 0; i < 150 && i < (int)idx.size(); i++) pool.push_back(cands[idx[i]]);
        printf("  [SCAN] best add %d obj %.4f (cur %.4f)\n", cands[idx[0]], sc[idx[0]], obj); fflush(stdout);
        // try adds of top 30 at several positions/z
        for (int as = 0; as < 2 && (int)st.codes.size() < maxn; as++) {
            vector<tuple<int, int, int>> jobs; int nn = (int)st.codes.size();
            int cnt = 0; unordered_set<int> u2(st.codes.begin(), st.codes.end());
            for (int c : pool) { if (u2.count(c)) continue; if (++cnt > 30) break; for (int pos : {0, nn / 3, 2 * nn / 3, nn}) for (int z : {30, 50, 65, 75, 90, 110}) jobs.push_back({c, pos, z}); }
            vector<double> r(jobs.size());
            run_par((int)jobs.size(), [&](int k) { auto [c, pos, z] = jobs[k]; State s = st; s.codes.insert(s.codes.begin() + pos, c); s.Z.insert(s.Z.begin() + pos, z); r[k] = eval_state(s, false) + s.tp(); });
            int b = (int)(min_element(r.begin(), r.end()) - r.begin());
            if (r[b] < obj - 0.02) { auto [c, pos, z] = jobs[b]; State s = st; s.codes.insert(s.codes.begin() + pos, c); s.Z.insert(s.Z.begin() + pos, z); char t[64]; snprintf(t, 64, "ADD %d pos %d z %d", c, pos, z); accept(s, r[b] - s.tp(), t); }
            else break;
        }
        // 1-for-1 swaps with top 25
        for (int sp = 0; sp < 2; sp++) {
            vector<tuple<int, int, int>> jobs; int nn = (int)st.codes.size();
            unordered_set<int> u2(st.codes.begin(), st.codes.end()); int cnt = 0;
            for (int c : pool) { if (u2.count(c)) continue; if (++cnt > 25) break; for (int j = 0; j < nn; j++) jobs.push_back({c, j, 0}); }
            vector<pair<double, int>> r(jobs.size());
            auto lys2 = get_lys(st);
            run_par((int)jobs.size(), [&](int k) {
                auto [c, j, _] = jobs[k]; State s = st; s.codes[j] = c;
                vector<const float*> L; for (auto& p : lys2) L.push_back(p->data());
                pair<double, int> best{1e18, 0};
                for (int z : {st.Z[j], 50, 72, 90}) { s.Z[j] = z; auto l = CACHE.get_ly(c, z, A0_of(s.m, j, z), s.m, false); L[j] = l->data(); double o = eval_ly(L, s.m) + s.tp(); if (o < best.first) best = {o, z}; }
                r[k] = best;
            });
            int b = 0; for (int k = 1; k < (int)r.size(); k++) if (r[k].first < r[b].first) b = k;
            if (r[b].first < obj - 0.02) { auto [c, j, _] = jobs[b]; State s = st; s.codes[j] = c; s.Z[j] = r[b].second; char t[64]; snprintf(t, 64, "SWAP j=%d -> %d", j, c); accept(s, r[b].first - s.tp(), t); }
            else break;
        }
    };

    for (int rd = 1; rd <= rounds; rd++) {
        double o0 = obj;
        printf("=== ROUND %d obj %.4f ===\n", rd, obj); fflush(stdout);
        tune_z(); tune_params(); order(getenv("ORDN") ? atoi(getenv("ORDN")) : 10); drop(); mutate(); add_scan(); tune_z(); order(getenv("ORDN") ? atoi(getenv("ORDN")) : 10);
        if (o0 - obj < 0.05) break;
    }

    if (sa > 0) {
        mt19937 rng(getenv("SEED") ? atoi(getenv("SEED")) : 1);
        double T0 = getenv("T0") ? atof(getenv("T0")) : 0.2;
        State cs = st; double co = obj; State bs = st; double bo = obj;
        if (pool.empty()) pool = all_codes;
        for (int it = 0; it < sa; it++) {
            double temp = T0 * pow(0.08, (double)it / max(1, sa - 1));
            int NC = 2 * NTH;
            vector<State> cands(NC, cs);
            for (auto& s : cands) {
                int nm = 1 + (rng() % 3 == 0);
                for (int mm = 0; mm < nm; mm++) {
                    int mv = rng() % 100, n = (int)s.codes.size();
                    unordered_set<int> used(s.codes.begin(), s.codes.end());
                    if (mv < 25) { int j = rng() % n, pos = rng() % 9; int od = (s.codes[j] / POW3[pos]) % 3, nd = rng() % 3; int nc = s.codes[j] + (nd - od) * POW3[pos]; if (nd != od && valid_code(nc) && !used.count(nc)) s.codes[j] = nc; }
                    else if (mv < 50) { int j = rng() % n; int nz = s.Z[j] + (int)(rng() % 17) - 8; if (nz >= 0 && nz < 128 && !bad_char(nz)) s.Z[j] = nz; }
                    else if (mv < 70) { int a = rng() % n, b = rng() % n; swap(s.codes[a], s.codes[b]); swap(s.Z[a], s.Z[b]); }
                    else if (mv < 82) { int j = rng() % n, nc = pool[rng() % pool.size()]; if (!used.count(nc)) { s.codes[j] = nc; s.Z[j] = valid_Z[rng() % valid_Z.size()]; } }
                    else if (mv < 92) { if ((rng() & 1) && n > 15) { int j = rng() % n; s.codes.erase(s.codes.begin() + j); s.Z.erase(s.Z.begin() + j); }
                        else if (n < maxn) { int nc = pool[rng() % pool.size()]; if (!used.count(nc)) { int p = rng() % (n + 1); s.codes.insert(s.codes.begin() + p, nc); s.Z.insert(s.Z.begin() + p, 40 + rng() % 70); } } }
                    else if (getenv("PARAMS")) { int w = rng() % 3; if (w == 0 && !getenv("FIXK")) s.m.K += (int)(rng() % 7) - 3; else if (w == 1 && !getenv("FIXW")) s.m.w0d += ((int)(rng() % 7) - 3) * 3; else if (!getenv("FIXLR")) s.m.lrc = max(1.0, min(9.0, s.m.lrc + (rng() & 1 ? 1 : -1))); }
                }
            }
            vector<double> os(NC);
            run_par(NC, [&](int k) { os[k] = eval_state(cands[k], true) + cands[k].tp(); });
            int b = (int)(min_element(os.begin(), os.end()) - os.begin());
            if (os[b] < co || uniform_real_distribution<double>(0, 1)(rng) < exp((co - os[b]) / temp)) {
                cs = cands[b]; co = os[b];
                if (co < bo - 0.003) { bs = cs; bo = co; printf("  [SA %d T=%.3f] best %.4f n=%zu\n", it, temp, bo, bs.codes.size()); fflush(stdout); st = bs; obj = bo; cur = bo - bs.tp(); save_state(out, st, cur); }
            }
            if ((it + 1) % 200 == 0) { printf("  [SA %d] cur %.4f best %.4f %.0fs\n", it + 1, co, bo, now_s() - t_start); fflush(stdout); }
        }
        st = bs; obj = bo; cur = bo - bs.tp();
        // polish
        tune_z(); order(10);
    }
    printf("FINAL obj %.4f data %.4f tp %d n %zu K=%g w0d=%g lr=%g\n", obj, cur, st.tp(), st.codes.size(), st.m.K, st.m.w0d, st.m.lrc);
}
