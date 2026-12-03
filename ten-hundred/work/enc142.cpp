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

// Event stream for exact JS range coder simulation
struct Event {
    int type; // 0 = RN, 1 = WR (idx = wkey_id), 2 = DEC (bit = 0/1, row_idx)
    int arg;
};

struct Row { int wid[8]; double c0c1[8]; double st[8]; uint8_t bit; };

struct TraceData {
    vector<Row> rows;
    vector<Event> evs;
    int nk = 0;
};

TraceData build_trace(const string& ord, array<int,4> orders, int i0_uval, double p0=3.0, double p1=1.0, double inc=6.0) {
    TraceData td;
    unordered_map<string, pair<double, double>> counts;
    counts.reserve(32768);
    int wmap[3][4][2][2];
    memset(wmap, -1, sizeof(wmap));
    bool wseen[64] = {};
    td.rows.reserve(22000);
    td.evs.reserve(200000);

    auto decide = [&](int K, const string& s, const string& u, int bit) {
        int ridx = td.rows.size();
        Row row; row.bit = bit;
        pair<double,double>* used[8];
        int idx = 0;
        int kt = (K == 0 ? 0 : (K < 0 ? 1 : 2));
        string ks = to_string(K);
        for (int oi = 0; oi < 4; oi++) {
            int j = orders[oi];
            for (int vi = 0; vi < 2; vi++) {
                const string& v = (vi == 0 ? s : u);
                int vlen = (int)v.size();
                bool v_lt_s = (vi == 1 && !s.empty());
                bool not_vj = (j >= vlen);
                string ckey = ks + (j >= vlen ? v : v.substr(vlen - j)) + to_string(j);
                auto it = counts.find(ckey);
                pair<double,double>* ptr = (it == counts.end()) ? &(counts[ckey] = {p0, p1}) : &it->second;

                // RN event
                td.evs.push_back({0, 0});

                int& wid = wmap[kt][oi][v_lt_s?1:0][not_vj?1:0];
                if (wid < 0) wid = td.nk++;
                if (!wseen[wid]) {
                    wseen[wid] = true;
                    td.evs.push_back({1, wid});
                }

                row.wid[idx] = wid;
                row.c0c1[idx] = ptr->first / ptr->second;
                row.st[idx] = -log(row.c0c1[idx]);
                used[idx] = ptr;
                idx++;
            }
        }
        td.evs.push_back({2, ridx});
        for (int i = 0; i < 8; i++) {
            if (bit) used[i]->second += inc;
            else used[i]->first += inc;
        }
        td.rows.push_back(row);
    };

    function<void(const string&, const string&)> dfs = [&](const string& s, const string& u) {
        int l = -1;
        while (true) {
            ++l;
            int bit_l = (l == 0) ? (WSET.count(s) ? 1 : 0) : (PSET.count(s + ord[l - 1]) ? 1 : 0);
            decide(l, s, u, bit_l);
            if (!bit_l) continue;
            if (l > 0) dfs(s + ord[l - 1], u + (l < 7 ? '1' : '0'));
            int has_more = 0;
            for (int k = l; k < 26; k++) if (PSET.count(s + ord[k])) { has_more = 1; break; }
            decide((~l) >> 3, s, u, has_more);
            if (!has_more) break;
        }
    };
    dfs("", to_string(i0_uval));
    return td;
}

// Exact fast base-B range encoder using base-B digit vector with O(1) carry propagation!
struct EncResult {
    bool ok = false;
    int payload_bytes = 999999;
    int Dcnt = 0;
    int tl = 0;
    uint32_t Rfin = 0;
    string payload_utf8;
};

// Encode UTF-8 from code points
string to_utf8(const vector<int>& cps) {
    string out;
    out.reserve(cps.size() * 2);
    for (int c : cps) {
        if (c < 128) {
            out.push_back((char)c);
        } else {
            out.push_back((char)(0xC0 | (c >> 6)));
            out.push_back((char)(0x80 | (c & 0x3F)));
        }
    }
    return out;
}

// Fast exact range encode
EncResult range_encode(
    const TraceData& td,
    const vector<int>& q,
    const double Lvals[8],
    int B, int R0, int TH,
    const vector<int>& headDigits,
    const vector<int>& tailDigits,
    int max_payload_bytes
) {
    EncResult res;
    int off = B - 127;
    int dmin1 = off - 1;

    // Precompute t_plus_1 for all rows
    int nr = td.rows.size();
    // Dynamic base-B accumulator: L is stored as digits dg[0..D-1] (MSB first).
    // Adding delta (< 2^31) to dg: start at dg[D-1] and propagate carry!
    static uint8_t dg[2048];
    int D = 0;
    uint32_t R = R0;

    auto add_to_L = [&](uint32_t delta) {
        uint64_t carry = delta;
        int pos = D - 1;
        while (carry > 0 && pos >= 0) {
            uint64_t s = dg[pos] + carry;
            dg[pos] = (uint8_t)(s % B);
            carry = s / B;
            pos--;
        }
        return carry == 0; // false if overflowed B^D
    };

    // Wait: during encoding, L can temporarily exceed B^D only if R0 > 1!
    // Actually L is in [0, R0 * B^D), so store top overflow in L_hi!
    uint64_t L_hi = 0;
    auto add_L = [&](uint32_t delta) {
        uint64_t carry = delta;
        int pos = D - 1;
        while (carry > 0 && pos >= 0) {
            uint64_t s = dg[pos] + carry;
            dg[pos] = (uint8_t)(s % B);
            carry = s / B;
            pos--;
        }
        L_hi += carry;
    };

    for (const auto& ev : td.evs) {
        if (ev.type == 0) {
            if ((int)R < TH) {
                uint64_t nR = (uint64_t)R * B;
                if (nR >= (1ULL << 31)) return res;
                R = (uint32_t)nR;
                dg[D++] = 0;
                if (D >= 2000) return res;
            }
        } else if (ev.type == 1) {
            R >>= 3;
            if (R < 1) return res;
            add_L((uint32_t)q[ev.arg] * R);
        } else {
            const Row& row = td.rows[ev.arg];
            double t = 1.0;
            for (int i = 0; i < 8; i++) t *= pow(row.c0c1[i], Lvals[q[row.wid[i]]]);
            uint32_t y = (uint32_t)(R / (t + 1.0));
            if (y < 1 || y >= R) return res;
            if (row.bit) {
                R = y;
            } else {
                add_L(y);
                R -= y;
            }
        }
    }

    // Check HEAD constraint: L <= V < L + R, and V starts with headDigits (and L_hi == 0)!
    // Specifically, V in [0, B^D) means top digit overflow L_hi must be 0 for L, OR if L_hi > 0, no V < B^D exists!
    if (L_hi > 0) return res;

    // Compare L and L+R against [headDigits * B^(D-hlen), (headDigits+1) * B^(D-hlen))
    int hlen = headDigits.size();
    // Compute L_end = L + R in dg_end
    static uint8_t dg_end[2048];
    memcpy(dg_end, dg, D);
    uint64_t carry = R;
    for (int pos = D - 1; carry > 0 && pos >= 0; pos--) {
        uint64_t s = dg_end[pos] + carry;
        dg_end[pos] = (uint8_t)(s % B);
        carry = s / B;
    }
    uint64_t end_hi = L_hi + carry;

    // Check head overlap:
    // If hlen > 0, target lo = headDigits followed by 0s, target hi = headDigits+1 followed by 0s
    static uint8_t intLo[2048], intHi[2048];
    bool end_hi_gt = (end_hi > 0);
    if (hlen == 0) {
        memcpy(intLo, dg, D);
        if (end_hi_gt) {
            // clamp intHi to B^D (represented by hi_is_BD = true)
            // We'll just work with intLo and width = min(R, B^D - L)
        }
        memcpy(intHi, dg_end, D);
    } else {
        // Compare dg[0..hlen-1] with headDigits
        int cmpLo = 0;
        for (int i = 0; i < hlen; i++) {
            if (dg[i] != headDigits[i]) { cmpLo = (dg[i] < headDigits[i] ? -1 : 1); break; }
        }
        if (cmpLo > 0) return res; // L >= hi!
        if (cmpLo < 0) {
            // intLo = headDigits + zeros
            for (int i = 0; i < hlen; i++) intLo[i] = headDigits[i];
            memset(intLo + hlen, 0, D - hlen);
        } else {
            memcpy(intLo, dg, D);
        }

        // Compare dg_end with headDigits + 1
        // headDigits + 1:
        int cmpHi = 0; // compare dg_end against (headDigits followed by 0s)
        if (end_hi_gt) cmpHi = 1;
        else {
            for (int i = 0; i < hlen; i++) {
                if (dg_end[i] != headDigits[i]) { cmpHi = (dg_end[i] < headDigits[i] ? -1 : 1); break; }
            }
            if (cmpHi == 0) {
                // dg_end[0..hlen-1] == headDigits, check if rest is all zero
                bool allz = true;
                for (int i = hlen; i < D; i++) if (dg_end[i] != 0) { allz = false; break; }
                if (allz) cmpHi = -1; // dg_end == lo, so empty!
            }
        }
        if (cmpHi < 0) return res; // L+R <= lo!
        if (cmpHi > 0) {
            // intHi = (headDigits + 1) + zeros
            memcpy(intHi, headDigits.data(), hlen);
            memset(intHi + hlen, 0, D - hlen);
            // increment intHi at hlen-1
            int c2 = 1;
            for (int i = hlen - 1; i >= 0 && c2; i--) {
                int s = intHi[i] + c2; intHi[i] = s % B; c2 = s / B;
            }
            end_hi_gt = (c2 > 0);
        } else {
            memcpy(intHi, dg_end, D);
            end_hi_gt = false;
        }
    }

    // Compute exact width = intHi - intLo (if fits in uint64, else >= 1e18)
    uint64_t width = 0;
    {
        int borrow = 0;
        static uint8_t diff[2048];
        for (int i = D - 1; i >= 0; i--) {
            int d = (int)intHi[i] - (int)intLo[i] - borrow;
            if (d < 0) { d += B; borrow = 1; } else borrow = 0;
            diff[i] = (uint8_t)d;
        }
        int hi_diff = (end_hi_gt ? 1 : 0) - borrow;
        if (hi_diff < 0) return res;
        // Convert diff to uint64 (saturate at 1e18)
        bool big = (hi_diff > 0);
        for (int i = 0; i < D && !big; i++) {
            if (width > 10000000000000000ULL) { big = true; break; }
            width = width * B + diff[i];
        }
        if (big) width = 1000000000000000000ULL;
    }
    if (width == 0) return res;

    // Try matching tl tail digits from max possible down to 0!
    // Note: payload length in bytes == D - hlen - tl!
    // Early exit if even best tl can't beat max_payload_bytes!
    int max_tl = min((int)tailDigits.size(), 6);
    int best_tl = -1;
    static uint8_t V[2048];
    for (int tl = max_tl; tl >= 0; tl--) {
        if (D - hlen - tl > max_payload_bytes) return res;
        // Compute (tv - intLo) mod B^tl
        uint64_t M = 1, tv = 0, lo_mod = 0;
        for (int i = 0; i < tl; i++) {
            M *= B;
            tv = tv * B + tailDigits[i];
            lo_mod = lo_mod * B + intLo[D - tl + i];
        }
        uint64_t add = (tv >= lo_mod) ? (tv - lo_mod) : (M - (lo_mod - tv));
        if (add < width) {
            best_tl = tl;
            memcpy(V, intLo, D);
            uint64_t c = add;
            for (int i = D - 1; c > 0 && i >= 0; i--) {
                uint64_t s = V[i] + c; V[i] = (uint8_t)(s % B); c = s / B;
            }
            break;
        }
    }
    if (best_tl < 0) return res;

    // Pack V[hlen .. D - best_tl - 1] with base-B!
    vector<int> cps;
    cps.reserve(D);
    for (int j = D - best_tl - 1; j >= hlen;) {
        int d = V[j--];
        if (d >= dmin1) {
            cps.push_back(d - dmin1);
        } else {
            if (j < hlen) return res;
            int c = B * d + V[j--] + 128;
            if (c > 2047) return res;
            cps.push_back(c);
        }
    }
    reverse(cps.begin(), cps.end());
    // Check for '*/' or trailing '*'
    if (!cps.empty() && cps.back() == '*') return res;
    for (size_t i = 0; i + 1 < cps.size(); i++) {
        if (cps[i] == '*' && cps[i + 1] == '/') return res;
    }
    string utf8 = to_utf8(cps);
    res.ok = true;
    res.payload_bytes = (int)utf8.size();
    res.Dcnt = D;
    res.tl = best_tl;
    res.Rfin = R;
    res.payload_utf8 = move(utf8);
    return res;
}

int main(int argc, char** argv) {
    load_words("../golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1/ten-hundred/ten-hundred.txt");
    string ord = "oeiauyrlhntspgwcmdkfbvzxjq";
    // Config: B=142, R0=2, i0=2, HEAD="*", lev=.6-m/7, orders=[3, 5, 1, 2] or [3, 1, 5, 2]
    int B = 142, R0 = 2, i0 = 2;
    int off = B - 127;
    double Lvals[8];
    for (int i = 0; i < 8; i++) Lvals[i] = 0.6 - i / 7.0;

    vector<pair<string, array<int,4>>> order_cands = {
        {"[3,t=1,5,2]", {3,1,5,2}},
        {"[3,5,t=1,2]", {3,5,1,2}},
        {"[3,2,t=1,5]", {3,2,1,5}},
        {"[3,5,2,t=1]", {3,5,2,1}},
    };

    string base_tmpl = "F=(/*DATA*/s,u,l=-1,D=K=>ORDARR.flatMap(j=>[s,u].map(v=>(c=F[c=K+v.slice(-j)+j]=F[c]||[3,1],R<TH&&(R*=B=142,h=h/B|0||(F+0).charCodeAt(i++)+15,X=X*B+--h%B),t*=(c[0]/c[1])**(F[m=[K/0,j,v<s,!v[j]]]=F[m]||.6-(X-(X%=R>>=3))/R/7),c))).map(c=>c[+b]+=6,R=(b=X<(y=R/++t|0))?y:(X-=y,R-y))|b)=>{for(;D(++l)?D(~l>>3,l?F(s+'_oeiauyrlhntspgwcmdkfbvzxjq'[l],u+ +(l<7)):console.log(s)):1;);};F(X=h='',[R=i=2])";
    vector<pair<string,int>> ths = {
        {"9e6",9000000}, {"8e6",8000000}, {"7e6",7000000}, {"6e6",6000000},
        {"5e6",5000000}, {"4e6",4000000}, {"3e6",3000000}, {"2e6",2000000},
        {"1e7",10000000}, {"1e6",1000000}, {"9e5",900000}, {"8e5",800000},
        {"7e5",700000}, {"6e5",600000}, {"5e5",500000}
    };

    int global_best_payload = 1473;
    string global_best_prog;

    for (auto& [ordArrStr, orders] : order_cands) {
        auto td = build_trace(ord, orders, i0);
        int nk = td.nk;

        // Newton fit
        vector<double> w(nk, 0.0), g(nk), H(nk * nk), step;
        for (int it = 0; it < 8; it++) {
            fill(g.begin(), g.end(), 0.0); fill(H.begin(), H.end(), 0.0);
            for (int k = 0; k < nk; k++) H[k * nk + k] = 1e-3;
            for (const auto& r : td.rows) {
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

        auto calc_bits = [&](const vector<int>& q) {
            double tot = 0;
            for (const auto& r : td.rows) {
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
        // Lock q[0]=1, q[1]=4 for R=i=2 HEAD="*"
        q[0] = 1; q[1] = 4;
        double bc = calc_bits(q);
        for (int pass = 0; pass < 6; pass++) {
            bool imp = false;
            for (int k = 2; k < nk; k++) {
                int oq = q[k];
                for (int d : {-3,-2,-1,1,2,3}) {
                    int ni = oq + d; if (ni < 0 || ni >= 8) continue;
                    q[k] = ni; double c = calc_bits(q);
                    if (c < bc - 1e-9) { bc = c; oq = ni; imp = true; }
                    else q[k] = oq;
                }
            }
            if (!imp) break;
        }
        // Pairwise CD
        for (int pass = 0; pass < 2; pass++) {
            bool imp = false;
            for (int a = 2; a < nk; a++) for (int b = a + 1; b < nk; b++) {
                for (int da : {-1, 1}) for (int db : {-1, 1}) {
                    int xa = q[a] + da, xb = q[b] + db;
                    if (xa < 0 || xa >= 8 || xb < 0 || xb >= 8) continue;
                    int oa = q[a], ob = q[b];
                    q[a] = xa; q[b] = xb;
                    double c = calc_bits(q);
                    if (c < bc - 1e-9) { bc = c; imp = true; }
                    else { q[a] = oa; q[b] = ob; }
                }
            }
            if (!imp) break;
        }
        double lg142 = log2(142.0);
        printf("\n=== %s: opt_data=%.2f B + side=%.2f B = %.2f B ===\n",
               ordArrStr.c_str(), bc / lg142, nk * 3.0 / lg142, (bc + nk * 3.0) / lg142);

        // Prepare HEAD and TAIL
        string tmpl = base_tmpl;
        tmpl.replace(tmpl.find("ORDARR"), 6, ordArrStr);
        vector<int> headDigits = {'*' + off - 1};
        string tailStr = tmpl.substr(tmpl.find("DATA") + 4, 16);
        vector<int> tailDigits;
        for (char c : tailStr) tailDigits.push_back((unsigned char)c + off - 1);

        // Generate low-cost single, pair, and triple perturbations!
        struct Pert { double dc; vector<pair<int,int>> mods; };
        vector<pair<double, pair<int,int>>> singles;
        for (int k = 2; k < nk; k++) {
            for (int d : {-1, 1}) {
                int ni = q[k] + d; if (ni < 0 || ni >= 8) continue;
                int oq = q[k]; q[k] = ni;
                double dc = (calc_bits(q) - bc) / lg142;
                q[k] = oq;
                if (dc < 0.7) singles.push_back({dc, {k, ni}});
            }
        }
        sort(singles.begin(), singles.end());
        vector<Pert> perts;
        perts.push_back({0.0, {}});
        for (auto& s : singles) perts.push_back({s.first, {s.second}});
        int ns = min((int)singles.size(), 28);
        for (int i = 0; i < ns; i++) {
            for (int j = i + 1; j < ns; j++) {
                if (singles[i].second.first == singles[j].second.first) continue;
                if (singles[i].first + singles[j].first > 0.75) continue;
                perts.push_back({singles[i].first + singles[j].first, {singles[i].second, singles[j].second}});
            }
        }
        int ns3 = min((int)singles.size(), 16);
        for (int i = 0; i < ns3; i++) {
            for (int j = i + 1; j < ns3; j++) {
                if (singles[i].second.first == singles[j].second.first) continue;
                for (int k = j + 1; k < ns3; k++) {
                    if (singles[k].second.first == singles[i].second.first || singles[k].second.first == singles[j].second.first) continue;
                    double dc = singles[i].first + singles[j].first + singles[k].first;
                    if (dc > 0.65) continue;
                    perts.push_back({dc, {singles[i].second, singles[j].second, singles[k].second}});
                }
            }
        }
        sort(perts.begin(), perts.end(), [](const Pert& a, const Pert& b){ return a.dc < b.dc; });
        printf("  Testing %zu perturbations x %zu thresholds...\n", min(perts.size(), (size_t)2500), ths.size());

        int tested = 0, hits = 0;
        for (size_t pi = 0; pi < min(perts.size(), (size_t)2500); pi++) {
            vector<int> q2 = q;
            for (auto& [k, ni] : perts[pi].mods) q2[k] = ni;
            for (auto& [thStr, TH] : ths) {
                tested++;
                auto er = range_encode(td, q2, Lvals, B, R0, TH, headDigits, tailDigits, global_best_payload - 1);
                if (er.ok) {
                    hits++;
                    if (er.payload_bytes < global_best_payload) {
                        global_best_payload = er.payload_bytes;
                        string prog = tmpl;
                        prog.replace(prog.find("R<TH"), 4, "R<" + thStr);
                        prog.replace(prog.find("DATA"), 4, er.payload_utf8);
                        global_best_prog = prog;
                        printf("  >>> NEW BEST! total=%zu (code=%zu + payload=%d, D=%d, tl=%d, Rfin=%u, th=%s, dc=+%.2f, tested=%d)\n",
                               prog.size(), prog.size() - er.payload_bytes, er.payload_bytes, er.Dcnt, er.tl, er.Rfin, thStr.c_str(), perts[pi].dc, tested);
                        fflush(stdout);
                        ofstream fout("best_cpp_" + to_string(prog.size()) + ".js", ios::binary);
                        fout.write(prog.data(), prog.size());
                    }
                }
            }
        }
        printf("  Done %s: tested=%d, improvements=%d\n", ordArrStr.c_str(), tested, hits);
    }
    return 0;
}
