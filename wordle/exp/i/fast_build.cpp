#include <iostream>
#include <fstream>
#include <iomanip>
#include <vector>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <functional>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <algorithm>
#include <thread>
#include <atomic>
#include <mutex>
using namespace std;

// Ultra-fast C++ exact range-encoder + holed-3-byte screener!
// Reads hits.json (or generates even more cheap R=i=1 hits directly!),
// computes exact JS Q[j] = 1 + t, runs exact base-144 range encoder for 9 thresholds x 2 offsets,
// and prints EVERY winning (hit, th, O) with exact payload byte length!

static vector<string> words;
static unordered_set<string> pre[6];
static int yidx[128];
struct Dec { uint8_t el_ex[8], el_vc[8], depth, k0, ci, b; };
static vector<Dec> D;
static int N_DEC = 0;

void build_decisions(const string& Y) {
    memset(yidx, -1, sizeof(yidx));
    for (int i = 0; i < 26; i++) yidx[(unsigned char)Y[i]] = i;
    D.clear(); D.reserve(310000);
    function<void(string)> rec = [&](string s) {
        int k = 0, q = -1, d = (int)s.size();
        for (int ci = 0; ci < 26; ci++) {
            char c = Y[ci]; string sc = s + c;
            int b = pre[d + 1].count(sc) ? 1 : 0;
            Dec dec; dec.depth = d; dec.k0 = (k == 0); dec.ci = ci; dec.b = b;
            dec.el_ex[0] = ci; dec.el_vc[0] = (ci < 6 ? 1 : 0);
            for (int p = 0; p < 4; p++) {
                int sp_idx = p - (4 - d);
                if (sp_idx < 0) { dec.el_ex[1+p] = 26; dec.el_vc[1+p] = 1; }
                else { int ch = (unsigned char)s[sp_idx]; dec.el_ex[1+p] = yidx[ch]; dec.el_vc[1+p] = (yidx[ch] < 6 ? 1 : 0); }
            }
            dec.el_ex[5] = (q < 0 ? 26 : yidx[q]);
            dec.el_vc[5] = (q < 0 ? 1 : (yidx[q] < 6 ? 1 : 0));
            dec.el_ex[6] = d; dec.el_vc[6] = (d < 4 ? 1 : 0);
            dec.el_ex[7] = k; dec.el_vc[7] = 1;
            D.push_back(dec);
            if (b) { if (d < 4) rec(sc); k++; q = c; }
        }
    };
    rec(""); N_DEC = (int)D.size();
}

struct Col { vector<int> id; int n = 0; };
Col build_col(int code) {
    int dig[8], tmp = code;
    for (int i = 0; i < 8; i++) { dig[i] = tmp % 3; tmp /= 3; }
    Col col; col.id.resize(N_DEC);
    unordered_map<uint64_t, int> mp; mp.reserve(16384);
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; uint64_t k = 0;
        for (int j = 0; j < 8; j++) {
            uint64_t v = (dig[j] == 1) ? d.el_ex[j] : (dig[j] == 2 ? d.el_vc[j] : 0);
            k = (k << 5) | v;
        }
        auto it = mp.find(k);
        int id = (it == mp.end()) ? (mp[k] = (int)mp.size()) : it->second;
        col.id[i] = id * 2;
    }
    col.n = (int)mp.size(); return col;
}

// Compute exact JS Q[i] = 1.0 + t (using exact pow to match JS bit-for-bit!)
double trace_Q(const vector<const Col*>& cols, const vector<int>& Z, double lr, double w0d, double a1c, vector<double>& Q) {
    int n = (int)cols.size();
    vector<vector<int>> cnt(n);
    for (int j = 0; j < n; j++) cnt[j].assign(2 * cols[j]->n, 0);
    double I[64], A1[64], W0[64];
    for (int j = 0; j < n; j++) { I[j] = pow(2.0, 1.0 - (Z[j] % 8)); A1[j] = pow(0.9, Z[j]) * a1c; W0[j] = j / w0d; }
    double wts[10][64]; bool init[10] = {};
    double lg[64]; int ix[64];
    Q.resize(N_DEC);
    double nats = 0.0;
    for (int i = 0; i < N_DEC; i++) {
        const auto& d = D[i]; int sk = d.depth * 2 + d.k0;
        if (!init[sk]) { init[sk] = true; for (int j = 0; j < n; j++) wts[sk][j] = W0[j]; }
        double* w = wts[sk]; double t = 1.0;
        for (int j = 0; j < n; j++) {
            int k = cols[j]->id[i]; ix[j] = k;
            double y = (cnt[j][k] * I[j] + 0.2) / (cnt[j][k + 1] + A1[j]);
            lg[j] = 1.0 - pow(y, -0.1);
            t *= pow(y, w[j]);
        }
        t += 1.0;
        Q[i] = t;
        double p = 1.0 / t;
        int b = d.b; nats -= log(b ? p : 1.0 - p);
        double er = (b - p) / lr;
        for (int j = 0; j < n; j++) { w[j] -= er * lg[j]; cnt[j][ix[j] + b]++; }
    }
    return nats / log(2.0) / log2(144.0);
}

// Tail digits of AFTER = "*/s,k=0,q)=>..." -> exact digits of "*/s,k=0,q)=>"
vector<int> get_tail_digits() {
    string after = "*/s,k=0,q)=>";
    vector<int> out;
    for (unsigned char c : after) {
        int h = c + 17;
        while (h > 0) { h--; out.push_back(h % 144); h /= 144; }
    }
    return out;
}

// Check if pd[start..end-1] packs cleanly with offset O and contains no "*/"
int check_pack(const vector<uint8_t>& dg, int start, int end, int O) {
    int prev_ch = -1;
    int bytes = 0;
    for (int k = end - 1; k >= start;) {
        int x = dg[k];
        int ch = 0;
        if (x >= 16) {
            ch = x - 16; k--; bytes += 1;
        } else if (x <= 12 || (x == 13 && k >= start + 1 && dg[k - 1] < 48)) {
            if (k < start + 1) return -1;
            ch = 144 * x + dg[k - 1] + 128; k -= 2; bytes += 2;
        } else {
            if (k < start + 2) return -1;
            int v = ((x + 1) * 144 + dg[k - 1] + 1) * 144 + dg[k - 2] + 1;
            int t = v - O;
            if (t < 2048 || t >= 55296) return -1;
            ch = t; k -= 3; bytes += 3;
        }
        // Remember we walk backwards, so original order is (ch, prev_ch) -> check for "*/" (42, 47)
        if (ch == 42 && prev_ch == 47) return -1;
        prev_ch = ch;
    }
    return bytes;
}

// Exact base-144 range encoder for threshold T, R0=1, HEAD=[63, 58]
// Returns best payload bytes across O in {296000, 297000} (and sets best_O), or -1 if none!
int try_encode(const vector<double>& Q, int T, const vector<int>& TAIL, int& best_O) {
    uint32_t R = 1;
    vector<uint8_t> L; L.reserve(9600);
    // Add integer v to base-144 big-endian vector L
    auto add_L = [&](uint32_t v) {
        int pos = (int)L.size() - 1;
        uint64_t carry = v;
        while (carry > 0 && pos >= 0) {
            uint64_t s = L[pos] + carry;
            L[pos] = (uint8_t)(s % 144);
            carry = s / 144;
            pos--;
        }
        if (carry > 0) return false; // overflow >= B^D
        return true;
    };
    for (int j = 0; j < N_DEC; j++) {
        while ((int)R < T) { R *= 144; L.push_back(0); }
        uint32_t y = (uint32_t)((double)R / Q[j]);
        if (y < 1 || y >= R) return -1;
        if (D[j].b) R = y;
        else { if (!add_L(y)) return -1; R -= y; }
    }
    int Dlen = (int)L.size();
    if (Dlen < 10) return -1;
    // Check if [L, L+R) intersects HEAD=[63, 58]
    // Usually L[0]==63 && L[1]==58; check exact L+R upper bound too
    // Compute V = L + delta for each tl from min(TAIL.size(), Dlen) down to 0
    // Notice R < T*144 <= 1.44e9 < 144^5 = 6.19e10, so only the last ~6 digits can differ between L and L+R!
    // Check if L[0], L[1] are already 63, 58 (or L[0]==63, L[1]==57 with carry — impossible since Dlen~9330 >> 6!)
    if (L[0] != 63 || L[1] != 58) return -1;

    // Extract last 6 digits of L as uint64_t (base 144^6 = 8.91e12 < 2^64!)
    const int K = 6;
    uint64_t Llow = 0, BK = 1;
    for (int i = 0; i < K; i++) { Llow = Llow * 144 + L[Dlen - K + i]; BK *= 144; }

    int best_bytes = 1e9; best_O = -1;
    for (int O : {296000, 297000}) {
        for (int tl = min((int)TAIL.size(), K); tl >= 0; tl--) {
            uint64_t tv = 0, M = 1;
            for (int i = 0; i < tl; i++) { tv = tv * 144 + TAIL[i]; M *= 144; }
            uint64_t add = (tv + M - (Llow % M)) % M;
            if (add >= (uint64_t)R) continue;
            // Construct V = L + add
            vector<uint8_t> V = L;
            uint64_t carry = add;
            int pos = Dlen - 1;
            while (carry > 0 && pos >= 0) {
                uint64_t s = V[pos] + carry;
                V[pos] = (uint8_t)(s % 144);
                carry = s / 144;
                pos--;
            }
            if (carry > 0 || V[0] != 63 || V[1] != 58) continue;
            int pb = check_pack(V, 2, Dlen - tl, O);
            if (pb >= 0) {
                if (pb < best_bytes) { best_bytes = pb; best_O = O; }
                break; // largest valid tl for this O
            }
        }
    }
    return best_O >= 0 ? best_bytes : -1;
}

vector<int> parse_arr(const string& s, size_t start, const string& key) {
    auto p = s.find("\"" + key + "\"", start); p = s.find('[', p) + 1; auto q = s.find(']', p);
    string sub = s.substr(p, q - p); vector<int> out; size_t i = 0;
    while (i < sub.size()) {
        while (i < sub.size() && !isdigit(sub[i]) && sub[i] != '-') i++;
        if (i >= sub.size()) break; size_t j = i;
        while (j < sub.size() && (isdigit(sub[j]) || sub[j] == '-')) j++;
        out.push_back(stoi(sub.substr(i, j - i))); i = j;
    }
    return out;
}
double parse_num(const string& s, size_t start, const string& key) {
    auto p = s.find("\"" + key + "\"", start); p = s.find(':', p) + 1; return stod(s.substr(p));
}
string parse_str(const string& s, size_t start, const string& key) {
    auto p = s.find("\"" + key + "\"", start); p = s.find(':', p) + 1; p = s.find('"', p) + 1;
    return s.substr(p, s.find('"', p) - p);
}

int main() {
    ifstream f("wordle/wordle.txt"); string w;
    while (f >> w) { words.push_back(w); for (int l = 0; l <= 5; l++) pre[l].insert(w.substr(0, l)); }
    ifstream hf("wordle/exp/i/hits.json"); string js((istreambuf_iterator<char>(hf)), istreambuf_iterator<char>());

    struct Hit { vector<int> codes, Z; string Y; double a1c, w0d, lr, cost; };
    vector<Hit> hits;
    size_t pos = 0;
    while ((pos = js.find('{', pos)) != string::npos) {
        Hit h;
        h.a1c = parse_num(js, pos, "a1c");
        h.lr = parse_num(js, pos, "lr");
        h.w0d = parse_num(js, pos, "w0d");
        h.cost = parse_num(js, pos, "cost");
        h.Y = parse_str(js, pos, "Y");
        h.codes = parse_arr(js, pos, "codes");
        h.Z = parse_arr(js, pos, "Z");
        hits.push_back(move(h));
        pos = js.find('}', pos) + 1;
    }
    cout << "Loaded " << hits.size() << " hits from hits.json" << endl;
    build_decisions(hits[0].Y);
    unordered_map<int, Col> cmap;
    for (int c : hits[0].codes) cmap[c] = build_col(c);

    auto TAIL = get_tail_digits();
    vector<int> Ts = {1000000, 2000000, 3000000, 4000000, 5000000, 6000000, 7000000, 8000000, 9000000, 10000000};

    atomic<int> nxt(0);
    mutex mtx;
    struct Win { int idx, pb, th, O; double ideal; };
    vector<Win> wins;

    vector<thread> ts;
    for (int t = 0; t < 10; t++) ts.emplace_back([&]{
        vector<double> Q;
        while (true) {
            int i = nxt.fetch_add(1); if (i >= (int)hits.size()) break;
            const auto& h = hits[i];
            vector<const Col*> cp; cp.reserve(h.codes.size());
            for (int c : h.codes) cp.push_back(&cmap[c]);
            double ideal = trace_Q(cp, h.Z, h.lr, h.w0d, h.a1c, Q);
            for (int th : Ts) {
                int best_O = -1;
                int pb = try_encode(Q, th, TAIL, best_O);
                if (pb >= 0) {
                    lock_guard<mutex> lk(mtx);
                    wins.push_back({i, pb, th, best_O, ideal});
                    cout << "  [WIN!] hit#" << setw(3) << i << " payload=" << pb << " total=" << (604 + pb)
                         << " ideal=" << fixed << setprecision(3) << ideal
                         << " th=" << th << " O=" << best_O
                         << " K=" << (int)h.a1c << " w0=" << (int)h.w0d << " lr=" << (int)h.lr << endl;
                }
            }
        }
    });
    for (auto& t : ts) t.join();
    sort(wins.begin(), wins.end(), [](auto& a, auto& b){ return a.pb < b.pb; });
    cout << "\nTotal wins: " << wins.size() << endl;
    if (!wins.empty()) {
        auto& b = wins[0];
        cout << "BEST WIN: hit#" << b.idx << " payload=" << b.pb << " total=" << (604 + b.pb)
             << " th=" << b.th << " O=" << b.O << endl;
    }
    return 0;
}
