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
struct TraceData {
    vector<Row> rows;
    vector<Event> evs;
    int nk = 0;
};

TraceData build_trace(const string& ord, array<int,4> orders, int i0_uval) {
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
                pair<double,double>* ptr = (it == counts.end()) ? &(counts[ckey] = {3.0, 1.0}) : &it->second;
                td.evs.push_back({0, 0});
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
        for (int i = 0; i < 8; i++) {
            if (bit) used[i]->second += 6.0;
            else used[i]->first += 6.0;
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

string to_utf8(const vector<int>& cps) {
    string out; out.reserve(cps.size() * 2);
    for (int c : cps) {
        if (c < 128) out.push_back((char)c);
        else { out.push_back((char)(0xC0 | (c >> 6))); out.push_back((char)(0x80 | (c & 0x3F))); }
    }
    return out;
}

// Allowed 1-char JS identifiers that do NOT collide with {F, B, R, X, h, i, t, c, m, b, y, j, v, a, l}
// Notice: in `*/<S>,<U>,<D>=<K>=>`, S, U, D, K must be pairwise distinct and not in used set!
// Note: K can actually be 'a' or 'l' too, but keeping all 4 in the 39-char safe pool is super clean!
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

// Backtracking search over tail digits [D-tl .. D-1] inside [intLo, intHi) for pattern:
// idx 0: '*', 1: '/', 2: S (ident), 3: ',', 4: U (ident!=S), 5: ',', 6: D (ident!=S,U), 7: '=', 8: K (ident!=S,U,D), 9: '=', 10: '>'
bool find_tail_in_interval(
    const uint8_t* intLo, const uint8_t* intHi, bool end_hi_gt, int D, int B, int off, int tl,
    uint8_t* outV, char& chS, char& chU, char& chD, char& chK
) {
    int fixed[11] = {
        '*' + off - 1, '/' + off - 1, -1, ',' + off - 1, -1, ',' + off - 1, -1, '=' + off - 1, -1, '=' + off - 1, '>' + off - 1
    };
    // We need V in [intLo, intHi) with V[D-tl + k] matching fixed[k] (or distinct safe ident if -1).
    // Notice V[0 .. D-tl-1] can be either intLo[0..D-tl-1] or intLo[0..D-tl-1] + 1 (if intHi > intLo at prefix)!
    // Specifically, compare intLo[0..D-tl-1] vs intHi[0..D-tl-1]
    int pfx = D - tl;
    int cmp = 0;
    if (end_hi_gt) cmp = -1;
    else {
        for (int i = 0; i < pfx; i++) if (intLo[i] != intHi[i]) { cmp = (intLo[i] < intHi[i] ? -1 : 1); break; }
    }
    if (cmp > 0) return false;

    // Recursive digit matcher over k = 0..tl-1 with tightLo and tightHi bounds!
    uint8_t chosen[12];
    char used_id[4]; int n_used = 0;

    function<bool(int, bool, bool)> dfs = [&](int k, bool tLo, bool tHi) -> bool {
        if (k == tl) {
            // Strict upper bound: V < intHi, so cannot be tightHi at the end!
            return !tHi;
        }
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

    // Case 1: prefix == intLo[0..pfx-1]
    bool same_pfx = (cmp == 0);
    if (dfs(0, true, same_pfx)) {
        memcpy(outV, intLo, pfx);
        memcpy(outV + pfx, chosen, tl);
    } else if (!same_pfx) {
        // Case 2: prefix == intLo[0..pfx-1] + 1 (if strictly <= intHi[0..pfx-1])
        uint8_t pfx1[2048];
        memcpy(pfx1, intLo, pfx);
        int c = 1;
        for (int i = pfx - 1; i >= 0 && c; i--) { int s = pfx1[i] + c; pfx1[i] = s % B; c = s / B; }
        if (c > 0) return false;
        int cmp1 = 0;
        if (end_hi_gt) cmp1 = -1;
        else {
            for (int i = 0; i < pfx; i++) if (pfx1[i] != intHi[i]) { cmp1 = (pfx1[i] < intHi[i] ? -1 : 1); break; }
        }
        if (cmp1 > 0) return false;
        n_used = 0;
        if (!dfs(0, false, cmp1 == 0)) return false;
        memcpy(outV, pfx1, pfx);
        memcpy(outV + pfx, chosen, tl);
    } else {
        return false;
    }

    // Assign chS, chU, chD, chK (default unused ones to distinct safe idents)
    chS = (tl > 2) ? digit_to_char[chosen[2]] : 0;
    chU = (tl > 4) ? digit_to_char[chosen[4]] : 0;
    chD = (tl > 6) ? digit_to_char[chosen[6]] : 0;
    chK = (tl > 8) ? digit_to_char[chosen[8]] : 0;
    auto pick_free = [&]() {
        for (char ch : SAFE_IDENTS)
            if (ch != chS && ch != chU && ch != chD && ch != chK) return ch;
        return 'Z';
    };
    if (!chS) chS = pick_free();
    if (!chU) chU = pick_free();
    if (!chD) chD = pick_free();
    if (!chK) chK = pick_free();
    return true;
}

EncRes range_encode_rename(
    const TraceData& td,
    const vector<int>& q,
    const vector<double>& t_plus_1,
    int B, int R0, int TH,
    const vector<int>& headDigits,
    int max_payload_bytes
) {
    EncRes res;
    int off = B - 127, dmin1 = off - 1;
    uint8_t dg[2048];
    int D = 0;
    uint32_t R = R0;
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

    const Event* evp = td.evs.data();
    int nev = td.evs.size();
    const Row* rowp = td.rows.data();
    const double* tp1 = t_plus_1.data();

    for (int ei = 0; ei < nev; ei++) {
        uint8_t ty = evp[ei].type;
        if (ty == 0) {
            if ((int)R < TH) {
                uint64_t nR = (uint64_t)R * B;
                if (nR >= (1ULL << 31)) return res;
                R = (uint32_t)nR;
                dg[D++] = 0;
            }
        } else if (ty == 1) {
            R >>= 3; if (R < 1) return res;
            add_L((uint32_t)q[evp[ei].arg] * R);
        } else {
            int ridx = evp[ei].arg;
            uint32_t y = (uint32_t)(R / tp1[ridx]);
            if (y < 1 || y >= R) return res;
            if (rowp[ridx].bit) R = y;
            else { add_L(y); R -= y; }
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
            memset(intLo + hlen, 0, D - hlen);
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
            memset(intHi + hlen, 0, D - hlen);
            int c2 = 1;
            for (int i = hlen - 1; i >= 0 && c2; i--) { int s = intHi[i] + c2; intHi[i] = s % B; c2 = s / B; }
            end_hi_gt = (c2 > 0);
        } else { memcpy(intHi, dg_end, D); end_hi_gt = false; }
    }

    // Try tl from 11 down to (D - hlen - max_payload_bytes)
    int min_tl = max(0, D - hlen - max_payload_bytes);
    uint8_t V[2048];
    for (int tl = 11; tl >= min_tl; tl--) {
        char chS, chU, chD, chK;
        if (!find_tail_in_interval(intLo, intHi, end_hi_gt, D, B, off, tl, V, chS, chU, chD, chK)) continue;
        // Pack V[hlen .. D - tl - 1]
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

string render_prog(const string& ordArrStr, const string& levStr, const string& thStr, int i0,
                   char chS, char chU, char chD, char chK, const string& payload) {
    // Template with .some(...) (395 bytes code!) and placeholders @S @U @D @K
    string s = "F=(/*DATA*/@S,@U,@D=@K=>" + ordArrStr +
        ".flatMap(j=>[@S,@U].map(v=>(c=F[c=@K+v.slice(-j)+j]=F[c]||[3,1],R<" + thStr +
        "&&(R*=B=142,h=h/B|0||(F+0).charCodeAt(i++)+15,X=X*B+--h%B),t*=(c[0]/c[1])**(F[m=[@K/0,j,v<@S,!v[j]]]=F[m]||" +
        levStr + "),c))).map(c=>c[+b]+=6,R=(b=X<(y=R/++t|0))?y:(X-=y,R-y))|b)=>[...'_oeiauyrlhntspgwcmdkfbvzxjq'].some((a,l)=>@D(l)&&!@D(~l>>3,l?F(@S+a,@U+ +(l<7)):console.log(@S)));F(X=h='',[R=i=" + to_string(i0) + "])";
    auto rep = [&](const string& pat, char ch) {
        size_t pos;
        while ((pos = s.find(pat)) != string::npos) s.replace(pos, pat.size(), 1, ch);
    };
    rep("@S", chS); rep("@U", chU); rep("@D", chD); rep("@K", chK);
    s.replace(s.find("DATA"), 4, payload);
    return s;
}

int main() {
    load_words("../golfhorse_extracted/golfhorse-8e58fdfe323bf16f5c4533982f69aded89319fb1/ten-hundred/ten-hundred.txt");
    string ord = "oeiauyrlhntspgwcmdkfbvzxjq";
    int B = 142, off = 15;
    init_idents(off);
    printf("Safe 1-char idents (%zu): %s\n", SAFE_IDENTS.size(), SAFE_IDENTS.c_str());

    struct Job {
        int R0, i0;
        string levStr;
        bool revLev;
        string ordArrStr;
        array<int,4> orders;
    };
    vector<Job> jobs = {
        {2, 2, ".6-(X-(X%=R>>=3))/R/7", true,  "[3,t=1,5,2]", {3,1,5,2}},
        {2, 2, ".6-(X-(X%=R>>=3))/R/7", true,  "[3,2,t=1,5]", {3,2,1,5}},
        {2, 2, "(X-(X%=R>>=3))/R/7-.4", false, "[t=1,2,3,5]", {1,2,3,5}},
        {3, 3, "(X-(X%=R>>=3))/R/7-.4", false, "[t=1,2,3,5]", {1,2,3,5}},
    };

    // 29 valid 3-char thresholds!
    vector<pair<string,int>> ths = {
        {"1e7",10000000}, {"9e6",9000000}, {"8e6",8000000}, {"7e6",7000000}, {"6e6",6000000},
        {"5e6",5000000}, {"4e6",4000000}, {"3e6",3000000}, {"2e6",2000000}, {"1e6",1000000},
        {"9e5",900000}, {"8e5",800000}, {"7e5",700000}, {"6e5",600000}, {"5e5",500000},
        {"4e5",400000}, {"3e5",300000}, {"2e5",200000}, {"1e5",100000},
        {"6**9",10077696}, {"7**8",5764801}, {"9**7",4782969}, {"8**7",2097152},
        {"5**9",1953125}, {"6**8",1679616}, {"7**7",823543}, {"9**6",531441}, {"5**8",390625}
    };
    // Filter to strictly <= 3 chars!
    vector<pair<string,int>> ths3;
    for (auto& p : ths) if (p.first.size() <= 3) ths3.push_back(p);

    int global_best_payload = 1473; // start at 1473 -> immediately find 1470, 1469, 1468!

    for (auto& job : jobs) {
        double Lvals[8];
        for (int i = 0; i < 8; i++) Lvals[i] = job.revLev ? (0.6 - i / 7.0) : (i / 7.0 - 0.4);
        auto td = build_trace(ord, job.orders, job.i0);
        int nk = td.nk, nr = td.rows.size();

        vector<array<array<double,8>,8>> ptab(nr);
        for (int r = 0; r < nr; r++)
            for (int i = 0; i < 8; i++)
                for (int lv = 0; lv < 8; lv++)
                    ptab[r][i][lv] = pow(td.rows[r].c0c1[i], Lvals[lv]);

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
        int locked = (job.i0 == 2 ? 2 : 1);
        if (job.i0 == 2) { q[0] = 1; q[1] = 4; }
        else if (q[0] > 2) q[0] = 2;

        double bc = calc_bits(q);
        for (int pass = 0; pass < 6; pass++) {
            bool imp = false;
            for (int k = locked; k < nk; k++) {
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
        for (int pass = 0; pass < 2; pass++) {
            bool imp = false;
            for (int a = locked; a < nk; a++) for (int b = a + 1; b < nk; b++) {
                for (int da : {-1, 1}) for (int db : {-1, 1}) {
                    int xa = q[a] + da, xb = q[b] + db;
                    if (xa < 0 || xa >= 8 || xb < 0 || xb >= 8) continue;
                    int oa = q[a], ob = q[b]; q[a] = xa; q[b] = xb;
                    double c = calc_bits(q);
                    if (c < bc - 1e-9) { bc = c; imp = true; }
                    else { q[a] = oa; q[b] = ob; }
                }
            }
            if (!imp) break;
        }

        double lg142 = log2(142.0);
        printf("\n=== JOB R=i=%d %s %s: opt=%.2f + side=%.2f = %.2f ===\n",
               job.i0, job.revLev?".6-m/7":"m/7-.4", job.ordArrStr.c_str(),
               bc/lg142, nk*3.0/lg142, (bc+nk*3.0)/lg142);
        fflush(stdout);

        vector<int> headDigits;
        if (job.i0 == 2) headDigits = {'*' + off - 1};

        vector<pair<double, pair<int,int>>> singles;
        for (int k = locked; k < nk; k++) {
            for (int d : {-1, 1}) {
                int ni = q[k] + d; if (ni < 0 || ni >= 8) continue;
                int oq = q[k]; q[k] = ni;
                double dc = (calc_bits(q) - bc) / lg142;
                q[k] = oq;
                if (dc < 0.7) singles.push_back({dc, {k, ni}});
            }
        }
        sort(singles.begin(), singles.end());

        struct Pert { double dc; vector<pair<int,int>> mods; };
        vector<Pert> perts;
        perts.push_back({0.0, {}});
        for (auto& s : singles) perts.push_back({s.first, {s.second}});
        int ns = min((int)singles.size(), 30);
        for (int i = 0; i < ns; i++)
            for (int j = i + 1; j < ns; j++) {
                if (singles[i].second.first == singles[j].second.first) continue;
                double dc = singles[i].first + singles[j].first;
                if (dc < 0.75) perts.push_back({dc, {singles[i].second, singles[j].second}});
            }
        int ns3 = min((int)singles.size(), 22);
        for (int i = 0; i < ns3; i++)
            for (int j = i + 1; j < ns3; j++) {
                if (singles[i].second.first == singles[j].second.first) continue;
                for (int k = j + 1; k < ns3; k++) {
                    if (singles[k].second.first == singles[i].second.first || singles[k].second.first == singles[j].second.first) continue;
                    double dc = singles[i].first + singles[j].first + singles[k].first;
                    if (dc < 0.70) perts.push_back({dc, {singles[i].second, singles[j].second, singles[k].second}});
                }
            }
        sort(perts.begin(), perts.end(), [](const Pert& a, const Pert& b){ return a.dc < b.dc; });
        size_t maxP = min(perts.size(), (size_t)2500);
        printf("  Testing %zu perts x %zu ths = %zu encodings (2 threads)...\n", maxP, ths3.size(), maxP * ths3.size());
        fflush(stdout);

        #pragma omp parallel for schedule(dynamic, 16)
        for (size_t pi = 0; pi < maxP; pi++) {
            vector<int> q2 = q;
            for (auto& [k, ni] : perts[pi].mods) q2[k] = ni;
            vector<double> tp1(nr);
            for (int r = 0; r < nr; r++) {
                double t = 1.0;
                const auto& rw = td.rows[r].wid;
                const auto& pt = ptab[r];
                t *= pt[0][q2[rw[0]]]; t *= pt[1][q2[rw[1]]];
                t *= pt[2][q2[rw[2]]]; t *= pt[3][q2[rw[3]]];
                t *= pt[4][q2[rw[4]]]; t *= pt[5][q2[rw[5]]];
                t *= pt[6][q2[rw[6]]]; t *= pt[7][q2[rw[7]]];
                tp1[r] = t + 1.0;
            }
            for (auto& [thStr, TH] : ths3) {
                int cur_best;
                #pragma omp atomic read
                cur_best = global_best_payload;

                auto er = range_encode_rename(td, q2, tp1, B, job.R0, TH, headDigits, cur_best - 1);
                if (er.ok) {
                    #pragma omp critical
                    {
                        if (er.payload_bytes < global_best_payload) {
                            global_best_payload = er.payload_bytes;
                            string prog = render_prog(job.ordArrStr, job.levStr, thStr, job.i0,
                                                      er.chS, er.chU, er.chD, er.chK, er.payload_utf8);
                            printf("  >>> NEW BEST! total=%zu (code=%zu + payload=%d, D=%d, tl=%d, Rfin=%u, th=%s, vars=%c,%c,%c,%c, dc=+%.2f)\n",
                                   prog.size(), prog.size() - er.payload_bytes, er.payload_bytes, er.Dcnt, er.tl, er.Rfin,
                                   thStr.c_str(), er.chS, er.chU, er.chD, er.chK, perts[pi].dc);
                            fflush(stdout);
                            ofstream fout("rename_best_" + to_string(prog.size()) + ".js", ios::binary);
                            fout.write(prog.data(), prog.size());
                        }
                    }
                }
            }
        }
    }
    return 0;
}
