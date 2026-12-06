#include "../opt27/common.h"
#include "../opt28/fit2.h"
#include <iomanip>
#include <cstdint>

static const double LN142 = log(142.0);
static const string ORD = "oeiauyrlhntspgwcmdkfbvzxqj";

struct Dec2 {
    int D, ty, l, bit;
    string s, u;
    int sib_cnt, is_word, prev_l;
    int suf_match;
};

vector<Dec2> DECS;
unordered_set<string> SEEN_NODES;

void collect_decs(const string& s, const string& u) {
    SEEN_NODES.insert(s);
    int scnt = 0, isw = 0, prevl = -1;
    for (int l = 0; l <= 26; l++) {
        int bl = (l == 0) ? (WSET.count(s) > 0) : (PSET.count(s + ORD[l-1]) > 0);
        int sm = 0;
        if (l > 0) {
            string sc = s + ORD[l-1];
            for (size_t k = 1; k + 2 <= sc.size(); k++) {
                if (SEEN_NODES.count(sc.substr(k))) { sm = (int)(sc.size() - k); break; }
            }
        }
        DECS.push_back({l, l == 0 ? 0 : 2, l, bl, s, u, scnt, isw, prevl, sm});
        if (!bl) continue;
        if (l == 0) { isw = 1; prevl = 0; }
        else {
            scnt++;
            collect_decs(s + ORD[l-1], u + (l < 7 ? '1' : '0'));
            prevl = l;
        }
        int hm = 0;
        for (int k = l; k < 26; k++) if (PSET.count(s + ORD[k])) { hm = 1; break; }
        DECS.push_back({(~l) >> 3, 1, l, hm, s, u, scnt, isw, l, 0});
        if (!hm) break;
    }
}

static inline uint64_t hash_str(const string& s, uint64_t seed = 0) {
    uint64_t h = 14695981039346656037ULL ^ seed;
    for (unsigned char c : s) { h ^= c; h *= 1099511628211ULL; }
    return h;
}

// ==================== PART A: ONLINE NEWTON / LAPLACE LOGISTIC REGRESSION ====================
void test_online_newton() {
    cout << "\n=== PART A: ONLINE NEWTON / LAPLACE LOGISTIC REGRESSION (0 side bytes!) ===\n";
    auto run = [&](bool use_hess, double lr, double lam, double bE, double bM, double bL,
                   const vector<int>& so, const vector<int>& vco, bool add_dep, bool add_vcD, bool add_d0,
                   double l2_decay = 0.0) {
        unordered_map<uint64_t, pair<double,double>> cell; // {w, h}
        cell.reserve(100000);
        double nll = 0.0, nty[3] = {};
        vector<pair<uint64_t, double>> ks; ks.reserve(20);
        for (const auto& d : DECS) {
            ks.clear();
            uint64_t Dt = (uint64_t)(d.D + 100) * 0x9e3779b97f4a7c15ULL;
            for (int j : so) {
                uint64_t h = hash_str(sl(d.s, j), Dt ^ (uint64_t)(j * 1009 + 1));
                if ((int)d.s.size() <= j) h ^= 0x1111111111ULL;
                ks.push_back({h, 1.0});
            }
            for (int j : vco) {
                uint64_t h = hash_str(sl(d.u, j), Dt ^ (uint64_t)(j * 1009 + 5555));
                if ((int)d.u.size() <= j) h ^= 0x2222222222ULL;
                ks.push_back({h, 1.0});
            }
            if (add_dep) {
                ks.push_back({(uint64_t)(d.ty * 31 + min((int)d.s.size(), 9)) ^ 0xaaaaaaaaaaaaULL, 1.0});
                if (d.ty == 1) ks.push_back({(uint64_t)((d.D + 10) * 31 + min((int)d.s.size(), 9)) ^ 0xbbbbbbbbbbbbULL, 1.0});
            }
            if (add_d0) {
                ks.push_back({Dt ^ 0xccccccccccccULL, 1.0});
            }
            if (add_vcD && d.ty == 2) {
                uint64_t vct = (uint64_t)(d.l < 7 ? 1 : 2) * 0x333333333333ULL;
                ks.push_back({hash_str(sl(d.s, 1), vct ^ 1), 1.0});
                ks.push_back({hash_str(sl(d.u, 2), vct ^ 2), 1.0});
                ks.push_back({(uint64_t)(min((int)d.s.size(), 9)) ^ vct ^ 3, 1.0});
            }
            double z = (d.ty == 0 ? bE : (d.ty == 1 ? bM : bL));
            pair<double,double>* ptrs[24];
            for (size_t i = 0; i < ks.size(); i++) {
                auto& c = cell[ks[i].first];
                ptrs[i] = &c;
                z += c.first;
            }
            double p = 1.0 / (1.0 + exp(-z));
            double loss = d.bit ? -log(max(p, 1e-12)) : -log(max(1.0 - p, 1e-12));
            nll += loss; nty[d.ty] += loss;
            double err = d.bit - p;
            double hh = use_hess ? (p * (1.0 - p)) : 1.0;
            for (size_t i = 0; i < ks.size(); i++) {
                auto* c = ptrs[i];
                c->second += hh;
                c->first += lr * ks[i].second * err / (c->second + lam) - l2_decay * c->first;
            }
        }
        return make_tuple(nll/LN142, nty[0]/LN142, nty[1]/LN142, nty[2]/LN142);
    };

    vector<int> so = {1, 2, 3, 5}, vco = {1, 2, 3, 5};
    // 1. Diagonal Newton (h += p*(1-p))
    {
        double best = 1e9, blr = 0, blam = 0;
        for (double lr : {0.25, 0.4, 0.6, 0.8, 1.0})
        for (double lam : {0.5, 1.0, 2.0, 4.0}) {
            auto [t, e, m, l] = run(true, lr, lam, -1.0, -0.5, -2.5, so, vco, false, false, false);
            if (t < best) { best = t; blr = lr; blam = lam; }
        }
        cout << "  Newton (base 8ctx, lr=" << blr << ", lam=" << blam << "): " << best << " B142\n";
    }
    // 2. Diagonal Newton + dep + d0 + vcD
    {
        double best = 1e9, blr = 0, blam = 0;
        for (double lr : {0.2, 0.35, 0.5, 0.7, 0.9})
        for (double lam : {0.5, 1.0, 2.0, 4.0, 6.0}) {
            auto [t, e, m, l] = run(true, lr, lam, -1.0, -0.5, -2.5, so, vco, true, true, true);
            if (t < best) { best = t; blr = lr; blam = lam; }
        }
        auto [t, e, m, l] = run(true, blr, blam, -1.0, -0.5, -2.5, so, vco, true, true, true);
        cout << "  Newton (+dep+d0+vcD, lr=" << blr << ", lam=" << blam << "): " << t << " B142 (E=" << e << " M=" << m << " L=" << l << ")\n";
    }
    // 3. Count-1/n (h += 1) + dep + d0 + vcD
    {
        double best = 1e9, blr = 0, blam = 0;
        for (double lr : {1.0, 1.5, 2.0, 3.0, 4.0})
        for (double lam : {2.0, 4.0, 8.0, 15.0}) {
            auto [t, e, m, l] = run(false, lr, lam, -1.0, -0.5, -2.5, so, vco, true, true, true);
            if (t < best) { best = t; blr = lr; blam = lam; }
        }
        cout << "  Count-1/(n+lam) (+dep+d0+vcD, lr=" << blr << ", lam=" << blam << "): " << best << " B142\n";
    }
}

// ==================== PART B: CHEAP ONLINE FEATURES ADDED TO BASELINE 45-WEIGHT MODEL ====================
void eval_variant(const char* name, function<void(const Dec2&, unordered_map<string, pair<double,double>>&, vector<pair<double,double>*>&, map<int,double>&, function<int(const string&)>)> extra_fn) {
    int ORDS[4] = {3, 1, 2, 5};
    unordered_map<string, pair<double,double>> cnt;
    map<string, int> wid;
    auto wk = [&](const string& k) {
        auto it = wid.find(k);
        if (it == wid.end()) { int id = (int)wid.size(); wid[k] = id; return id; }
        return it->second;
    };
    DS ds;
    for (const auto& d : DECS) {
        string Ds = to_string(d.D);
        map<int, double> acc;
        vector<pair<double,double>*> up;
        for (int j : ORDS) {
            for (int k = 0; k < 2; k++) {
                const string& v = k ? d.u : d.s;
                string ck = Ds + sl(v, j) + to_string(j);
                auto it = cnt.find(ck);
                if (it == cnt.end()) it = cnt.emplace(ck, make_pair(3.0, 1.0)).first;
                up.push_back(&it->second);
                string wkey = to_string(d.ty) + "," + to_string(j) + "," + (v < d.s ? "1" : "0") + "," + ((int)v.size() <= j ? "1" : "0");
                acc[wk(wkey)] += log(it->second.first / it->second.second);
            }
        }
        if (extra_fn) extra_fn(d, cnt, up, acc, wk);
        for (auto* c : up) { if (d.bit) c->second += 6.0; else c->first += 6.0; }
        ds.rows.push_back(vector<pair<int,double>>(acc.begin(), acc.end()));
        ds.bits.push_back(d.bit);
        ds.bias.push_back(0);
    }
    ds.nk = (int)wid.size();
    auto w = fit2(ds);
    double c = loss(ds, w);
    double q = quant(ds, w, lev8());
    cout << "  " << left << setw(42) << name << right
         << " K=" << setw(2) << ds.nk
         << " cont=" << setw(7) << c
         << " q8=" << setw(7) << q
         << " +side=" << setw(7) << (q + side(ds.nk)) << "\n";
}

void test_cheap_online_feats() {
    cout << "\n=== PART B: NEW ONLINE CONTEXTS ON TOP OF BASELINE (0 extra offline params!) ===\n";
    eval_variant("baseline (45w)", nullptr);

    // 1. Pure online (ty, depth) cell! ONLY 3 extra weights!
    eval_variant("+(ty, depth) cell [K+3]", [](const Dec2& d, auto& cnt, auto& up, auto& acc, auto wk) {
        string ck = "TD" + to_string(d.ty) + "_" + to_string(min((int)d.s.size(), 9));
        auto it = cnt.find(ck); if (it == cnt.end()) it = cnt.emplace(ck, make_pair(3.0, 1.0)).first;
        up.push_back(&it->second);
        acc[wk("TD" + to_string(d.ty))] += log(it->second.first / it->second.second);
    });

    // 2. Pure online (ty, depth) cell + (D, depth) for M only (since M depends on ~l>>3 and depth!)
    eval_variant("+(D<1?D:99, depth) cell [K+3]", [](const Dec2& d, auto& cnt, auto& up, auto& acc, auto wk) {
        string ck = "MD" + to_string(d.D < 1 ? d.D : 99) + "_" + to_string(min((int)d.s.size(), 9));
        auto it = cnt.find(ck); if (it == cnt.end()) it = cnt.emplace(ck, make_pair(3.0, 1.0)).first;
        up.push_back(&it->second);
        acc[wk("MD" + to_string(d.ty))] += log(it->second.first / it->second.second);
    });

    // 3. Pure online (D<1?D:99, depth) + (D<7?1:0, depth) for L
    eval_variant("+(D<1?D:(D<7), depth) cell [K+3]", [](const Dec2& d, auto& cnt, auto& up, auto& acc, auto wk) {
        int tag = d.D < 1 ? d.D : (d.D < 7 ? 10 : 20);
        string ck = "VD" + to_string(tag) + "_" + to_string(min((int)d.s.size(), 9));
        auto it = cnt.find(ck); if (it == cnt.end()) it = cnt.emplace(ck, make_pair(3.0, 1.0)).first;
        up.push_back(&it->second);
        acc[wk("VD" + to_string(d.ty))] += log(it->second.first / it->second.second);
    });

    // 4. Pure online (ty, depth) WITH weight = 1 (NO EXTRA WEIGHTS!! K+0!!)
    // Wait: let's test sharing an existing weight or fixed 1.0!
    // Also test: (D, "") unigram order-0 cell!
    eval_variant("+(D, '') order-0 cell [K+3]", [](const Dec2& d, auto& cnt, auto& up, auto& acc, auto wk) {
        string ck = "O0_" + to_string(d.D);
        auto it = cnt.find(ck); if (it == cnt.end()) it = cnt.emplace(ck, make_pair(3.0, 1.0)).first;
        up.push_back(&it->second);
        acc[wk("O0_" + to_string(d.ty))] += log(it->second.first / it->second.second);
    });

    // 5. (D<1?D:(D<7), depth) + (D, '') order-0 [K+6]
    eval_variant("+(clsD,depth) + (D,'') [K+6]", [](const Dec2& d, auto& cnt, auto& up, auto& acc, auto wk) {
        int tag = d.D < 1 ? d.D : (d.D < 7 ? 10 : 20);
        string ck1 = "VD" + to_string(tag) + "_" + to_string(min((int)d.s.size(), 9));
        auto it1 = cnt.find(ck1); if (it1 == cnt.end()) it1 = cnt.emplace(ck1, make_pair(3.0, 1.0)).first;
        up.push_back(&it1->second);
        acc[wk("VD" + to_string(d.ty))] += log(it1->second.first / it1->second.second);

        string ck2 = "O0_" + to_string(d.D);
        auto it2 = cnt.find(ck2); if (it2 == cnt.end()) it2 = cnt.emplace(ck2, make_pair(3.0, 1.0)).first;
        up.push_back(&it2->second);
        acc[wk("O0_" + to_string(d.ty))] += log(it2->second.first / it2->second.second);
    });

    // 6. Suffix-match indicator for L! (suf_match >= 3)
    eval_variant("+suf_match(>=3) cell [K+1]", [](const Dec2& d, auto& cnt, auto& up, auto& acc, auto wk) {
        if (d.ty != 2) return;
        string ck = "SM" + to_string(d.suf_match >= 3 ? (d.suf_match >= 4 ? 2 : 1) : 0);
        auto it = cnt.find(ck); if (it == cnt.end()) it = cnt.emplace(ck, make_pair(3.0, 1.0)).first;
        up.push_back(&it->second);
        acc[wk("SM")] += log(it->second.first / it->second.second);
    });

    // 7. Sibling count (sib_cnt>0, is_word) + ty + depth!
    eval_variant("+(ty, depth, sib_cnt>0, is_w) [K+3]", [](const Dec2& d, auto& cnt, auto& up, auto& acc, auto wk) {
        string ck = "SB" + to_string(d.D < 1 ? d.D : (d.D < 7 ? 10 : 20)) + "_" + to_string(min((int)d.s.size(), 9)) + "_" + to_string(d.sib_cnt > 0) + "_" + to_string(d.is_word);
        auto it = cnt.find(ck); if (it == cnt.end()) it = cnt.emplace(ck, make_pair(3.0, 1.0)).first;
        up.push_back(&it->second);
        acc[wk("SB" + to_string(d.ty))] += log(it->second.first / it->second.second);
    });

    // 8. (ty, u.slice(-4), depth) / (D<1?D:D<7, s.slice(-1), depth)
    eval_variant("+(clsD, s[-1], depth) [K+3]", [](const Dec2& d, auto& cnt, auto& up, auto& acc, auto wk) {
        int tag = d.D < 1 ? d.D : (d.D < 7 ? 10 : 20);
        string ck = "CD1_" + to_string(tag) + "_" + sl(d.s, 1) + "_" + to_string(min((int)d.s.size(), 9));
        auto it = cnt.find(ck); if (it == cnt.end()) it = cnt.emplace(ck, make_pair(3.0, 1.0)).first;
        up.push_back(&it->second);
        acc[wk("CD1_" + to_string(d.ty))] += log(it->second.first / it->second.second);
    });

    // 9. Exact (D, u_full_pattern_len) -> what if we put depth in s/u? No, wait:
    // What if we add a single CONSTANT input `1` (pure bias per ty) [K+3]?
    eval_variant("+constant bias per ty [K+3]", [](const Dec2& d, auto& cnt, auto& up, auto& acc, auto wk) {
        acc[wk("BI" + to_string(d.ty))] += 1.0;
    });

    // 10. Online-learned residual logit per (D, s[-1]) AND (ty, depth) — ZERO extra weights!
    // Wait: let's test an ONLINE-LEARNED BIAS per (ty, depth) + (D, '') + (clsD, s[-1])!
}

// ==================== PART C: ONLINE BILINEAR EMBEDDING + BASELINE (0 side bytes!) ====================
void test_online_bilinear_plus_counts() {
    cout << "\n=== PART C: ONLINE RESIDUAL LOGISTIC CORRECTION ON TOP OF BASELINE (0 extra side!) ===\n";
    // First compute baseline continuous weights (we'll use fixed optimal weights from baseline,
    // and add an ONLINE residual z_res learned by SGD/Newton on (ty, depth), (D, s[-1]), (D, s[-2]), (D, '')!)
    int ORDS[4] = {3, 1, 2, 5};
    unordered_map<string, pair<double,double>> cnt;
    map<string, int> wid;
    auto wk = [&](const string& k) {
        auto it = wid.find(k);
        if (it == wid.end()) { int id = (int)wid.size(); wid[k] = id; return id; }
        return it->second;
    };
    DS ds;
    for (const auto& d : DECS) {
        string Ds = to_string(d.D);
        map<int, double> acc;
        vector<pair<double,double>*> up;
        for (int j : ORDS) for (int k = 0; k < 2; k++) {
            const string& v = k ? d.u : d.s;
            string ck = Ds + sl(v, j) + to_string(j);
            auto it = cnt.find(ck); if (it == cnt.end()) it = cnt.emplace(ck, make_pair(3.0, 1.0)).first;
            up.push_back(&it->second);
            string wkey = to_string(d.ty) + "," + to_string(j) + "," + (v < d.s ? "1" : "0") + "," + ((int)v.size() <= j ? "1" : "0");
            acc[wk(wkey)] += log(it->second.first / it->second.second);
        }
        for (auto* c : up) { if (d.bit) c->second += 6.0; else c->first += 6.0; }
        ds.rows.push_back(vector<pair<int,double>>(acc.begin(), acc.end()));
        ds.bits.push_back(d.bit); ds.bias.push_back(0);
    }
    ds.nk = (int)wid.size();
    auto w = fit2(ds);
    cout << "  Baseline cont: " << loss(ds, w) << " B142\n";

    // Now test adding online residual z_res (online SGD / Newton) to baseline z!
    for (double lr : {0.05, 0.1, 0.2, 0.4}) {
        unordered_map<uint64_t, pair<double,double>> R;
        double nll = 0.0;
        for (size_t n = 0; n < DECS.size(); n++) {
            const auto& d = DECS[n];
            double z = 0;
            for (auto& kv : ds.rows[n]) z -= w[kv.first] * kv.second; // note: fit2 uses log(c0/c1), p1=1/(1+exp(sum w*log(c0/c1)))
            // Wait: let's check sign of fit2! In gsim.h: acc += log(c.a/c.b), so z_fit2 = sum w*log(c0/c1), and p1 = 1/(1+exp(z_fit2)) -> log-odds of b=1 is -z_fit2!
            vector<uint64_t> ks;
            ks.push_back((uint64_t)(d.D < 1 ? d.D + 10 : (d.D < 7 ? 20 : 30)) * 31 + min((int)d.s.size(), 9));
            ks.push_back(0x100000ULL + (uint64_t)(d.D + 100));
            ks.push_back(0x200000ULL + hash_str(sl(d.s, 1), (uint64_t)(d.D + 100) * 99991ULL));
            ks.push_back(0x300000ULL + hash_str(sl(d.u, 2), (uint64_t)(d.D < 1 ? d.D + 10 : (d.D < 7 ? 20 : 30)) * 99991ULL));
            for (auto k : ks) z += R[k].first;
            double p = 1.0 / (1.0 + exp(-z));
            nll += d.bit ? -log(max(p, 1e-12)) : -log(max(1.0 - p, 1e-12));
            double err = d.bit - p;
            double hh = p * (1.0 - p);
            for (auto k : ks) {
                auto& c = R[k];
                c.second += hh;
                c.first += lr * err / (c.second + 1.0);
            }
        }
        cout << "  Baseline + Online Newton Residual (lr=" << lr << "): " << nll / LN142 << " B142\n";
    }

    // Online Bilinear Embedding (rank 4) residual on (prev_ch, D)!
    for (double lr : {0.03, 0.08, 0.15}) {
        const int K = 4;
        double U[27][K], V[31][K];
        uint64_t rng = 42;
        auto rnd = [&]() { rng = rng * 6364136223846793005ULL + 1; return ((double)(rng >> 33) / (double)(1ULL << 31) - 0.5) * 0.2; };
        for (int i = 0; i < 27; i++) for (int k = 0; k < K; k++) U[i][k] = rnd();
        for (int i = 0; i < 31; i++) for (int k = 0; k < K; k++) V[i][k] = rnd();
        double nll = 0.0;
        for (size_t n = 0; n < DECS.size(); n++) {
            const auto& d = DECS[n];
            double z = 0;
            for (auto& kv : ds.rows[n]) z -= w[kv.first] * kv.second;
            int di = (d.D >= 0) ? d.D : (26 - d.D);
            int p1 = d.s.empty() ? 0 : (int)ORD.find(d.s.back()) + 1;
            for (int k = 0; k < K; k++) z += U[p1][k] * V[di][k];
            double p = 1.0 / (1.0 + exp(-z));
            nll += d.bit ? -log(max(p, 1e-12)) : -log(max(1.0 - p, 1e-12));
            double err = d.bit - p;
            for (int k = 0; k < K; k++) {
                double u0 = U[p1][k], v0 = V[di][k];
                U[p1][k] += lr * err * v0 - 0.001 * u0;
                V[di][k] += lr * err * u0 - 0.001 * v0;
            }
        }
        cout << "  Baseline + Online Bilinear rank-4 (lr=" << lr << "): " << nll / LN142 << " B142\n";
    }
}

int main() {
    load_words();
    collect_decs("", "2");
    cout << fixed << setprecision(2);
    test_online_newton();
    test_cheap_online_feats();
    test_online_bilinear_plus_counts();
    return 0;
}
