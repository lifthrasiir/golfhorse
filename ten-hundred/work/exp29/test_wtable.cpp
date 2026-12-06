#include "../opt27/common.h"
#include "../opt28/fit2.h"
#include <iomanip>

static const string ORD = "oeiauyrlhntspgwcmdkfbvzxqj";
static const int ORDS[4] = {3, 1, 2, 5};

struct KeyInfo {
    int ty; // 0=E, 1=M, 2=L
    int oi; // 0..3 (for ORDS[oi]: 3,1,2,5)
    int st; // 0=s, 1=u (v<$)
    int nv; // 0=long, 1=short (!v[j])
};

int main() {
    load_words();
    auto decs = gen(ORD, [](int l){ return l < 7 ? '1' : '0'; }, "2");

    // Build dataset with 48 possible keys: id = ((ty*4 + oi)*2 + st)*2 + nv
    unordered_map<string, pair<double,double>> cnt;
    DS ds;
    ds.nk = 48;
    vector<int> used(48, 0);
    for (const auto& d : decs) {
        int ty = (d.D == 0) ? 0 : (d.D < 0 ? 1 : 2);
        string Ds = to_string(d.D);
        map<int, double> acc;
        vector<pair<double,double>*> up;
        for (int oi = 0; oi < 4; oi++) {
            int j = ORDS[oi];
            for (int st = 0; st < 2; st++) {
                const string& v = st ? d.u : d.s;
                string ck = Ds + sl(v, j) + to_string(j);
                auto it = cnt.find(ck);
                if (it == cnt.end()) it = cnt.emplace(ck, make_pair(3.0, 1.0)).first;
                up.push_back(&it->second);
                int nv = ((int)v.size() <= j) ? 1 : 0;
                int id = ((ty * 4 + oi) * 2 + st) * 2 + nv;
                used[id]++;
                acc[id] += log(it->second.first / it->second.second);
            }
        }
        for (auto* c : up) { if (d.b) c->second += 6.0; else c->first += 6.0; }
        ds.rows.push_back(vector<pair<int,double>>(acc.begin(), acc.end()));
        ds.bits.push_back(d.b);
        ds.bias.push_back(0);
    }

    auto w_full = fit2(ds);
    cout << fixed << setprecision(2);
    cout << "Full 45-weight continuous: " << loss(ds, w_full) << " B142\n";
    cout << "Full 45-weight q8 (.6-m/7): " << quant(ds, w_full, lev8()) << " B142 (+18.88 side = "
         << quant(ds, w_full, lev8()) + 18.88 << ")\n";

    // Helper: evaluate a linear mapping M: 48 -> K parameters (each original key maps to sum of 1 or 2 param indices with sign)
    // mapping[id] = vector of (param_idx, sign)
    auto eval_map = [&](const string& name, int K, const vector<vector<pair<int,double>>>& mapping,
                        double scale = 0.0, double offset = 0.0, int nlev = 0) {
        DS ds2;
        ds2.nk = K;
        ds2.bits = ds.bits;
        ds2.bias = ds.bias;
        ds2.rows.resize(ds.rows.size());
        for (size_t n = 0; n < ds.rows.size(); n++) {
            map<int, double> a;
            for (auto& kv : ds.rows[n]) {
                for (auto& p : mapping[kv.first]) a[p.first] += p.second * kv.second;
            }
            ds2.rows[n].assign(a.begin(), a.end());
        }
        auto w = fit2(ds2, 35);
        double c = loss(ds2, w);
        double q10 = 1e9;
        if (nlev > 0) {
            vector<double> L(nlev);
            for (int i = 0; i < nlev; i++) L[i] = offset + i * scale;
            q10 = quant(ds2, w, L);
        }
        cout << "  " << left << setw(46) << name << right
             << " K=" << setw(2) << K
             << " cont=" << setw(7) << c;
        if (nlev > 0) cout << " q" << nlev << "=" << setw(7) << q10;
        cout << "\n";
        return make_pair(c, q10);
    };

    cout << "\n--- 1. ADDITIVE DECOMPOSITIONS (A[i1] + B[i2], digits 0..9!) ---\n";
    // Note: if W = (d1 - d2) / 7  or (d1 + d2) / 9 - 0.8, each d in 0..9!
    // Wait: if we fit A[i1] - B[i2] with A,B in {0..9}/S, then W = (A - B)/S has 19 levels in [-9/S, +9/S]!
    auto test_add = [&](const string& name, int K1, int K2, function<pair<int,int>(int,int,int,int)> fn, bool sub = true) {
        vector<vector<pair<int,double>>> mp(48);
        for (int ty=0;ty<3;ty++) for (int oi=0;oi<4;oi++) for (int st=0;st<2;st++) for (int nv=0;nv<2;nv++) {
            int id = ((ty*4+oi)*2+st)*2+nv;
            auto [i1, i2] = fn(ty, oi, st, nv);
            mp[id].push_back({i1, 1.0});
            mp[id].push_back({K1 + i2, sub ? -1.0 : 1.0});
        }
        // Try scales S = 6, 7, 8, 9
        double best_q = 1e9; int best_s = 0;
        double cont_val = 0;
        {
            DS ds2; ds2.nk = K1+K2; ds2.bits = ds.bits; ds2.bias = ds.bias; ds2.rows.resize(ds.rows.size());
            for (size_t n = 0; n < ds.rows.size(); n++) {
                map<int,double> a;
                for (auto& kv : ds.rows[n]) for (auto& p : mp[kv.first]) a[p.first] += p.second * kv.second;
                ds2.rows[n].assign(a.begin(), a.end());
            }
            auto w = fit2(ds2, 35);
            cont_val = loss(ds2, w);
            for (int S : {6, 7, 8, 9, 10}) {
                vector<double> L(10);
                for (int i = 0; i < 10; i++) L[i] = i / (double)S;
                // shift w so both A and B sit in [0, 9/S]
                vector<double> w0 = w;
                double meanA = 0, meanB = 0;
                for (int i = 0; i < K1; i++) meanA += w0[i]; meanA /= K1;
                for (int i = 0; i < K2; i++) meanB += w0[K1+i]; meanB /= K2;
                double shift = 4.5 / S - 0.5 * (meanA + meanB);
                for (int i = 0; i < K1; i++) w0[i] += shift;
                for (int i = 0; i < K2; i++) w0[K1+i] += (sub ? shift : -shift);
                double q = quant(ds2, w0, L);
                if (q < best_q) { best_q = q; best_s = S; }
            }
        }
        cout << "  " << left << setw(46) << name << right
             << " L=" << setw(2) << (K1+K2)
             << " cont=" << setw(7) << cont_val
             << " q10(/" << best_s << ")=" << setw(7) << best_q
             << " [est_tot_code_delta=" << setw(5) << ((K1+K2) - 45) << "]\n";
    };

    // Various splits:
    test_add("A[ty,oi](12) - B[ty,st,nv](12)", 12, 12, [](int ty,int oi,int st,int nv){ return make_pair(ty*4+oi, (ty*2+st)*2+nv); });
    test_add("A[ty,oi](12) - B[oi,st,nv](16)", 12, 16, [](int ty,int oi,int st,int nv){ return make_pair(ty*4+oi, (oi*2+st)*2+nv); });
    test_add("A[ty,oi,st](24) - B[ty,oi,nv](24)", 24, 24, [](int ty,int oi,int st,int nv){ return make_pair((ty*4+oi)*2+st, (ty*4+oi)*2+nv); });
    test_add("A[ty,oi,st](24) - B[oi,st,nv](16)", 24, 16, [](int ty,int oi,int st,int nv){ return make_pair((ty*4+oi)*2+st, (oi*2+st)*2+nv); });
    test_add("A[ty,oi,st](24) - B[ty,st,nv](12)", 24, 12, [](int ty,int oi,int st,int nv){ return make_pair((ty*4+oi)*2+st, (ty*2+st)*2+nv); });
    test_add("A[ty,oi,nv](24) - B[ty,st,nv](12)", 24, 12, [](int ty,int oi,int st,int nv){ return make_pair((ty*4+oi)*2+nv, (ty*2+st)*2+nv); });
    test_add("A[ty,oi,st](24) - B[ty,nv](6)",     24, 6,  [](int ty,int oi,int st,int nv){ return make_pair((ty*4+oi)*2+st, ty*2+nv); });
    test_add("A[ty,oi,st](24) - B[oi,nv](8)",     24, 8,  [](int ty,int oi,int st,int nv){ return make_pair((ty*4+oi)*2+st, oi*2+nv); });
    test_add("A[oi,st,nv](16) - B[ty,st,nv](12)", 16, 12, [](int ty,int oi,int st,int nv){ return make_pair((oi*2+st)*2+nv, (ty*2+st)*2+nv); });
    test_add("A[ty,oi,st](24) - B[st,nv](4)",     24, 4,  [](int ty,int oi,int st,int nv){ return make_pair((ty*4+oi)*2+st, st*2+nv); });

    cout << "\n--- 2. SINGLE OVERLAPPING LINEAR-INDEX DIGIT TABLES (idx = c0*oi + c1*st + c2*nv + c3*(ty==0) + c4*(ty==1)) ---\n";
    // Search small coefficients in 0..16!
    struct Cand { double score; int L; array<int,5> c; double cont, q10; };
    vector<Cand> bests;
    // Try structured linear indices with small L (12..34)
    for (int c0 : {1, 2, 3, 4})
    for (int c1 : {1, 2, 3, 4, 6, 8})
    for (int c2 : {1, 2, 3, 4, 6, 8})
    for (int c3 : {1, 2, 3, 4, 6, 8, 12, 16})
    for (int c4 : {1, 2, 3, 4, 6, 8, 12, 16}) {
        int mx = 3*c0 + c1 + c2 + max(c3, c4);
        int L = mx + 1;
        if (L < 14 || L > 34) continue;
        // Count distinct used indices
        int seen[40] = {};
        int uniq = 0;
        for (int ty=0;ty<3;ty++) for (int oi=0;oi<4;oi++) for (int st=0;st<2;st++) for (int nv=0;nv<2;nv++) {
            int id = ((ty*4+oi)*2+st)*2+nv;
            if (!used[id]) continue;
            int idx = c0*oi + c1*st + c2*nv + (ty==0 ? c3 : (ty==1 ? c4 : 0));
            if (!seen[idx]) { seen[idx] = 1; uniq++; }
        }
        if (uniq < 18) continue;
        // Quick proxy score: variance of w_full within colliding buckets (weighted by usage)
        double pen = 0;
        double sumw[40] = {}, cntw[40] = {};
        for (int ty=0;ty<3;ty++) for (int oi=0;oi<4;oi++) for (int st=0;st<2;st++) for (int nv=0;nv<2;nv++) {
            int id = ((ty*4+oi)*2+st)*2+nv;
            if (!used[id]) continue;
            int idx = c0*oi + c1*st + c2*nv + (ty==0 ? c3 : (ty==1 ? c4 : 0));
            sumw[idx] += w_full[id] * used[id];
            cntw[idx] += used[id];
        }
        for (int ty=0;ty<3;ty++) for (int oi=0;oi<4;oi++) for (int st=0;st<2;st++) for (int nv=0;nv<2;nv++) {
            int id = ((ty*4+oi)*2+st)*2+nv;
            if (!used[id]) continue;
            int idx = c0*oi + c1*st + c2*nv + (ty==0 ? c3 : (ty==1 ? c4 : 0));
            double d = w_full[id] - sumw[idx]/cntw[idx];
            pen += d * d * used[id];
        }
        // Keep top by pen + L*800
        double sc = pen * 0.001 + L;
        bests.push_back({sc, L, {c0,c1,c2,c3,c4}, 0, 0});
    }
    sort(bests.begin(), bests.end(), [](const Cand& a, const Cand& b){ return a.score < b.score; });
    // Evaluate top 15 exact!
    int shown = 0;
    set<tuple<int,int,int,int,int>> dup;
    for (auto& cd : bests) {
        if (shown >= 15) break;
        auto key = make_tuple(cd.c[0],cd.c[1],cd.c[2],cd.c[3],cd.c[4]);
        if (dup.count(key)) continue; dup.insert(key);
        vector<vector<pair<int,double>>> mp(48);
        for (int ty=0;ty<3;ty++) for (int oi=0;oi<4;oi++) for (int st=0;st<2;st++) for (int nv=0;nv<2;nv++) {
            int id = ((ty*4+oi)*2+st)*2+nv;
            int idx = cd.c[0]*oi + cd.c[1]*st + cd.c[2]*nv + (ty==0 ? cd.c[3] : (ty==1 ? cd.c[4] : 0));
            mp[id].push_back({idx, 1.0});
        }
        char buf[64];
        snprintf(buf, sizeof(buf), "lin(%d,%d,%d,%d,%d) L=%d", cd.c[0],cd.c[1],cd.c[2],cd.c[3],cd.c[4], cd.L);
        eval_map(buf, cd.L, mp, 1.0/6.0, -0.6, 10);
        shown++;
    }

    cout << "\n--- 3. FLAT 48-CHAR TABLE (10-level digits vs 90-level ASCII) ---\n";
    vector<vector<pair<int,double>>> mp48(48);
    for (int i = 0; i < 48; i++) mp48[i].push_back({i, 1.0});
    for (double off : {-0.5, -0.6, -0.7})
    for (double sc : {1.0/5.0, 1.0/6.0, 1.0/7.0}) {
        char buf[64];
        snprintf(buf, sizeof(buf), "flat48 q10 off=%.1f sc=1/%.0f", off, 1.0/sc);
        eval_map(buf, 48, mp48, sc, off, 10);
    }
    return 0;
}
