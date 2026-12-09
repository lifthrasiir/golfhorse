// Upgraded joint search + 2-digit mutations + multi-regime add_scan + order moves + SA
// usage: js2 in.json out.json [rounds=3] [sa_batches=0]
#include "core.h"
#include <random>
#include <chrono>

static double now_s() { return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count(); }

static int NPOS = getenv("X9") ? 10 : 9;
static bool valid_code2(int c) {
    if (!valid_code(c)) return false;
    if (FEAT8 != 13 && (c / 6561) % 3 == 2) return false; // dbl:V is constant (wasted)
    { static int X9C = getenv("X9") ? atoi(getenv("X9")) : 0; if (X9C != 7 && (c / 19683) % 3 == 2) return false; }
    return true;
}

int main(int argc, char** argv) {
    NTH = getenv("NTH") ? atoi(getenv("NTH")) : 10;
    string in = argv[1], out = argv[2];
    int rounds = argc > 3 ? atoi(argv[3]) : 3, sa = argc > 4 ? atoi(argv[4]) : 0;
    load_words(); string Y; State st = load_state(in, Y);
    if (getenv("YOV")) Y = getenv("YOV");
    build_decisions(Y);
    if (getenv("EPS")) st.m.eps = atof(getenv("EPS"));
    if (getenv("LRC")) st.m.lrc = atof(getenv("LRC"));
    if (getenv("W0D")) st.m.w0d = atof(getenv("W0D"));

    // Clean any wasted dig8=2 in initial state (keep identical context)
    if (FEAT8 != 13) for (int& c : st.codes) if ((c / 6561) % 3 == 2) c -= 2 * 6561;

    int maxn = getenv("MAXN") ? atoi(getenv("MAXN")) : 40;
    vector<int> valid_Z; for (int z = 0; z < 128; z++) if (!bad_char(z)) valid_Z.push_back(z);
    vector<int> all_codes; for (int c = 1; c < (getenv("MAXC") ? atoi(getenv("MAXC")) : 13122); c++) if (valid_code2(c)) all_codes.push_back(c);

    double cur = eval_state(st), obj = cur + st.tp();
    printf("START Y=%s n=%zu data=%.4f tp=%d obj=%.4f (K=%g w0d=%g lr=%g eps=%g)\n",
           Y.c_str(), st.codes.size(), cur, st.tp(), obj, st.m.K, st.m.w0d, st.m.lrc, st.m.eps);
    fflush(stdout);
    save_state(out, st, cur);
    double t_start = now_s();

    auto accept = [&](const State& s, double d, const char* tag) {
        double o = d + s.tp();
        printf("  [%s] obj %.4f -> %.4f (data %.4f tp %d n %zu) %.0fs\n",
               tag, obj, o, d, s.tp(), s.codes.size(), now_s() - t_start);
        fflush(stdout);
        st = s; cur = d; obj = o; save_state(out, st, cur);
    };

    auto tune_z = [&]() {
        for (int j = 0; j < (int)st.codes.size(); j++) {
            auto lys = get_lys(st);
            vector<double> sc(valid_Z.size());
            run_par((int)valid_Z.size(), [&](int k) {
                State s = st; s.Z[j] = valid_Z[k];
                auto l = CACHE.get_ly(s.codes[j], s.Z[j], A0_of(s.m, j, s.Z[j]), s.m, false);
                vector<const float*> L; for (auto& p : lys) L.push_back(p->data()); L[j] = l->data();
                sc[k] = eval_ly(L, s.m);
            });
            int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[b] < cur - 0.003) {
                State s = st; s.Z[j] = valid_Z[b];
                CACHE.get_ly(s.codes[j], s.Z[j], A0_of(s.m, j, s.Z[j]), s.m);
                char t[32]; snprintf(t, 32, "Z%d=%d", j, s.Z[j]); accept(s, sc[b], t);
            }
        }
    };

    auto tune_params = [&]() {
        if (!getenv("PARAMS")) return;
        for (int pass = 0; pass < 3; pass++) {
            vector<State> cs;
            if (!getenv("FIXW")) for (double dw : {-20, -10, -5, -2, -1, 1, 2, 5, 10, 20}) {
                State s = st; s.m.w0d += dw; if (s.m.w0d >= 100 && s.m.w0d <= 999) cs.push_back(s);
            }
            if (!getenv("FIXLR")) for (double dl : {-1, 1}) {
                State s = st; s.m.lrc += dl; if (s.m.lrc >= 1 && s.m.lrc <= 9) cs.push_back(s);
            }
            vector<double> sc(cs.size());
            run_par((int)cs.size(), [&](int k) { sc[k] = eval_state(cs[k], false); });
            int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (!cs.empty() && sc[b] < cur - 0.003) {
                char t[64]; snprintf(t, 64, "P w0d=%g lr=%g", cs[b].m.w0d, cs[b].m.lrc);
                accept(cs[b], sc[b], t);
            } else break;
        }
    };

    auto order = [&](int steps) {
        for (int step = 0; step < steps; step++) {
            int n = (int)st.codes.size();
            struct Om { int type, a, b; }; // 0=swap, 1=move a->b
            vector<Om> ops;
            for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) ops.push_back({0, a, b});
            for (int a = 0; a < n; a++) for (int b = 0; b < n; b++) if (abs(a - b) > 1) ops.push_back({1, a, b});
            auto lys = get_lys(st);
            vector<double> sc(ops.size());
            run_par((int)ops.size(), [&](int k) {
                vector<const float*> L; for (auto& p : lys) L.push_back(p->data());
                auto op = ops[k];
                if (op.type == 0) swap(L[op.a], L[op.b]);
                else { const float* x = L[op.a]; L.erase(L.begin() + op.a); L.insert(L.begin() + op.b, x); }
                sc[k] = eval_ly(L, st.m);
            });
            int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[b] < cur - 0.005) {
                State s = st; auto op = ops[b];
                if (op.type == 0) { swap(s.codes[op.a], s.codes[op.b]); swap(s.Z[op.a], s.Z[op.b]); }
                else {
                    int cc = s.codes[op.a], zz = s.Z[op.a];
                    s.codes.erase(s.codes.begin() + op.a); s.Z.erase(s.Z.begin() + op.a);
                    s.codes.insert(s.codes.begin() + op.b, cc); s.Z.insert(s.Z.begin() + op.b, zz);
                }
                accept(s, sc[b], op.type == 0 ? "ORD_SW" : "ORD_MV");
            } else break;
        }
    };

    auto drop = [&]() {
        for (;;) {
            int n = (int)st.codes.size();
            vector<double> sc(n);
            run_par(n, [&](int j) {
                State s = st; s.codes.erase(s.codes.begin() + j); s.Z.erase(s.Z.begin() + j);
                sc[j] = eval_state(s, false) + s.tp();
            });
            int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[b] < obj - 0.01) {
                State s = st; s.codes.erase(s.codes.begin() + b); s.Z.erase(s.Z.begin() + b);
                accept(s, sc[b] - s.tp(), "DROP");
            } else break;
        }
    };

    auto mutate1 = [&]() {
        for (int pass = 0; pass < 4; pass++) {
            int n = (int)st.codes.size();
            unordered_set<int> used(st.codes.begin(), st.codes.end());
            vector<pair<int, int>> jobs;
            for (int j = 0; j < n; j++) for (int pos = 0; pos < NPOS; pos++) {
                int od = (st.codes[j] / POW3[pos]) % 3;
                for (int nd = 0; nd < 3; nd++) {
                    if (nd == od) continue;
                    int nc = st.codes[j] + (nd - od) * POW3[pos];
                    if (valid_code2(nc) && !used.count(nc)) jobs.push_back({j, nc});
                }
            }
            auto lys = get_lys(st);
            struct R { double o; int z; };
            vector<R> res(jobs.size());
            run_par((int)jobs.size(), [&](int k) {
                int j = jobs[k].first, nc = jobs[k].second;
                vector<const float*> L; for (auto& p : lys) L.push_back(p->data());
                State s = st; s.codes[j] = nc;
                R best{1e18, 0};
                for (int z : {st.Z[j], 20, 40, 60, 75, 95}) {
                    s.Z[j] = z;
                    auto l = CACHE.get_ly(nc, z, A0_of(s.m, j, z), s.m, false); L[j] = l->data();
                    double o = eval_ly(L, s.m) + s.tp();
                    if (o < best.o) best = {o, z};
                }
                res[k] = best;
            });
            int b = 0; for (int k = 1; k < (int)res.size(); k++) if (res[k].o < res[b].o) b = k;
            if (res[b].o < obj - 0.015) {
                State s = st; s.codes[jobs[b].first] = jobs[b].second; s.Z[jobs[b].first] = res[b].z;
                char t[64]; snprintf(t, 64, "MUT1 j=%d %d->%d", jobs[b].first, st.codes[jobs[b].first], jobs[b].second);
                accept(s, res[b].o - s.tp(), t);
            } else break;
        }
    };

    auto mutate2 = [&]() {
        // Exhaustive 2-digit mutations on all contexts!
        for (int pass = 0; pass < 2; pass++) {
            int n = (int)st.codes.size();
            unordered_set<int> used(st.codes.begin(), st.codes.end());
            vector<pair<int, int>> jobs;
            for (int j = 0; j < n; j++) {
                int c0 = st.codes[j];
                for (int p1 = 0; p1 < NPOS; p1++) {
                    int od1 = (c0 / POW3[p1]) % 3;
                    for (int p2 = p1 + 1; p2 < NPOS; p2++) {
                        int od2 = (c0 / POW3[p2]) % 3;
                        for (int nd1 = 0; nd1 < 3; nd1++) if (nd1 != od1)
                            for (int nd2 = 0; nd2 < 3; nd2++) if (nd2 != od2) {
                                int nc = c0 + (nd1 - od1) * POW3[p1] + (nd2 - od2) * POW3[p2];
                                if (valid_code2(nc) && !used.count(nc)) jobs.push_back({j, nc});
                            }
                    }
                }
            }
            auto lys = get_lys(st);
            vector<double> sc(jobs.size());
            run_par((int)jobs.size(), [&](int k) {
                int j = jobs[k].first, nc = jobs[k].second;
                State s = st; s.codes[j] = nc;
                auto C = build_cnt(nc);
                int z = s.Z[j]; double I = I_of(s.m, z), a1 = A1_of(s.m, z), a0 = A0_of(s.m, j, z);
                vector<float> v(N_DEC);
                for (int i = 0; i < N_DEC; i++) v[i] = (float)(log(C->n0[i] * I + a0) - log(C->n1[i] + a1));
                vector<const float*> L; for (auto& p : lys) L.push_back(p->data()); L[j] = v.data();
                sc[k] = eval_ly(L, s.m) + s.tp();
            });
            vector<int> idx(jobs.size()); for (size_t i = 0; i < idx.size(); i++) idx[i] = (int)i;
            sort(idx.begin(), idx.end(), [&](int a, int b) { return sc[a] < sc[b]; });
            // Re-evaluate top 40 with 6 Z presets
            int nt = min(40, (int)idx.size());
            struct R { double o; int j, nc, z; };
            vector<R> top(nt);
            run_par(nt, [&](int ti) {
                int j = jobs[idx[ti]].first, nc = jobs[idx[ti]].second;
                State s = st; s.codes[j] = nc;
                R best{1e18, j, nc, s.Z[j]};
                vector<const float*> L; for (auto& p : lys) L.push_back(p->data());
                for (int z : {st.Z[j], 20, 40, 60, 75, 95}) {
                    s.Z[j] = z;
                    auto l = CACHE.get_ly(nc, z, A0_of(s.m, j, z), s.m, false); L[j] = l->data();
                    double o = eval_ly(L, s.m) + s.tp();
                    if (o < best.o) best = {o, j, nc, z};
                }
                top[ti] = best;
            });
            int b = 0; for (int ti = 1; ti < nt; ti++) if (top[ti].o < top[b].o) b = ti;
            if (top[b].o < obj - 0.015) {
                State s = st; s.codes[top[b].j] = top[b].nc; s.Z[top[b].j] = top[b].z;
                char t[64]; snprintf(t, 64, "MUT2 j=%d %d->%d", top[b].j, st.codes[top[b].j], top[b].nc);
                accept(s, top[b].o - s.tp(), t);
            } else break;
        }
    };

    vector<int> pool;
    auto add_scan = [&]() {
        if (getenv("NOADD")) return;
        unordered_set<int> used(st.codes.begin(), st.codes.end());
        vector<int> cands; for (int c : all_codes) if (!used.count(c)) cands.push_back(c);
        auto lys = get_lys(st);
        int n = (int)st.codes.size();
        // Multi-regime scan: (pos=n, z=72), (pos=2, z=20), (pos=n/2, z=50)
        vector<double> sc1(cands.size()), sc2(cands.size());
        run_par((int)cands.size(), [&](int k) {
            auto C = build_cnt(cands[k]);
            MP m = st.m; int add_tp = 1 + utf8_len(cands[k]);
            // Regime 1: pos=n, z=72
            {
                int z = 72; double I = I_of(m, z), a1 = A1_of(m, z), a0 = A0_of(m, n, z);
                vector<float> v(N_DEC);
                for (int i = 0; i < N_DEC; i++) v[i] = (float)(log(C->n0[i] * I + a0) - log(C->n1[i] + a1));
                vector<const float*> L; for (auto& p : lys) L.push_back(p->data()); L.push_back(v.data());
                sc1[k] = eval_ly(L, m) + st.tp() + add_tp;
            }
            // Regime 2: pos=2, z=20
            {
                int z = 20; double I = I_of(m, z), a1 = A1_of(m, z), a0 = A0_of(m, 2, z);
                vector<float> v(N_DEC);
                for (int i = 0; i < N_DEC; i++) v[i] = (float)(log(C->n0[i] * I + a0) - log(C->n1[i] + a1));
                vector<const float*> L; for (auto& p : lys) L.push_back(p->data()); L.insert(L.begin() + 2, v.data());
                sc2[k] = eval_ly(L, m) + st.tp() + add_tp;
            }
        });
        vector<int> idx1(cands.size()), idx2(cands.size());
        for (size_t i = 0; i < cands.size(); i++) idx1[i] = idx2[i] = (int)i;
        sort(idx1.begin(), idx1.end(), [&](int a, int b) { return sc1[a] < sc1[b]; });
        sort(idx2.begin(), idx2.end(), [&](int a, int b) { return sc2[a] < sc2[b]; });
        unordered_set<int> pset; pool.clear();
        for (int i = 0; i < 120 && i < (int)idx1.size(); i++) {
            if (pset.insert(cands[idx1[i]]).second) pool.push_back(cands[idx1[i]]);
            if (pset.insert(cands[idx2[i]]).second) pool.push_back(cands[idx2[i]]);
        }
        printf("  [SCAN] best R1=%d (%.4f) R2=%d (%.4f) cur=%.4f\n",
               cands[idx1[0]], sc1[idx1[0]], cands[idx2[0]], sc2[idx2[0]], obj);
        fflush(stdout);

        // Try adds of top 40 at several positions/z
        for (int as = 0; as < 2 && (int)st.codes.size() < maxn; as++) {
            vector<tuple<int, int, int>> jobs; int nn = (int)st.codes.size();
            int cnt = 0; unordered_set<int> u2(st.codes.begin(), st.codes.end());
            for (int c : pool) {
                if (u2.count(c)) continue; if (++cnt > 40) break;
                for (int pos : {0, 3, nn / 3, 2 * nn / 3, nn})
                    for (int z : {12, 24, 42, 60, 75, 95}) jobs.push_back({c, pos, z});
            }
            vector<double> r(jobs.size());
            run_par((int)jobs.size(), [&](int k) {
                auto [c, pos, z] = jobs[k]; State s = st;
                s.codes.insert(s.codes.begin() + pos, c); s.Z.insert(s.Z.begin() + pos, z);
                r[k] = eval_state(s, false) + s.tp();
            });
            int b = (int)(min_element(r.begin(), r.end()) - r.begin());
            if (r[b] < obj - 0.015) {
                auto [c, pos, z] = jobs[b]; State s = st;
                s.codes.insert(s.codes.begin() + pos, c); s.Z.insert(s.Z.begin() + pos, z);
                char t[64]; snprintf(t, 64, "ADD %d pos %d z %d", c, pos, z); accept(s, r[b] - s.tp(), t);
            } else break;
        }
        // 1-for-1 swaps with top 35
        for (int sp = 0; sp < 2; sp++) {
            vector<pair<int, int>> jobs; int nn = (int)st.codes.size();
            unordered_set<int> u2(st.codes.begin(), st.codes.end()); int cnt = 0;
            for (int c : pool) { if (u2.count(c)) continue; if (++cnt > 35) break; for (int j = 0; j < nn; j++) jobs.push_back({c, j}); }
            vector<pair<double, int>> r(jobs.size());
            auto lys2 = get_lys(st);
            run_par((int)jobs.size(), [&](int k) {
                auto [c, j] = jobs[k]; State s = st; s.codes[j] = c;
                vector<const float*> L; for (auto& p : lys2) L.push_back(p->data());
                pair<double, int> best{1e18, 0};
                for (int z : {st.Z[j], 20, 45, 68, 90}) {
                    s.Z[j] = z; auto l = CACHE.get_ly(c, z, A0_of(s.m, j, z), s.m, false); L[j] = l->data();
                    double o = eval_ly(L, s.m) + s.tp(); if (o < best.first) best = {o, z};
                }
                r[k] = best;
            });
            int b = 0; for (int k = 1; k < (int)r.size(); k++) if (r[k].first < r[b].first) b = k;
            if (r[b].first < obj - 0.015) {
                auto [c, j] = jobs[b]; State s = st; s.codes[j] = c; s.Z[j] = r[b].second;
                char t[64]; snprintf(t, 64, "SWAP j=%d -> %d", j, c); accept(s, r[b].first - s.tp(), t);
            } else break;
        }
    };

    for (int rd = 1; rd <= rounds; rd++) {
        double o0 = obj;
        printf("=== ROUND %d obj %.4f ===\n", rd, obj); fflush(stdout);
        tune_z(); tune_params(); order(15); drop(); mutate1(); mutate2(); add_scan(); tune_z(); order(15);
        if (o0 - obj < 0.03) break;
    }

    if (sa > 0) {
        mt19937 rng(getenv("SEED") ? atoi(getenv("SEED")) : 42);
        double T0 = getenv("T0") ? atof(getenv("T0")) : 0.25;
        State cs = st; double co = obj; State bs = st; double bo = obj;
        if (pool.empty()) pool = all_codes;
        for (int it = 0; it < sa; it++) {
            double temp = T0 * pow(0.05, (double)it / max(1, sa - 1));
            int NC = 2 * NTH;
            vector<State> cands(NC, cs);
            for (auto& s : cands) {
                int nm = 1 + (rng() % 3 == 0);
                for (int mm = 0; mm < nm; mm++) {
                    int mv = rng() % 100, n = (int)s.codes.size();
                    unordered_set<int> used(s.codes.begin(), s.codes.end());
                    if (mv < 22) { // 1-digit mutation
                        int j = rng() % n, pos = rng() % 9; int od = (s.codes[j] / POW3[pos]) % 3, nd = rng() % 3;
                        int nc = s.codes[j] + (nd - od) * POW3[pos];
                        if (nd != od && valid_code2(nc) && !used.count(nc)) s.codes[j] = nc;
                    } else if (mv < 32) { // 2-digit mutation
                        int j = rng() % n, p1 = rng() % 9, p2 = rng() % 9;
                        if (p1 != p2) {
                            int od1 = (s.codes[j] / POW3[p1]) % 3, nd1 = rng() % 3;
                            int od2 = (s.codes[j] / POW3[p2]) % 3, nd2 = rng() % 3;
                            int nc = s.codes[j] + (nd1 - od1) * POW3[p1] + (nd2 - od2) * POW3[p2];
                            if (nd1 != od1 && nd2 != od2 && valid_code2(nc) && !used.count(nc)) s.codes[j] = nc;
                        }
                    } else if (mv < 54) { // Z step
                        int j = rng() % n; int nz = s.Z[j] + (int)(rng() % 17) - 8;
                        if (nz >= 0 && nz < 128 && !bad_char(nz)) s.Z[j] = nz;
                    } else if (mv < 68) { // order swap
                        int a = rng() % n, b = rng() % n; swap(s.codes[a], s.codes[b]); swap(s.Z[a], s.Z[b]);
                    } else if (mv < 78) { // order move
                        int a = rng() % n, b = rng() % n;
                        if (a != b) {
                            int cc = s.codes[a], zz = s.Z[a];
                            s.codes.erase(s.codes.begin() + a); s.Z.erase(s.Z.begin() + a);
                            s.codes.insert(s.codes.begin() + b, cc); s.Z.insert(s.Z.begin() + b, zz);
                        }
                    } else if (mv < 88) { // replace from pool
                        int j = rng() % n, nc = pool[rng() % pool.size()];
                        if (!used.count(nc)) { s.codes[j] = nc; s.Z[j] = valid_Z[rng() % valid_Z.size()]; }
                    } else if (mv < 96) { // add/drop
                        if ((rng() & 1) && n > 18) { int j = rng() % n; s.codes.erase(s.codes.begin() + j); s.Z.erase(s.Z.begin() + j); }
                        else if (n < maxn) { int nc = pool[rng() % pool.size()]; if (!used.count(nc)) { int p = rng() % (n + 1); s.codes.insert(s.codes.begin() + p, nc); s.Z.insert(s.Z.begin() + p, valid_Z[rng() % valid_Z.size()]); } }
                    } else if (getenv("PARAMS")) {
                        if (!getenv("FIXW")) s.m.w0d = max(120.0, min(400.0, s.m.w0d + ((int)(rng() % 7) - 3) * 3));
                    }
                }
            }
            vector<double> os(NC);
            run_par(NC, [&](int k) { os[k] = eval_state(cands[k], true) + cands[k].tp(); });
            int b = (int)(min_element(os.begin(), os.end()) - os.begin());
            if (os[b] < co || uniform_real_distribution<double>(0, 1)(rng) < exp((co - os[b]) / temp)) {
                cs = cands[b]; co = os[b];
                if (co < bo - 0.003) {
                    bs = cs; bo = co;
                    printf("  [SA %d T=%.3f] best %.4f (data %.4f tp %d n %zu) %.0fs\n",
                           it, temp, bo, bo - bs.tp(), bs.tp(), bs.codes.size(), now_s() - t_start);
                    fflush(stdout);
                    st = bs; obj = bo; cur = bo - bs.tp(); save_state(out, st, cur);
                }
            }
            if ((it + 1) % 250 == 0) { printf("  [SA %d] cur %.4f best %.4f %.0fs\n", it + 1, co, bo, now_s() - t_start); fflush(stdout); }
        }
        st = bs; obj = bo; cur = bo - bs.tp();
        tune_z(); order(15);
    }
    printf("FINAL obj %.4f data %.4f tp %d n %zu K=%g w0d=%g lr=%g\n", obj, cur, st.tp(), st.codes.size(), st.m.K, st.m.w0d, st.m.lrc);
}
