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
    vector<Event> head_evs; // events up to and including last WR
    int tail_start_row = 0; // first row after last WR (pure fused RN(8)+DEC!)
    vector<uint8_t> tail_bits;
    int nk = 0;
};

TraceData build_trace(const string& ord, array<int,4> orders, int i0_uval) {
    TraceData td;
    unordered_map<string, pair<double, double>> counts;
    counts.reserve(32768);
    int wmap[3][4][2][2]; memset(wmap, -1, sizeof(wmap));
    bool wseen[64] = {};
    vector<Event> evs;
    td.rows.reserve(22000); evs.reserve(50000);
    auto push_rn = [&]() {
        if (!evs.empty() && evs.back().type == 0) evs.back().arg++;
        else evs.push_back({0, 1});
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
                string ckey = (j >= vlen ? v : v.substr(vlen - j)) + to_string(j) + ks;
                auto it = counts.find(ckey);
                pair<double,double>* ptr = (it == counts.end()) ? &(counts[ckey] = {3.0, 1.0}) : &it->second;
                push_rn();
                int& wid = wmap[kt][oi][v_lt_s?1:0][not_vj?1:0];
                if (wid < 0) wid = td.nk++;
                if (!wseen[wid]) { wseen[wid] = true; evs.push_back({1, wid}); }
                row.wid[idx] = wid; row.c0c1[idx] = ptr->first / ptr->second;
                row.st[idx] = -log(row.c0c1[idx]);
                used[idx] = ptr; idx++;
            }
        }
        evs.push_back({2, ridx});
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
            if (l > 0) dfs(s + ord[l - 1], u + (l > 6 ? '1' : '0'));
            int has_more = 0;
            for (int k = l; k < 26; k++) if (PSET.count(s + ord[k])) { has_more = 1; break; }
            decide((~l) >> 3, s, u, has_more);
            if (!has_more) break;
        }
    };
    dfs("", to_string(i0_uval));

    // Split evs right after the DEC event of the last row that contained a WR event!
    int last_wr = -1;
    for (int i = 0; i < (int)evs.size(); i++) if (evs[i].type == 1) last_wr = i;
    int split_ev = last_wr + 1;
    while (split_ev < (int)evs.size() && evs[split_ev].type != 2) split_ev++;
    // Include that DEC event in head_evs
    td.head_evs.assign(evs.begin(), evs.begin() + split_ev + 1);
    td.tail_start_row = evs[split_ev].arg + 1;
    td.tail_bits.resize(td.rows.size());
    for (size_t i = 0; i < td.rows.size(); i++) td.tail_bits[i] = td.rows[i].bit;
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

static inline void add_carry(uint8_t* dg, int D, uint64_t carry, uint64_t& L_hi) {
    int pos = D - 1;
    while (carry > 0 && pos >= 0) {
        uint64_t s = dg[pos] + carry;
        dg[pos] = (uint8_t)(s % 142);
        carry = s / 142;
        pos--;
    }
    L_hi += carry;
}

EncRes range_encode_fused(
    const TraceData& td, const vector<int>& q,
    const vector<double>& inv_tp1, const vector<double>& tp1,
    int TH, int max_payload_bytes, bool exact_div = false
) {
    EncRes res;
    constexpr int B = 142, off = 15, dmin1 = 14, h0 = '*' + 14;
    uint8_t dg[2048];
    int D = 0;
    double Rd = 2.0;
    double frac_L = 0.0;
    uint64_t L_hi = 0;

    const Event* evp = td.head_evs.data();
    int nev = td.head_evs.size();
    const uint8_t* bits = td.tail_bits.data();
    const double* itp1 = inv_tp1.data();
    const double* tp1p = tp1.data();

    for (int ei = 0; ei < nev; ei++) {
        uint8_t ty = evp[ei].type;
        if (ty == 0) {
            if (Rd < TH) {
                int cnt = evp[ei].arg;
                do {
                    double nR = Rd * B;
                    if (nR >= 2147483648.0) return res;
                    Rd = nR;
                    double nf = frac_L * B;
                    uint64_t c = (uint64_t)floor(nf);
                    frac_L = nf - c;
                    dg[D++] = 0;
                    if (c) add_carry(dg, D, c, L_hi);
                } while (--cnt > 0 && Rd < TH);
            }
        } else if (ty == 2) {
            int ridx = evp[ei].arg;
            uint32_t y = exact_div ? (uint32_t)(Rd / tp1p[ridx]) : (uint32_t)(Rd * itp1[ridx]);
            if (y < 1 || (double)y >= Rd) return res;
            if (bits[ridx]) Rd = (double)y;
            else { Rd -= (double)y; add_carry(dg, D, y, L_hi); }
        } else {
            Rd /= 8.0; if (Rd < 1.0) return res;
            double add = (double)q[evp[ei].arg] * Rd;
            uint64_t iadd = (uint64_t)floor(add);
            frac_L += (add - (double)iadd);
            if (frac_L >= 1.0) { iadd++; frac_L -= 1.0; }
            if (iadd) add_carry(dg, D, iadd, L_hi);
        }
    }
    // Note: if Rd has a fractional part when entering tail, handle until first b==1
    int tail_r = td.tail_start_row;
    int nr = td.rows.size();
    while (tail_r < nr && (Rd != floor(Rd) || frac_L != 0.0)) {
        if (Rd < TH) {
            int cnt = 8;
            do {
                double nR = Rd * B;
                if (nR >= 2147483648.0) return res;
                Rd = nR;
                double nf = frac_L * B;
                uint64_t c = (uint64_t)floor(nf);
                frac_L = nf - c;
                dg[D++] = 0;
                if (c) add_carry(dg, D, c, L_hi);
            } while (--cnt > 0 && Rd < TH);
        }
        uint32_t y = exact_div ? (uint32_t)(Rd / tp1p[tail_r]) : (uint32_t)(Rd * itp1[tail_r]);
        if (y < 1 || (double)y >= Rd) return res;
        if (bits[tail_r]) Rd = (double)y;
        else { Rd -= (double)y; add_carry(dg, D, y, L_hi); }
        tail_r++;
    }
    uint32_t R = (uint32_t)Rd;

    // Ultra-tight fused loop for all remaining rows (zero event dispatch overhead!)
    if (!exact_div) {
        for (int r = tail_r; r < nr; r++) {
            if (__builtin_expect((int)R < TH, 0)) {
                int cnt = 8;
                do {
                    uint64_t nR = (uint64_t)R * B;
                    if (nR >= (1ULL << 31)) return res;
                    R = (uint32_t)nR;
                    dg[D++] = 0;
                } while (--cnt > 0 && (int)R < TH);
            }
            uint32_t y = (uint32_t)(R * itp1[r]);
            if (__builtin_expect(y < 1 || y >= R, 0)) return res;
            if (bits[r]) R = y;
            else { R -= y; add_carry(dg, D, y, L_hi); }
        }
    } else {
        for (int r = tail_r; r < nr; r++) {
            if ((int)R < TH) {
                int cnt = 8;
                do {
                    uint64_t nR = (uint64_t)R * B;
                    if (nR >= (1ULL << 31)) return res;
                    R = (uint32_t)nR;
                    dg[D++] = 0;
                } while (--cnt > 0 && (int)R < TH);
            }
            uint32_t y = (uint32_t)(R / tp1p[r]);
            if (y < 1 || y >= R) return res;
            if (bits[r]) R = y;
            else { R -= y; add_carry(dg, D, y, L_hi); }
        }
    }

    if (L_hi > 0) return res;
    if (D - 1 - 11 > max_payload_bytes) return res;

    uint8_t dg_end[2048];
    memcpy(dg_end, dg, D);
    uint64_t end_hi = L_hi;
    add_carry(dg_end, D, R, end_hi);

    // HEAD="*" (hlen=1, h0=56)
    uint8_t intLo[2048], intHi[2048];
    bool end_hi_gt = (end_hi > 0);
    if (dg[0] > h0) return res;
    if (dg[0] < h0) { intLo[0] = h0; memset(intLo + 1, 0, D - 1); }
    else memcpy(intLo, dg, D);

    int cmpHi = end_hi_gt ? 1 : (dg_end[0] < h0 ? -1 : (dg_end[0] > h0 ? 1 : 0));
    if (cmpHi == 0) {
        bool allz = true; for (int i = 1; i < D; i++) if (dg_end[i] != 0) { allz = false; break; }
        if (allz) cmpHi = -1;
    }
    if (cmpHi < 0) return res;
    if (cmpHi > 0) { intHi[0] = h0 + 1; memset(intHi + 1, 0, D - 1); end_hi_gt = false; }
    else { memcpy(intHi, dg_end, D); end_hi_gt = false; }

    int min_tl = max(0, D - 1 - max_payload_bytes);
    uint8_t V[2048];
    for (int tl = 11; tl >= min_tl; tl--) {
        char chS, chU, chD, chK;
        if (!find_tail_in_interval(intLo, intHi, end_hi_gt, D, B, off, tl, V, chS, chU, chD, chK)) continue;
        vector<int> cps; cps.reserve(D);
        bool pok = true;
        for (int j = D - tl - 1; j >= 1;) {
            int d = V[j--];
            if (d >= dmin1) cps.push_back(d - dmin1);
            else {
                if (j < 1) { pok = false; break; }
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
        if (!exact_div) return range_encode_fused(td, q, inv_tp1, tp1, TH, max_payload_bytes, true);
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

string render_prog(const string& ord, const string& ordArrStr, const string& levStr, const string& thStr,
                   char chS, char chU, char chD, char chK, const string& payload) {
    string s = "F=(/*DATA*/@S,@U,@D=@K=>" + ordArrStr +
        ".flatMap(j=>[@S,@U].map(v=>(c=F[c=v.slice(-j)+j+@K]=F[c]||[3,1],R<" + thStr +
        "&&(R*=B=142,h=h/B|0||(F+0).charCodeAt(i++)+15,X=X*B+--h%B),t*=(c[0]/c[1])**(F[m=[@K/0,j,v<@S,!v[j]]]=F[m]||" +
        levStr + "),c))).map(c=>c[+b]+=6,R=(b=X<(y=R/++t|0))?y:(X-=y,R-y))|b)=>[...'_" + ord +
        "'].some((a,l)=>@D(l)&&!@D(~l>>3,l?F(@S+a,@U+ +(l>6)):console.log(@S)));F(X=h='',[R=i=2])";
    auto rep = [&](const string& pat, char ch) {
        size_t pos; while ((pos = s.find(pat)) != string::npos) s.replace(pos, pat.size(), 1, ch);
    };
    rep("@S", chS); rep("@U", chU); rep("@D", chD); rep("@K", chK);
    s.replace(s.find("DATA"), 4, payload);
    return s;
}

int main() {
    load_words("/Users/senokay/Works/git/golfhorse/ten-hundred/ten-hundred.txt"); double TLIM=atof(getenv("TL")?getenv("TL"):"115"); size_t OFF=atol(getenv("OFF")?getenv("OFF"):"0"); double DCX=atof(getenv("DCX")?getenv("DCX"):"0"); size_t NP=atol(getenv("NP")?getenv("NP"):"12000");
    init_idents(15);

    double Lvals[8]; for (int i = 0; i < 8; i++) Lvals[i] = 0.6 - i / 7.0;
    string levStr = ".6-(X-(X%=R/=8))/R/7";

    // Build 100 ultra-low-cost alphabets (all combinations of top prefixes & tails)
    vector<pair<string, array<int,4>>> cfgs = {
        {"oeiauyrlhntspgwcmdkfbvjxzq", {3,1,2,5}},
        {"oeiauyrlhntspwgcmdkfbvjxzq", {3,1,2,5}},
        {"eoiauyrlhntspgwcmdkfbvjxzq", {3,1,2,5}},
        {"oieauyrlhntspgwcmdkfbvjxzq", {3,1,2,5}},
        {"oeaiuyrlhntspgwcmdkfbvjxzq", {3,1,2,5}},
        {"oeiuayrlhntspgwcmdkfbvjxzq", {3,1,2,5}},
        {"oeiayurlhntspgwcmdkfbvjxzq", {3,1,2,5}},
        {"oeiauylrhntspgwcmdkfbvjxzq", {3,1,2,5}},
        {"oeiauyrhlntspgwcmdkfbvjxzq", {3,1,2,5}},
        {"oeiauyrlnhtspgwcmdkfbvjxzq", {3,1,2,5}},
        {"oeiauyrlhtnspgwcmdkfbvjxzq", {3,1,2,5}},
        {"oeiauyrlhnstpgwcmdkfbvjxzq", {3,1,2,5}},
        {"oeiauyrlhntpsgwcmdkfbvjxzq", {3,1,2,5}},
        {"oeiauyrlhntsgpwcmdkfbvjxzq", {3,1,2,5}},
        {"oeiauyrlhntspgcwmdkfbvjxzq", {3,1,2,5}},
        {"oeiauyrlhntspgwmcdkfbvjxzq", {3,1,2,5}},
        {"oeiauyrlhntspgwcdmkfbvjxzq", {3,1,2,5}},
        {"oeiauyrlhntspgwcmkdfbvjxzq", {3,1,2,5}},
        {"oeiauyrlhntspgwcmdfkbvjxzq", {3,1,2,5}},
        {"oeiauyrlhntspgwcmdkbfvjxzq", {3,1,2,5}},
        {"oeiauyrlhntspgwcmdkfvbjxzq", {3,1,2,5}},
        {"oeiauyrlhntspgwcmdkfbjvxzq", {3,1,2,5}},
        {"oeiauyrlhntspgwcmdkfbvxjzq", {3,1,2,5}},
        {"oeiauyrlhntspgwcmdkfbvjzxq", {3,1,2,5}},
        {"oeiauyrlhntspgwcmdkfbvjxqz", {3,1,2,5}},
        {"oeiauyrlhntspgwcmdkfbxjvzq", {3,1,2,5}},
        {"oeiauyrlhntspgwcmdkfbvzxjq", {3,1,2,5}},
        {"oeiauyrlhntspgwcmdkfbvjqzx", {3,1,2,5}},
        {"eoiauyrlhntspwgcmdkfbvjxzq", {3,1,2,5}},
        {"oieauyrlhntspwgcmdkfbvjxzq", {3,1,2,5}},
        {"oeaiuyrlhntspwgcmdkfbvjxzq", {3,1,2,5}},
        {"oeiuayrlhntspwgcmdkfbvjxzq", {3,1,2,5}},
        {"oeiayurlhntspwgcmdkfbvjxzq", {3,1,2,5}},
        {"oeiauylrhntspwgcmdkfbvjxzq", {3,1,2,5}},
        {"oeiauyrhlntspwgcmdkfbvjxzq", {3,1,2,5}},
        {"oeiauyrlnhtspwgcmdkfbvjxzq", {3,1,2,5}},
        {"oeiauyrlhtnspwgcmdkfbvjxzq", {3,1,2,5}},
        {"oeiauyrlhnstpwgcmdkfbvjxzq", {3,1,2,5}},
        {"oeiauyrlhntpswgcmdkfbvjxzq", {3,1,2,5}},
        {"oeiauyrlhntswpgcmdkfbvjxzq", {3,1,2,5}},
        {"oeiauyrlhntspwcgmdkfbvjxzq", {3,1,2,5}},
        {"oeiauyrlhntspwgmcdkfbvjxzq", {3,1,2,5}},
        {"oeiauyrlhntspwgcdmkfbvjxzq", {3,1,2,5}},
        {"oeiauyrlhntspwgcmkdfbvjxzq", {3,1,2,5}},
        {"oeiauyrlhntspwgcmdfkbvjxzq", {3,1,2,5}},
        {"oeiauyrlhntspwgcmdkbfvjxzq", {3,1,2,5}},
        {"oeiauyrlhntspwgcmdkfvbjxzq", {3,1,2,5}},
        {"oeiauyrlhntspwgcmdkfbjvxzq", {3,1,2,5}},
        {"oeiauyrlhntspwgcmdkfbvxjzq", {3,1,2,5}},
        {"oeiauyrlhntspwgcmdkfbvjzxq", {3,1,2,5}},
        {"oeiauyrlhntspwgcmdkfbvjxqz", {3,1,2,5}},
        {"oeiauyrlhntspwgcmdkfbxjvzq", {3,1,2,5}},
        {"oeiauyrlhntspwgcmdkfbvzxjq", {3,1,2,5}},
        {"oeiauyrlhntspwgcmdkfbvjqzx", {3,1,2,5}},
    };

    { string b=getenv("EXB")?getenv("EXB"):"oeiauyrlhntspgwcmdkfbvjxzq"; vector<pair<string, array<int,4>>> ex; ex.push_back({b,{3,1,2,5}});
      for(int i=0;i+1<26;i++){ if(i==5) continue; string c=b; swap(c[i],c[i+1]); ex.push_back({c,{3,1,2,5}}); }
      if(getenv("EXONLY")) cfgs=ex; else cfgs.insert(cfgs.begin(),ex.begin(),ex.end());
      if(getenv("ONLY")) cfgs={{getenv("ONLY"),{3,1,2,5}}}; }
    vector<pair<string,int>> ths = {
        {"2e6",2000000}, {"1e6",1000000},
        {"9e5",900000}, {"8e5",800000}, {"7e5",700000}, {"6e5",600000}, {"5e5",500000},
        {"4e5",400000}, {"3e5",300000}, {"2e5",200000}, {"1e5",100000},
        {"9e4",90000}, {"8e4",80000}, {"7e4",70000}, {"6e4",60000}, {"5e4",50000}
    };

    int global_best_payload = atoi(getenv("GB")?getenv("GB"):"1471"); // target <= 1471 (<= 1866)!
    long long total_tested = 0;
    auto t_start = chrono::steady_clock::now();

    for (size_t ai = 0; ai < cfgs.size(); ai++) {
        string ord = cfgs[ai].first;
        array<int,4> orders = cfgs[ai].second;
        string ordArrStr = (orders[2] == 2) ? "[3,t=1,2,5]" : "[3,t=1,5,2]";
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
        q[0] = 1; q[1] = 4; q[2] = 6;
        double bc = calc_bits(q);
        for (int pass = 0; pass < 4; pass++) {
            bool imp = false;
            for (int k = 3; k < nk; k++) {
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
        for (int a = 3; a < nk; a++) for (int b = a + 1; b < nk; b++) {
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
        if (bc / lg142 > atof(getenv("BCMAX")?getenv("BCMAX"):"1454.58")) continue;

        vector<pair<double, pair<int,int>>> singles;
        for (int k = 3; k < nk; k++) {
            for (int d : {-1, 1}) {
                int ni = q[k] + d; if (ni < 0 || ni >= 8) continue;
                int oq = q[k]; q[k] = ni;
                double dc = (calc_bits(q) - bc) / lg142;
                q[k] = oq;
                if (dc < 0.75+DCX) singles.push_back({dc, {k, ni}});
            }
        }
        sort(singles.begin(), singles.end());
        struct Pert { double dc; vector<pair<int,int>> mods; };
        vector<Pert> perts;
        perts.push_back({0.0, {}});
        for (auto& s : singles) perts.push_back({s.first, {s.second}});
        int ns = min((int)singles.size(), 36);
        for (int i = 0; i < ns; i++)
            for (int j = i + 1; j < ns; j++) {
                if (singles[i].second.first == singles[j].second.first) continue;
                double dc = singles[i].first + singles[j].first;
                if (dc < 0.68+DCX) perts.push_back({dc, {singles[i].second, singles[j].second}});
            }
        int ns3 = min((int)singles.size(), 32);
        for (int i = 0; i < ns3; i++)
            for (int j = i + 1; j < ns3; j++) {
                if (singles[i].second.first == singles[j].second.first) continue;
                for (int k = j + 1; k < ns3; k++) {
                    int kk = singles[k].second.first;
                    if (kk == singles[i].second.first || kk == singles[j].second.first) continue;
                    double dc = singles[i].first + singles[j].first + singles[k].first;
                    if (dc < 0.65+DCX) perts.push_back({dc, {singles[i].second, singles[j].second, singles[k].second}});
                }
            }
        int ns4 = min((int)singles.size(), 24);
        for (int i = 0; i < ns4; i++)
            for (int j = i + 1; j < ns4; j++) {
                if (singles[i].second.first == singles[j].second.first) continue;
                for (int k = j + 1; k < ns4; k++) {
                    int kk = singles[k].second.first;
                    if (kk == singles[i].second.first || kk == singles[j].second.first) continue;
                    for (int m = k + 1; m < ns4; m++) {
                        int km = singles[m].second.first;
                        if (km == singles[i].second.first || km == singles[j].second.first || km == kk) continue;
                        double dc = singles[i].first + singles[j].first + singles[k].first + singles[m].first;
                        if (dc < 0.62+DCX) perts.push_back({dc, {singles[i].second, singles[j].second, singles[k].second, singles[m].second}});
                    }
                }
            }
        sort(perts.begin(), perts.end(), [](const Pert& a, const Pert& b){ return a.dc < b.dc; });
                int ns5 = min((int)singles.size(), 18);
        for (int i = 0; i < ns5; i++)
            for (int j = i + 1; j < ns5; j++) {
                if (singles[i].second.first == singles[j].second.first) continue;
                for (int k = j + 1; k < ns5; k++) {
                    int kk = singles[k].second.first;
                    if (kk == singles[i].second.first || kk == singles[j].second.first) continue;
                    for (int m = k + 1; m < ns5; m++) {
                        int km = singles[m].second.first;
                        if (km == singles[i].second.first || km == singles[j].second.first || km == kk) continue;
                        for (int n = m + 1; n < ns5; n++) {
                            int kn = singles[n].second.first;
                            if (kn == singles[i].second.first || kn == singles[j].second.first || kn == kk || kn == km) continue;
                            double dc = singles[i].first + singles[j].first + singles[k].first + singles[m].first + singles[n].first;
                            if (dc < 0.60+DCX) perts.push_back({dc, {singles[i].second, singles[j].second, singles[k].second, singles[m].second, singles[n].second}});
                        }
                    }
                }
            }
        sort(perts.begin(), perts.end(), [](const Pert& a, const Pert& b){ return a.dc < b.dc; });
        size_t maxP = min(perts.size(), OFF+NP); if (maxP<=OFF) continue;
        printf("Alphabet %zu (%s): bc=%.3f B, generated %zu perts (testing %zu)\n", ai+1, ord.c_str(), bc/lg142, perts.size(), maxP);
        fflush(stdout);

        #pragma omp parallel for schedule(dynamic, 16)
        for (size_t pi = OFF; pi < maxP; pi++) {
            int gb_chk;
#pragma omp atomic read
            gb_chk = global_best_payload;
            if (gb_chk <= 1469) continue;
            if ((pi & 255) == 0 && chrono::duration<double>(chrono::steady_clock::now() - t_start).count() > TLIM) continue;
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
                auto er = range_encode_fused(td, q2, itp1, tp1, TH, cur_best - 1, false);
                if (er.ok) {
                    er = range_encode_fused(td, q2, itp1, tp1, TH, cur_best - 1, true);
                }
                if (er.ok) {
                    #pragma omp critical
                    {
                        if (er.payload_bytes < global_best_payload) {
                            global_best_payload = er.payload_bytes;
                            string prog = render_prog(ord, ordArrStr, levStr, thStr,
                                                      er.chS, er.chU, er.chD, er.chK, er.payload_utf8);
                            printf("  >>> NEW BEST! total=%zu (code=%zu + payload=%d, D=%d, tl=%d, Rfin=%u, th=%s, vars=%c,%c,%c,%c, ord=%s, dc=+%.2f)\n",
                                   prog.size(), prog.size() - er.payload_bytes, er.payload_bytes, er.Dcnt, er.tl, er.Rfin,
                                   thStr.c_str(), er.chS, er.chU, er.chD, er.chK, ord.c_str(), perts[pi].dc);
                            fflush(stdout);
                            ofstream fout(string(getenv("OUTP")?getenv("OUTP"):"")+"fused_best_" + to_string(prog.size()) + ".js", ios::binary);
                            fout.write(prog.data(), prog.size());
                        }
                    }
                }
            }
        }
        total_tested += (maxP-OFF) * ths.size();
        double elapsed = chrono::duration<double>(chrono::steady_clock::now() - t_start).count();
        if (true) {
            printf("Progress: %zu/%zu alphabets, %lld encodings tested (%.0f/sec, %.1fs)\n",
                   ai+1, cfgs.size(), total_tested, total_tested/elapsed, elapsed);
            fflush(stdout);
        }
        if (elapsed > TLIM) break;
    }
    double elapsed = chrono::duration<double>(chrono::steady_clock::now() - t_start).count();
    printf("DONE: %lld encodings tested in %.1fs (%.0f/sec)\n", total_tested, elapsed, total_tested/elapsed);
    return 0;
}
