// Joint search WITH causal Q conditioning (t *= (1.01 - Q[ci+1])^alpha when k==0, pre_k=1)
// usage: js_q in.json out.json [alpha=0.7] [rounds=2]
#include "../m/core.h"

struct NodeInfo { int depth; uint8_t pre_ex[26][10], pre_vc[26][10]; };
static vector<NodeInfo> NODES;
static vector<int> DEC_NODE;
static double Q_ALPHA = 0.7, Q_OFFSET = 1.01;

static void build_nodes_q(const string& Y) {
    Ycur = Y;
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y[i]] = i;
    D.clear(); D.reserve(310000); NODES.clear(); NODES.reserve(13000); DEC_NODE.clear(); DEC_NODE.reserve(310000);
    function<void(string)> rec = [&](string s) {
        int nid = (int)NODES.size(); NODES.emplace_back();
        int d = (int)s.size(); NODES[nid].depth = d;
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci]; string sc = s + c;
            auto& ex = NODES[nid].pre_ex[ci]; auto& vc = NODES[nid].pre_vc[ci];
            ex[0] = ci; vc[0] = cls(ci);
            for (int p = 0; p < 4; p++) {
                int sp = p - (4 - d);
                if (sp < 0) { ex[1+p] = 26; vc[1+p] = cls(-1); }
                else { int ch = yidx[(unsigned char)s[sp]]; ex[1+p] = ch; vc[1+p] = cls(ch); }
            }
            ex[5] = 26; vc[5] = cls(-1);
            ex[6] = d == 4 ? 4 + ci : d; vc[6] = d == 4 ? cls(ci) : cls(-1);
            ex[7] = 1; vc[7] = 1; // pre_k = 1!
            int dbl = 0; for (int u = 0; u + 1 < (int)sc.size(); u++) if (sc[u] == sc[u+1]) dbl = 1;
            ex[8] = dbl; vc[8] = 1; ex[9] = 0; vc[9] = 1;
        }
        int k = 0, q = -1;
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci]; string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            Dec dec; dec.depth = d; dec.k0 = (k == 0); dec.ci = ci; dec.b = b; dec.sk = d * 2 + dec.k0; dec.sk2 = 0;
            dec.ex[0] = ci; dec.vc[0] = cls(ci);
            for (int p = 0; p < 4; p++) {
                int sp = p - (4 - d);
                if (sp < 0) { dec.ex[1+p] = 26; dec.vc[1+p] = cls(-1); }
                else { int ch = yidx[(unsigned char)s[sp]]; dec.ex[1+p] = ch; dec.vc[1+p] = cls(ch); }
            }
            dec.ex[5] = q < 0 ? 26 : yidx[q]; dec.vc[5] = q < 0 ? cls(-1) : cls(yidx[q]);
            dec.ex[6] = d == 4 ? 4 + ci : d; dec.vc[6] = d == 4 ? cls(ci) : cls(-1);
            dec.ex[7] = k; dec.vc[7] = 1;
            int dbl = 0; for (int u = 0; u + 1 < (int)sc.size(); u++) if (sc[u] == sc[u+1]) dbl = 1;
            dec.ex[8] = dbl; dec.vc[8] = 1; dec.ex[9] = 0; dec.vc[9] = 1;
            D.push_back(dec); DEC_NODE.push_back(nid);
            if (b) { if (d < 4) rec(sc); k++; q = c; }
        }
    };
    rec(""); N_DEC = (int)D.size();
}

struct QCnt { vector<uint32_t> n0, n1, pn0, pn1; };
struct QCol { vector<float> ly, ly_pre; };

static mutex qmtx;
static unordered_map<int, shared_ptr<QCnt>> qcnt_cache;
static shared_ptr<QCnt> get_qcnt(int code) {
    { lock_guard<mutex> g(qmtx); auto it = qcnt_cache.find(code); if (it != qcnt_cache.end()) return it->second; }
    int dig[10], tmp = code; for (int i = 0; i < 10; i++) { dig[i] = tmp % 3; tmp /= 3; }
    auto C = make_shared<QCnt>();
    C->n0.resize(N_DEC); C->n1.resize(N_DEC);
    C->pn0.resize(NODES.size() * 26); C->pn1.resize(NODES.size() * 26);
    uint32_t cap = 1 << 16, mask = cap - 1; int sz = 0, shift = 64 - 16;
    vector<uint64_t> keys(cap, UINT64_MAX); vector<uint32_t> c0(cap), c1(cap);
    auto key_of = [&](const uint8_t ex[10], const uint8_t vc[10]) -> uint64_t {
        uint64_t k = 0; for (int j = 0; j < 10; j++) { uint64_t v = dig[j] == 1 ? ex[j] : (dig[j] == 2 ? vc[j] : 0); k = (k << 5) | v; } return k;
    };
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i];
        if (d.ci == 0) {
            int nid = DEC_NODE[i]; const auto& nd = NODES[nid];
            for (int ci = 0; ci < 26; ci++) {
                uint64_t k = key_of(nd.pre_ex[ci], nd.pre_vc[ci]);
                uint32_t p = (uint32_t)((k * 11400714819323198485ULL) >> shift);
                while (keys[p] != UINT64_MAX && keys[p] != k) p = (p + 1) & mask;
                C->pn0[nid * 26 + ci] = keys[p] == UINT64_MAX ? 0 : c0[p];
                C->pn1[nid * 26 + ci] = keys[p] == UINT64_MAX ? 0 : c1[p];
            }
        }
        uint64_t k = key_of(d.ex, d.vc);
        if (sz * 2 >= (int)cap) {
            uint32_t nc = cap * 2, nm = nc - 1; int nsh = shift - 1;
            vector<uint64_t> nk(nc, UINT64_MAX); vector<uint32_t> n0(nc), n1(nc);
            for (uint32_t a = 0; a < cap; a++) if (keys[a] != UINT64_MAX) {
                uint32_t p = (uint32_t)((keys[a] * 11400714819323198485ULL) >> nsh);
                while (nk[p] != UINT64_MAX) p = (p + 1) & nm;
                nk[p] = keys[a]; n0[p] = c0[a]; n1[p] = c1[a];
            }
            keys.swap(nk); c0.swap(n0); c1.swap(n1); cap = nc; mask = nm; shift = nsh;
        }
        uint32_t p = (uint32_t)((k * 11400714819323198485ULL) >> shift);
        while (keys[p] != UINT64_MAX && keys[p] != k) p = (p + 1) & mask;
        if (keys[p] == UINT64_MAX) { keys[p] = k; c0[p] = c1[p] = 0; sz++; }
        C->n0[i] = c0[p]; C->n1[i] = c1[p];
        if (d.b) c1[p]++; else c0[p]++;
    }
    lock_guard<mutex> g(qmtx);
    if (qcnt_cache.size() > 120) qcnt_cache.clear();
    qcnt_cache[code] = C;
    return C;
}

static QCol make_qcol(const QCnt& C, int z, double a0, const MP& m) {
    double I = I_of(m, z), a1 = A1_of(m, z);
    QCol out; out.ly.resize(N_DEC); out.ly_pre.resize(NODES.size() * 26);
    static thread_local vector<double> l0, l1; l0.assign(4096, -1e300); l1.assign(4096, -1e300);
    auto fl = [&](uint32_t a, uint32_t b) -> float {
        double x = a < 4096 ? (l0[a] == -1e300 ? (l0[a] = log(a * I + a0)) : l0[a]) : log(a * I + a0);
        double y = b < 4096 ? (l1[b] == -1e300 ? (l1[b] = log(b + a1)) : l1[b]) : log(b + a1);
        return (float)(x - y);
    };
    for (int i = 0; i < N_DEC; i++) out.ly[i] = fl(C.n0[i], C.n1[i]);
    for (size_t i = 0; i < C.pn0.size(); i++) out.ly_pre[i] = fl(C.pn0[i], C.pn1[i]);
    return out;
}

static double eval_q(const vector<const QCol*>& cols, const MP& m) {
    int n = (int)cols.size();
    double W[10][64];
    for (int s = 0; s < 10; s++) for (int j = 0; j < n; j++) W[s][j] = j / m.w0d;
    const double e = m.eps, e2 = e*e/2, e3 = e*e*e/6, e4 = e2*e2/6, e5 = e4*e/5;
    double nats = 0, ly[64];
    static thread_local vector<array<double, 27>> Qarr;
    if (Qarr.size() != NODES.size()) Qarr.resize(NODES.size());
    for (int i = 0; i < N_DEC; i++) {
        const Dec& d = D[i]; int nid = DEC_NODE[i];
        if (d.ci == 0) {
            double* qw = W[d.depth * 2 + 0];
            double pm[26];
            for (int ci = 0; ci < 26; ci++) {
                double lt = 0; int off = nid * 26 + ci;
                for (int j = 0; j < n; j++) lt += qw[j] * cols[j]->ly_pre[off];
                pm[ci] = 1.0 / (1.0 + exp(lt));
            }
            auto& Q = Qarr[nid]; Q[26] = 1.0;
            for (int ci = 25; ci >= 0; ci--) Q[ci] = Q[ci + 1] * (1.0 - pm[ci]);
        }
        double* w = W[d.sk]; double lt = 0;
        for (int j = 0; j < n; j++) { ly[j] = cols[j]->ly[i]; lt += w[j] * ly[j]; }
        if (d.k0) lt += Q_ALPHA * log(Q_OFFSET - Qarr[nid][d.ci + 1]);
        double p = 1.0 / (1.0 + exp(lt));
        nats -= d.b ? log(p) : log1p(-p);
        double er = d.b ? 1 - p : -p;
        for (int j = 0; j < n; j++) { double x = ly[j]; w[j] -= er * x * (e + x * (e2 + x * (e3 + x * (e4 + x * e5)))) / (m.lrc + j); }
    }
    return nats * INV_LN2 * INV_LOG2_144;
}

static vector<QCol> get_qcols(const State& s) {
    vector<QCol> out(s.codes.size());
    run_par((int)s.codes.size(), [&](int j) {
        auto C = get_qcnt(s.codes[j]);
        out[j] = make_qcol(*C, s.Z[j], A0_of(s.m, j, s.Z[j]), s.m);
    });
    return out;
}
static double eval_state_q(const State& s) {
    auto cols = get_qcols(s);
    vector<const QCol*> p; for (auto& c : cols) p.push_back(&c);
    return eval_q(p, s.m);
}

int main(int argc, char** argv) {
    NTH = 8; load_words();
    string in = argv[1], outp = argv[2];
    if (argc > 3) Q_ALPHA = atof(argv[3]);
    if (argc > 4) Q_OFFSET = atof(argv[4]);
    string Y; State st = load_state(in, Y);
    build_nodes_q(Y);
    double cur = eval_state_q(st), obj = cur + st.tp();
    printf("START Q(a=%.2f off=%.2f) data=%.4f tp=%d obj=%.4f\n", Q_ALPHA, Q_OFFSET, cur, st.tp(), obj); fflush(stdout);
    vector<int> vz; for (int z = 0; z < 128; z++) if (!bad_char(z)) vz.push_back(z);
    auto accept = [&](const State& s, double d, const char* tag) {
        double o = d + s.tp();
        printf("  [%s] obj %.4f -> %.4f (data %.4f tp %d n %zu)\n", tag, obj, o, d, s.tp(), s.codes.size()); fflush(stdout);
        st = s; cur = d; obj = o; save_state(outp, st, cur);
    };

    for (int rd = 1; rd <= 2; rd++) {
        printf("=== ROUND %d ===\n", rd); fflush(stdout);
        // 1. Z tune
        for (int j = 0; j < (int)st.codes.size(); j++) {
            auto cols = get_qcols(st);
            auto C = get_qcnt(st.codes[j]);
            vector<double> sc(vz.size());
            run_par((int)vz.size(), [&](int k) {
                QCol qc = make_qcol(*C, vz[k], A0_of(st.m, j, vz[k]), st.m);
                vector<const QCol*> p; for (auto& c : cols) p.push_back(&c); p[j] = &qc;
                sc[k] = eval_q(p, st.m);
            });
            int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[b] < cur - 0.01) { State s = st; s.Z[j] = vz[b]; char t[32]; snprintf(t, 32, "Z%d=%d", j, vz[b]); accept(s, sc[b], t); }
        }
        // 2. params (w0d, lrc)
        {
            auto cols = get_qcols(st); vector<const QCol*> p; for (auto& c : cols) p.push_back(&c);
            vector<pair<double,double>> ps;
            for (double lr : {2.0, 3.0, 4.0, 5.0}) for (double w0d : {180.0, 210.0, 240.0, 270.0, 300.0}) ps.push_back({lr, w0d});
            vector<double> sc(ps.size());
            run_par((int)ps.size(), [&](int k) { MP m = st.m; m.lrc = ps[k].first; m.w0d = ps[k].second; sc[k] = eval_q(p, m); });
            int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[b] < cur - 0.01) { State s = st; s.m.lrc = ps[b].first; s.m.w0d = ps[b].second; char t[48]; snprintf(t, 48, "P lr=%g w0d=%g", s.m.lrc, s.m.w0d); accept(s, sc[b], t); }
        }
        // 3. order
        for (int step = 0; step < 10; step++) {
            int n = (int)st.codes.size();
            vector<pair<int,int>> pr; for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) pr.push_back({a, b});
            auto cols = get_qcols(st);
            vector<double> sc(pr.size());
            run_par((int)pr.size(), [&](int k) {
                vector<const QCol*> p; for (auto& c : cols) p.push_back(&c);
                swap(p[pr[k].first], p[pr[k].second]);
                sc[k] = eval_q(p, st.m);
            });
            int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[b] < cur - 0.02) { State s = st; swap(s.codes[pr[b].first], s.codes[pr[b].second]); swap(s.Z[pr[b].first], s.Z[pr[b].second]); accept(s, sc[b], "ORD"); }
            else break;
        }
        // 4. drop
        for (;;) {
            int n = (int)st.codes.size(); auto cols = get_qcols(st); vector<double> sc(n);
            run_par(n, [&](int j) {
                vector<const QCol*> p; for (int i = 0; i < n; i++) if (i != j) p.push_back(&cols[i]);
                sc[j] = eval_q(p, st.m) + st.tp() - 1 - utf8_len(st.codes[j]);
            });
            int b = (int)(min_element(sc.begin(), sc.end()) - sc.begin());
            if (sc[b] < obj - 0.02) { State s = st; s.codes.erase(s.codes.begin()+b); s.Z.erase(s.Z.begin()+b); accept(s, sc[b] - s.tp(), "DROP"); }
            else break;
        }
        // 5. mutate (1-digit)
        for (int pass = 0; pass < 3; pass++) {
            int n = (int)st.codes.size(); unordered_set<int> used(st.codes.begin(), st.codes.end());
            vector<pair<int,int>> jobs;
            for (int j = 0; j < n; j++) for (int pos = 0; pos < 9; pos++) {
                int od = (st.codes[j] / POW3[pos]) % 3;
                for (int nd = 0; nd < 3; nd++) { if (nd == od) continue; int nc = st.codes[j] + (nd - od) * POW3[pos]; if (valid_code(nc) && !used.count(nc)) jobs.push_back({j, nc}); }
            }
            auto cols = get_qcols(st);
            struct R { double o; int z; }; vector<R> res(jobs.size());
            run_par((int)jobs.size(), [&](int k) {
                int j = jobs[k].first, nc = jobs[k].second;
                auto C = get_qcnt(nc);
                R best{1e18, 0};
                int dtp = utf8_len(nc) - utf8_len(st.codes[j]);
                for (int z : {st.Z[j], 45, 65, 85}) {
                    QCol qc = make_qcol(*C, z, A0_of(st.m, j, z), st.m);
                    vector<const QCol*> p; for (auto& c : cols) p.push_back(&c); p[j] = &qc;
                    double o = eval_q(p, st.m) + st.tp() + dtp;
                    if (o < best.o) best = {o, z};
                }
                res[k] = best;
            });
            int b = 0; for (int k = 1; k < (int)res.size(); k++) if (res[k].o < res[b].o) b = k;
            if (res[b].o < obj - 0.03) { State s = st; s.codes[jobs[b].first] = jobs[b].second; s.Z[jobs[b].first] = res[b].z; char t[48]; snprintf(t, 48, "MUT j=%d->%d", jobs[b].first, jobs[b].second); accept(s, res[b].o - s.tp(), t); }
            else break;
        }
    }
    printf("FINAL Q obj=%.4f (delta=%+.2f vs 9370.8934)\n", obj, obj - 9370.8934);
}
