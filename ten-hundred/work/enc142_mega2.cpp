#include <bits/stdc++.h>
#include <omp.h>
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

struct Event { uint8_t type; int arg; };
struct Row { int wid[8]; double c0c1[8]; double st[8]; uint8_t bit; };
struct TraceData { vector<Row> rows; vector<Event> evs; int nk = 0; };

TraceData build_trace(const string& ord, array<int,4> orders, int i0_uval) {
    TraceData td;
    unordered_map<string, pair<double, double>> counts;
    counts.reserve(32768);
    int wmap[3][4][2][2];
    memset(wmap, -1, sizeof(wmap));
    bool wseen[64] = {};
    td.rows.reserve(22000); td.evs.reserve(50000);

    auto push_rn = [&]() {
        if (!td.evs.empty() && td.evs.back().type == 0) td.evs.back().arg++;
        else td.evs.push_back({0, 1});
    };

    auto decide = [&](int K, const string& s, const string& u, int bit) {
        int ridx = td.rows.size();
        Row row; row.bit = bit;
        pair<double,double>* used[8];
        int idx = 0, kt = (K == 0 ? 0 : (K < 0 ? 1 : 2));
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
                pair<double,double>* ptr = (it == counts.end()) ? &(counts[ckey] = {3.0, 1.0}) : &it->second;
                push_rn();
                int& wid = wmap[kt][oi][v_lt_s?1:0][not_vj?1:0];
                if (wid < 0) wid = td.nk++;
                if (!wseen[wid]) { wseen[wid] = true; td.evs.push_back({1, wid}); }
                row.wid[idx] = wid;
                row.c0c1[idx] = ptr->first / ptr->second;
                row.st[idx] = -log(row.c0c1[idx]);
                used[idx] = ptr;
                idx++;
            }
        }
        td.evs.push_back({2, ridx});
        for (int i = 0; i < 8; i++) { if (bit) used[i]->second += 6.0; else used[i]->first += 6.0; }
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

string to_utf8(const vector<int>& cps) {
    string out; out.reserve(cps.size() * 2);
    for (int c : cps) {
        if (c < 128) out.push_back((char)c);
        else { out.push_back((char)(0xC0 | (c >> 6))); out.push_back((char)(0x80 | (c & 0x3F))); }
    }
    return out;
}

string SAFE_IDENTS;
bool is_safe_digit[142];
char digit_to_char[142];
void init_idents(int off) {
    string used = "FBRXhitcmbyjval";
    memset(is_safe_digit, 0, sizeof(is_safe_digit));
    for (int c = 0; c < 128; c++) {
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '$';
        if (ok && used.find((char)c) == string::npos) {
            SAFE_IDENTS.push_back((char)c);
            int d = c + off - 1;
            is_safe_digit[d] = true;
            digit_to_char[d] = (char)c;
        }
    }
}

struct EncRes {
    bool ok = false;
    int payload_bytes = 999999;
    int Dcnt = 0, tl = 0;
    uint32_t Rfin = 0;
    char chS = 's', chU = 'u', chD = 'D', chK = 'K';
    string payload_utf8;
};

bool find_tail_in_interval(
    const uint8_t* intLo, const uint8_t* intHi, bool end_hi_gt, int D, int B, int off, int tl,
    uint8_t* outV, char& chS, char& chU, char& chD, char& chK
) {
    int fixed[11] = {
        '*' + off - 1, '/' + off - 1, -1, ',' + off - 1, -1, ',' + off - 1, -1, '=' + off - 1, -1, '=' + off - 1, '>' + off - 1
    };
    int pfx = D - tl;
    int cmp = 0;
    if (end_hi_gt) cmp = -1;
    else { for (int i = 0; i < pfx; i++) if (intLo[i] != intHi[i]) { cmp = (intLo[i] < intHi[i] ? -1 : 1); break; } }
    if (cmp > 0) return false;

    uint8_t chosen[12];
    char used_id[4]; int n_used = 0;
    function<bool(int, bool, bool)> dfs = [&](int k, bool tLo, bool tHi) -> bool {
        if (k == tl) return !tHi;
        int pos = pfx + k;
        int lo = tLo ? intLo[pos] : 0;
        int hi = tHi ? intHi[pos] : (B - 1);
        if (lo > hi) return false;
        if (fixed[k] >= 0) {
            int d = fixed[k];
            if (d < lo || d > hi) return false;
            chosen[k] = (uint8_t)d;
            return dfs(k + 1, tLo && (d == lo), tHi && (d == hi));
        } else {
            for (int d = lo; d <= hi; d++) {
                if (!is_safe_digit[d]) continue;
                char ch = digit_to_char[d];
                bool dup = false;
                for (int u = 0; u < n_used; u++) if (used_id[u] == ch) { dup = true; break; }
                if (dup) continue;
                chosen[k] = (uint8_t)d;
                used_id[n_used++] = ch;
                if (dfs(k + 1, tLo && (d == lo), tHi && (d == hi))) return true;
                n_used--;
            }
            return false;
        }
    };

    bool same_pfx = (cmp == 0);
    if (dfs(0, true, same_pfx)) {
        memcpy(outV, intLo, pfx); memcpy(outV + pfx, chosen, tl);
    } else if (!same_pfx) {
        uint8_t pfx1[2048]; memcpy(pfx1, intLo, pfx);
        int c = 1;
        for (int i = pfx - 1; i >= 0 && c; i--) { int s = pfx1[i] + c; pfx1[i] = s % B; c = s / B; }
        if (c > 0) return false;
        int cmp1 = 0;
        if (end_hi_gt) cmp1 = -1;
        else { for (int i = 0; i < pfx; i++) if (pfx1[i] != intHi[i]) { cmp1 = (pfx1[i] < intHi[i] ? -1 : 1); break; } }
        if (cmp1 > 0) return false;
        n_used = 0;
        if (!dfs(0, false, cmp1 == 0)) return false;
        memcpy(outV, pfx1, pfx); memcpy(outV + pfx, chosen, tl);
    } else return false;

    chS = (tl > 2) ? digit_to_char[chosen[2]] : 0;
    chU = (tl > 4) ? digit_to_char[chosen[4]] : 0;
    chD = (tl > 6) ? digit_to_char[chosen[6]] : 0;
    chK = (tl > 8) ? digit_to_char[chosen[8]] : 0;
    auto pick_free = [&]() {
        for (char ch : SAFE_IDENTS) if (ch != chS && ch != chU && ch != chD && ch != chK) return ch;
        return 'Z';
    };
    if (!chS) chS = pick_free();
    if (!chU) chU = pick_free();
    if (!chD) chD = pick_free();
    if (!chK) chK = pick_free();
    return true;
}

EncRes range_encode_mega(
    const TraceData& td, const vector<int>& q,
    const vector<double>& inv_tp1, const vector<double>& tp1,
    int B, int R0, int TH, const vector<int>& headDigits,
    int max_payload_bytes, bool exact_div = false
) {
    EncRes res;
    int off = B - 127, dmin1 = off - 1;
    uint8_t dg[2048];
    int D = 0;
    uint32_t R = R0;
    uint64_t L_hi = 0;

    const Event* evp = td.evs.data();
    int nev = td.evs.size();
    const Row* rowp = td.rows.data();
    const double* itp1 = inv_tp1.data();
    const double* tp1p = tp1.data();

    for (int ei = 0; ei < nev; ei++) {
        uint8_t ty = evp[ei].type;
        if (ty == 0) {
            if ((int)R < TH) {
                int cnt = evp[ei].arg;
                do {
                    uint64_t nR = (uint64_t)R * B;
                    if (nR >= (1ULL << 31)) return res;
                    R = (uint32_t)nR;
                    dg[D++] = 0;
                } while (--cnt > 0 && (int)R < TH);
            }
        } else if (ty == 2) {
            int ridx = evp[ei].arg;
            uint32_t y = exact_div ? (uint32_t)(R / tp1p[ridx]) : (uint32_t)(R * itp1[ridx]);
            if (y < 1 || y >= R) return res;
            if (rowp[ridx].bit) R = y;
            else {
                R -= y;
                uint64_t carry = y;
                int pos = D - 1;
                while (carry > 0 && pos >= 0) {
                    uint64_t s = dg[pos] + carry;
                    dg[pos] = (uint8_t)(s % B);
                    carry = s / B;
                    pos--;
                }
                L_hi += carry;
            }
        } else {
            R >>= 3; if (R < 1) return res;
            uint64_t carry = (uint32_t)q[evp[ei].arg] * R;
            int pos = D - 1;
            while (carry > 0 && pos >= 0) {
                uint64_t s = dg[pos] + carry;
                dg[pos] = (uint8_t)(s % B);
                carry = s / B;
                pos--;
            }
            L_hi += carry;
        }
    }

    if (L_hi > 0) return res;
    int hlen = headDigits.size();
    if (D - hlen - 11 > max_payload_bytes) return res;

    uint8_t dg_end[2048];
    memcpy(dg_end, dg, D);
    uint64_t carry = R;
    for (int pos = D - 1; carry > 0 && pos >= 0; pos--) {
        uint64_t s = dg_end[pos] + carry;
        dg_end[pos] = (uint8_t)(s % B);
        carry = s / B;
    }
    uint64_t end_hi = L_hi + carry;

    uint8_t intLo[2048], intHi[2048];
    bool end_hi_gt = (end_hi > 0);
    if (hlen == 0) {
        memcpy(intLo, dg, D); memcpy(intHi, dg_end, D);
    } else {
        int cmpLo = 0;
        for (int i = 0; i < hlen; i++) if (dg[i] != headDigits[i]) { cmpLo = (dg[i] < headDigits[i] ? -1 : 1); break; }
        if (cmpLo > 0) return res;
        if (cmpLo < 0) {
            for (int i = 0; i < hlen; i++) intLo[i] = (uint8_t)headDigits[i];
            for (int i = hlen; i < D; i++) intLo[i] = 0;
        } else memcpy(intLo, dg, D);

        int cmpHi = 0;
        if (end_hi_gt) cmpHi = 1;
        else {
            for (int i = 0; i < hlen; i++) if (dg_end[i] != headDigits[i]) { cmpHi = (dg_end[i] < headDigits[i] ? -1 : 1); break; }
            if (cmpHi == 0) {
                bool allz = true;
                for (int i = hlen; i < D; i++) if (dg_end[i] != 0) { allz = false; break; }
                if (allz) cmpHi = -1;
            }
        }
        if (cmpHi < 0) return res;
        if (cmpHi > 0) {
            for (int i = 0; i < hlen; i++) intHi[i] = (uint8_t)headDigits[i];
            for (int i = hlen; i < D; i++) intHi[i] = 0;
            int c2 = 1;
            for (int i = hlen - 1; i >= 0 && c2; i--) { int s = intHi[i] + c2; intHi[i] = s % B; c2 = s / B; }
            end_hi_gt = (c2 > 0);
        } else { memcpy(intHi, dg_end, D); end_hi_gt = false; }
    }

    int min_tl = max(0, D - hlen - max_payload_bytes);
    uint8_t V[2048];
    for (int tl = 11; tl >= min_tl; tl--) {
        char chS, chU, chD, chK;
        if (!find_tail_in_interval(intLo, intHi, end_hi_gt, D, B, off, tl, V, chS, chU, chD, chK)) continue;
        vector<int> cps; cps.reserve(D);
        bool pok = true;
        for (int j = D - tl - 1; j >= hlen;) {
            int d = V[j--];
            if (d >= dmin1) cps.push_back(d - dmin1);
            else {
                if (j < hlen) { pok = false; break; }
                int c = B * d + V[j--] + 128;
                if (c > 2047) { pok = false; break; }
                cps.push_back(c);
            }
        }
        if (!pok) continue;
        reverse(cps.begin(), cps.end());
        if (!cps.empty() && cps.back() == '*') continue;
        bool bad = false;
        for (size_t i = 0; i + 1 < cps.size(); i++) if (cps[i] == '*' && cps[i + 1] == '/') { bad = true; break; }
        if (bad) continue;
        if (!exact_div) return range_encode_mega(td, q, inv_tp1, tp1, B, R0, TH, headDigits, max_payload_bytes, true);
        string utf8 = to_utf8(cps);
        res.ok = true;
        res.payload_bytes = (int)utf8.size();
        res.Dcnt = D; res.tl = tl; res.Rfin = R;
        res.chS = chS; res.chU = chU; res.chD = chD; res.chK = chK;
        res.payload_utf8 = move(utf8);
        return res;
    }
    return res;
}

string render_prog(const string& ord, const string& ordArrStr, const string& levStr, const string& thStr, int i0,
                   char chS, char chU, char chD, char chK, const string& payload) {
    string s = "F=(/*DATA*/@S,@U,@D=@K=>" + ordArrStr +
        ".flatMap(j=>[@S,@U].map(v=>(c=F[c=@K+v.slice(-j)+j]=F[c]||[3,1],R<" + thStr +
        "&&(R*=B=142,h=h/B|0||(F+0).charCodeAt(i++)+15,X=X*B+--h%B),t*=(c[0]/c[1])**(F[m=[@K/0,j,v<@S,!v[j]]]=F[m]||" +
        levStr + "),c))).map(c=>c[+b]+=6,R=(b=X<(y=R/++t|0))?y:(X-=y,R-y))|b)=>[...'_" + ord +
        "'].some((a,l)=>@D(l)&&!@D(~l>>3,l?F(@S+a,@U+ +(l<7)):console.log(@S)));F(X=h='',[R=i=" + to_string(i0) + "])";
    auto rep = [&](const string& pat, char ch) {
        size_t pos; while ((pos = s.find(pat)) != string::npos) s.replace(pos, pat.size(), 1, ch);
    };
    rep("@S", chS); rep("@U", chU); rep("@D", chD); rep("@K", chK);
    s.replace(s.find("DATA"), 4, payload);
    return s;
}

int main() {
    load_words("../golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1/ten-hundred/ten-hundred.txt");
    int B = 142, off = 15;
    init_idents(off);

    double Lvals[8];
    for (int i = 0; i < 8; i++) Lvals[i] = 0.6 - i / 7.0;
    string levStr = ".6-(X-(X%=R>>=3))/R/7";

    // Phase 1: Screen all 120 permutations of last 5 letters (v,z,x,j,q) + adjacent swaps!
    string pfx = "oeiauyrlhntspgwcmdkfb";
    string tail5 = "jvxqz";
    sort(tail5.begin(), tail5.end());
    vector<pair<double, string>> ranked;
    vector<string> all_cands;
    do { all_cands.push_back(pfx + tail5); } while (next_permutation(tail5.begin(), tail5.end()));

    #pragma omp parallel for schedule(dynamic, 4)
    for (size_t idx = 0; idx < all_cands.size(); idx++) {
        auto td = build_trace(all_cands[idx], {3,1,5,2}, 2);
        int nk = td.nk;
        vector<double> w(nk, 0.0), g(nk), H(nk * nk), step;
        for (int it = 0; it < 6; it++) {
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
        q[0] = 1; q[1] = 4;
        double bc = calc_bits(q);
        for (int pass = 0; pass < 3; pass++) {
            bool imp = false;
            for (int k = 2; k < nk; k++) {
                int oq = q[k];
                for (int d : {-1, 1}) {
                    int ni = oq + d; if (ni < 0 || ni >= 8) continue;
                    q[k] = ni; double c = calc_bits(q);
                    if (c < bc - 1e-9) { bc = c; oq = ni; imp = true; }
                    else q[k] = oq;
                }
            }
            if (!imp) break;
        }
        double opt_b = bc / log2(142.0);
        #pragma omp critical
        ranked.push_back({opt_b, all_cands[idx]});
    }
    sort(ranked.begin(), ranked.end());
    printf("Top 12 tail5 alphabets:\n");
    for (int i = 0; i < 12; i++) printf("  #%2d: %s -> %.3f B\n", i+1, ranked[i].second.c_str(), ranked[i].first);
    fflush(stdout);

    // Phase 2: Deep search on top 12 alphabets x 2 order perms x 2000 low-cost perts x 19 ths (~500,000 encodings!)
    vector<pair<string,int>> ths = {
        {"1e7",10000000}, {"9e6",9000000}, {"8e6",8000000}, {"7e6",7000000}, {"6e6",6000000},
        {"5e6",5000000}, {"4e6",4000000}, {"3e6",3000000}, {"2e6",2000000}, {"1e6",1000000},
        {"9e5",900000}, {"8e5",800000}, {"7e5",700000}, {"6e5",600000}, {"5e5",500000},
        {"4e5",400000}, {"3e5",300000}, {"2e5",200000}, {"1e5",100000}
    };
    vector<pair<string, array<int,4>>> ordArrs = {
        {"[3,t=1,5,2]", {3,1,5,2}},
        {"[3,2,t=1,5]", {3,2,1,5}},
    };

    int global_best_payload = 1472; // beat 1867 -> target <= 1471 (<= 1866)!
    long long total_tested = 0;

    for (int ai = 0; ai < 12; ai++) {
        string ord = ranked[ai].second;
        for (auto& [ordArrStr, orders] : ordArrs) {
            auto td = build_trace(ord, orders, 2);
            int nk = td.nk, nr = td.rows.size();
            vector<array<array<double,8>,8>> ptab(nr);
            for (int r = 0; r < nr; r++)
                for (int i = 0; i < 8; i++)
                    for (int lv = 0; lv < 8; lv++)
                        ptab[r][i][lv] = pow(td.rows[r].c0c1[i], Lvals[lv]);

            vector<double> w(nk, 0.0), g(nk), H(nk * nk), step;
            for (int it = 0; it < 7; it++) {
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
            q[0] = 1; q[1] = 4;
            double bc = calc_bits(q);
            for (int pass = 0; pass < 5; pass++) {
                bool imp = false;
                for (int k = 2; k < nk; k++) {
                    int oq = q[k];
                    for (int d : {-2,-1,1,2}) {
                        int ni = oq + d; if (ni < 0 || ni >= 8) continue;
                        q[k] = ni; double c = calc_bits(q);
                        if (c < bc - 1e-9) { bc = c; oq = ni; imp = true; }
                        else q[k] = oq;
                    }
                }
                if (!imp) break;
            }
            // Pairwise CD!
            for (int a = 2; a < nk; a++) for (int b = a + 1; b < nk; b++) {
                for (int da : {-1, 1}) for (int db : {-1, 1}) {
                    int xa = q[a] + da, xb = q[b] + db;
                    if (xa < 0 || xa >= 8 || xb < 0 || xb >= 8) continue;
                    int oa = q[a], ob = q[b]; q[a] = xa; q[b] = xb;
                    double c = calc_bits(q);
                    if (c < bc - 1e-9) bc = c;
                    else { q[a] = oa; q[b] = ob; }
                }
            }

            double lg142 = log2(142.0);
            vector<pair<double, pair<int,int>>> singles;
            for (int k = 2; k < nk; k++) {
                for (int d : {-1, 1}) {
                    int ni = q[k] + d; if (ni < 0 || ni >= 8) continue;
                    int oq = q[k]; q[k] = ni;
                    double dc = (calc_bits(q) - bc) / lg142;
                    q[k] = oq;
                    if (dc < 0.45) singles.push_back({dc, {k, ni}});
                }
            }
            sort(singles.begin(), singles.end());
            struct Pert { double dc; vector<pair<int,int>> mods; };
            vector<Pert> perts;
            perts.push_back({0.0, {}});
            for (auto& s : singles) perts.push_back({s.first, {s.second}});
            int ns = min((int)singles.size(), 28);
            for (int i = 0; i < ns; i++)
                for (int j = i + 1; j < ns; j++) {
                    if (singles[i].second.first == singles[j].second.first) continue;
                    double dc = singles[i].first + singles[j].first;
                    if (dc < 0.45) perts.push_back({dc, {singles[i].second, singles[j].second}});
                }
            int ns3 = min((int)singles.size(), 22);
            for (int i = 0; i < ns3; i++)
                for (int j = i + 1; j < ns3; j++) {
                    if (singles[i].second.first == singles[j].second.first) continue;
                    for (int k = j + 1; k < ns3; k++) {
                        int kk = singles[k].second.first;
                        if (kk == singles[i].second.first || kk == singles[j].second.first) continue;
                        double dc = singles[i].first + singles[j].first + singles[k].first;
                        if (dc < 0.42) perts.push_back({dc, {singles[i].second, singles[j].second, singles[k].second}});
                    }
                }
            int ns4 = min((int)singles.size(), 16);
            for (int i = 0; i < ns4; i++)
                for (int j = i + 1; j < ns4; j++) {
                    if (singles[i].second.first == singles[j].second.first) continue;
                    for (int k = j + 1; k < ns4; k++) {
                        int kk = singles[k].second.first;
                        if (kk == singles[i].second.first || kk == singles[j].second.first) continue;
                        for (int l = k + 1; l < ns4; l++) {
                            int kl = singles[l].second.first;
                            if (kl == singles[i].second.first || kl == singles[j].second.first || kl == kk) continue;
                            double dc = singles[i].first + singles[j].first + singles[k].first + singles[l].first;
                            if (dc < 0.38) perts.push_back({dc, {singles[i].second, singles[j].second, singles[k].second, singles[l].second}});
                        }
                    }
                }
            sort(perts.begin(), perts.end(), [](const Pert& a, const Pert& b){ return a.dc < b.dc; });
            size_t maxP = min(perts.size(), (size_t)1200);
            printf("  [%d] ...%s %s opt=%.2f perts=%zu\n", ai+1, ord.substr(21).c_str(), ordArrStr.c_str(), bc/lg142, maxP);
            fflush(stdout);

            vector<int> headDigits = {'*' + off - 1};
            #pragma omp parallel for schedule(dynamic, 32)
            for (size_t pi = 0; pi < maxP; pi++) {
                vector<int> q2 = q;
                for (auto& [k, ni] : perts[pi].mods) q2[k] = ni;
                vector<double> tp1(nr), itp1(nr);
                for (int r = 0; r < nr; r++) {
                    const auto& rw = td.rows[r].wid;
                    const auto& pt = ptab[r];
                    double t = pt[0][q2[rw[0]]] * pt[1][q2[rw[1]]] * pt[2][q2[rw[2]]] * pt[3][q2[rw[3]]]
                             * pt[4][q2[rw[4]]] * pt[5][q2[rw[5]]] * pt[6][q2[rw[6]]] * pt[7][q2[rw[7]]];
                    double v = t + 1.0; tp1[r] = v; itp1[r] = 1.0 / v;
                }
                for (auto& [thStr, TH] : ths) {
                    int cur_best;
                    #pragma omp atomic read
                    cur_best = global_best_payload;
                    auto er = range_encode_mega(td, q2, itp1, tp1, B, 2, TH, headDigits, cur_best - 1, false);
                    if (er.ok) {
                        #pragma omp critical
                        {
                            if (er.payload_bytes < global_best_payload) {
                                global_best_payload = er.payload_bytes;
                                string prog = render_prog(ord, ordArrStr, levStr, thStr, 2,
                                                          er.chS, er.chU, er.chD, er.chK, er.payload_utf8);
                                printf("  >>> NEW BEST! total=%zu (code=%zu + payload=%d, D=%d, tl=%d, Rfin=%u, th=%s, vars=%c,%c,%c,%c, ord=...%s, dc=+%.2f)\n",
                                       prog.size(), prog.size() - er.payload_bytes, er.payload_bytes, er.Dcnt, er.tl, er.Rfin,
                                       thStr.c_str(), er.chS, er.chU, er.chD, er.chK, ord.substr(21).c_str(), perts[pi].dc);
                                fflush(stdout);
                                ofstream fout("mega2_best_" + to_string(prog.size()) + ".js", ios::binary);
                                fout.write(prog.data(), prog.size());
                            }
                        }
                    }
                }
            }
            total_tested += maxP * ths.size();
        }
    }
    printf("Total encodings tested: %lld\n", total_tested);
    return 0;
}
