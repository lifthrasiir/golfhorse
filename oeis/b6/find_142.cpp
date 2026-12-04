#include <memory>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

using namespace std;

static inline bool is_word(char c) {
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}
static inline char cls_char(char c) {
    if (c >= '0' && c <= '9') return '0';
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_') return '1';
    return c;
}
static inline uint64_t fnv1a(const char* s, size_t n, uint64_t h = 14695981039346656037ULL) {
    for (size_t i = 0; i < n; i++) { h ^= (uint8_t)s[i]; h *= 1099511628211ULL; }
    return h;
}
static inline int bit_not_js(double x) {
    if (std::isnan(x)) return -1;
    return ~(int32_t)(int64_t)x;
}

struct CntTable {
    static constexpr size_t CAP = 1 << 19;
    static constexpr size_t MASK = CAP - 1;
    uint64_t keys[CAP];
    double g0[CAP], g1[CAP];
    vector<uint32_t> touched;
    CntTable() { memset(keys, 0, sizeof(keys)); touched.reserve(120000); }
    void clear() { for (uint32_t i : touched) keys[i] = 0; touched.clear(); }
    inline uint32_t lookup(uint64_t k) {
        if (k == 0) k = 1;
        uint32_t idx = (uint32_t)(k & MASK);
        while (keys[idx] != 0 && keys[idx] != k) idx = (idx + 1) & MASK;
        if (keys[idx] == 0) { keys[idx] = k; g0[idx] = NAN; g1[idx] = NAN; touched.push_back(idx); }
        return idx;
    }
};

// Exact trace matching work_tmpl_best.js (init=.08, alpha=.1, lr=9, /0*.?.?0*$/)
double trace_exact(const string& P, vector<uint8_t>& bits, vector<double>& Q, CntTable& tbl) {
    tbl.clear();
    const size_t N = P.size();
    bits.resize(N * 7);
    Q.resize(N * 7);
    string A(N, 0);
    for (size_t i = 0; i < N; i++) A[i] = cls_char(P[i]);

    unordered_map<uint64_t, array<double, 10>> wm_w, wm_v, wm_u;
    auto get_w = [&](unordered_map<uint64_t, array<double, 10>>& m, uint64_t k) -> double* {
        auto it = m.find(k);
        if (it == m.end()) { array<double, 10> a; a.fill(0.08); it = m.emplace(k, a).first; }
        return it->second.data();
    };

    int D = 0; bool D_empty = true;
    double total_bits = 0.0;
    char buf[128];
    uint64_t ctx_h[10];
    size_t bi = 0;

    for (size_t pos = 0; pos < N; pos++) {
        ctx_h[0] = fnv1a("0", 1);
        if (pos == 0) ctx_h[1] = fnv1a("1", 1);
        else { buf[0] = '1'; buf[1] = P[pos - 1]; ctx_h[1] = fnv1a(buf, 2); }
        auto slice_h = [&](char tag, const string& S, size_t k) {
            size_t len = min(k, pos);
            buf[0] = tag; memcpy(buf + 1, S.data() + pos - len, len);
            return fnv1a(buf, 1 + len);
        };
        ctx_h[2] = slice_h('2', P, 2);
        ctx_h[3] = slice_h('3', P, 3);
        ctx_h[4] = slice_h('4', P, 5);
        {
            int i = (int)pos;
            while (i > 0 && A[i - 1] == '0') i--;
            if (i > 0 && A[i - 1] != '\n') i--;
            if (i > 0 && A[i - 1] != '\n' && A[i - 1] != '0') i--;
            while (i > 0 && A[i - 1] == '0') i--;
            ctx_h[5] = fnv1a(A.data() + i, pos - i, fnv1a("5", 1));
        }
        ctx_h[6] = slice_h('6', A, 4);
        {
            string s7 = "7";
            if (pos < 4) {
                s7 += D_empty ? "undefined" : "NaN";
            } else {
                s7 += A[pos - 1];
                if (!D_empty) s7 += to_string(D);
            }
            ctx_h[7] = fnv1a(s7.data(), s7.size());
        }
        {
            int i = (int)pos;
            while (i > 0 && is_word(P[i - 1])) i--;
            ctx_h[8] = fnv1a(P.data() + i, pos - i, fnv1a("8", 1));
        }
        ctx_h[9] = slice_h('9', A, 8);

        uint64_t d_key = (pos == 0) ? 999 : (uint8_t)P[pos - 1];
        uint64_t a2_key = slice_h('A', A, 2);
        double* v = get_w(wm_v, d_key);

        int ch = (uint8_t)P[pos];
        int o = 1;
        for (int bit = 6; bit >= 0; bit--) {
            int b = (ch >> bit) & 1;
            double* w = get_w(wm_w, o);
            double* u = get_w(wm_u, a2_key * 131 + o);

            char obuf[4]; int olen = 0;
            if (o >= 100) { obuf[0]='0'+o/100; obuf[1]='0'+(o/10)%10; obuf[2]='0'+o%10; olen=3; }
            else if (o >= 10) { obuf[0]='0'+o/10; obuf[1]='0'+o%10; olen=2; }
            else { obuf[0]='0'+o; olen=1; }

            double t = 1.0, q[10];
            uint32_t idxs[10];
            for (int j = 0; j < 10; j++) {
                uint64_t hk = (j == 7 && pos >= 1 && pos < 4) ? fnv1a("NaN", 3) : fnv1a(obuf, olen, ctx_h[j]);
                uint32_t idx = tbl.lookup(hk);
                idxs[j] = idx;
                double c = (j == 7 && pos >= 1 && pos < 4) ? 1.0 : ((double)(-bit_not_js(tbl.g0[idx])) / (double)(-bit_not_js(tbl.g1[idx])));
                t *= pow(c, w[j]);
                t *= pow(c, v[j]);
                t *= pow(c, u[j]);
                q[j] = 1.0 - pow(c, -0.1);
            }
            double p = 1.0 / (1.0 + t);
            bits[bi] = (uint8_t)b;
            Q[bi] = p;
            bi++;
            total_bits -= log2(b ? p : (1.0 - p));
            double err = b - p;
            for (int j = 0; j < 10; j++) {
                double e = err * q[j] / 9.0;
                w[j] -= e; v[j] -= e; u[j] -= e;
                uint32_t idx = idxs[j];
                if (b) { tbl.g1[idx] = 6.0 - bit_not_js(tbl.g1[idx] * 0.8); tbl.g0[idx] *= 0.92; }
                else   { tbl.g0[idx] = 6.0 - bit_not_js(tbl.g0[idx] * 0.8); tbl.g1[idx] *= 0.92; }
            }
            o += o + b;
        }
        D -= (o == 169) - (o == 168); D_empty = false;
    }
    return total_bits / log2(142.0);
}

// Fast base-142 range encoder with carry propagation (no BigInt needed!)
// Returns payload byte count if valid, else -1.
int try_encode_142(const vector<uint8_t>& bits, const vector<double>& Q, int TH, int R0 = 5) {
    constexpr int B = 142;
    constexpr int dmin1 = 14;
    constexpr int off = 15;
    // Tail digits of "*/00" in base-142:
    // '*' = 42 -> 42+15 = 57 -> digit 56
    // '/' = 47 -> 47+15 = 62 -> digit 61
    // '0' = 48 -> 48+15 = 63 -> digit 62
    static const uint8_t tail_dg[4] = {56, 61, 62, 62};

    uint8_t L[3200];
    int D = 0;
    uint64_t R = R0;
    const size_t n = bits.size();
    for (size_t j = 0; j < n; j++) {
        while (R < (uint64_t)TH) {
            R *= B;
            L[D++] = 0;
        }
        uint64_t y = ((uint64_t)(R * Q[j])) | 1ULL;
        if (y < 1 || y >= R) return -1;
        if (bits[j]) {
            R = y;
        } else {
            // L += y
            uint64_t c = y;
            for (int i = D - 1; c > 0 && i >= 0; i--) {
                uint64_t s = L[i] + c;
                L[i] = (uint8_t)(s % B);
                c = s / B;
            }
            if (c > 0) return -1; // overflow B^D
            R -= y;
        }
    }

    // Try matching tl = 4..0 tail digits
    uint8_t V[3200];
    for (int tl = 4; tl >= 0; tl--) {
        uint64_t M = 1, tv = 0, lo = 0;
        for (int i = 0; i < tl; i++) {
            M *= B;
            tv = tv * B + tail_dg[i];
            lo = lo * B + L[D - tl + i];
        }
        uint64_t add = (tv >= lo) ? (tv - lo) : (M - (lo - tv));
        if (add >= R) continue;
        memcpy(V, L, D);
        uint64_t c = add;
        for (int i = D - 1; c > 0 && i >= 0; i--) {
            uint64_t s = V[i] + c;
            V[i] = (uint8_t)(s % B);
            c = s / B;
        }
        if (c > 0) continue;

        // Check packability in base 142 (backwards from D - tl - 1 down to 0)
        bool ok = true;
        int prev_cp = -1;
        int nbytes = 0;
        for (int k = D - tl - 1; k >= 0;) {
            int x = V[k--];
            int cp;
            if (x >= dmin1) {
                cp = x - dmin1;
                nbytes += 1;
            } else {
                if (k < 0) { ok = false; break; }
                cp = 1 + V[k--] + B * (1 + x) - off;
                if (cp > 2047) { ok = false; break; }
                nbytes += 2;
            }
            if (prev_cp == -1 && cp == '*') { ok = false; break; } // ends with '*'
            if (cp == '*' && prev_cp == '/') { ok = false; break; } // contains '*/'
            prev_cp = cp;
        }
        if (ok) return nbytes;
    }
    return -1;
}

int main(int argc, char** argv) {
    if (argc == 4 && string(argv[1]) == "cmp") {
    ifstream ifs(argv[2]); stringstream ss; ss << ifs.rdbuf(); string P = ss.str();
    auto tbl_p = std::make_unique<CntTable>(); vector<uint8_t> bits; vector<double> Q;
    trace_exact(P, bits, Q, *tbl_p);
    ifstream jf(argv[3], ios::binary);
    vector<double> JQ(Q.size());
    jf.read((char*)JQ.data(), Q.size()*sizeof(double));
    for (size_t i = 0; i < Q.size(); i++) {
        if (fabs(Q[i] - JQ[i]) > 1e-12) {
            int pos = i / 7, bit = i % 7;
            printf("FIRST DIFF at bit %zu (pos=%d ch=%c bit=%d): cpp=%.12f js=%.12f\n", i, pos, P[pos], bit, Q[i], JQ[i]);
            printf("context: %s\n", P.substr(max(0, pos-20), 25).c_str());
            break;
        }
    }
    return 0;
}
if (argc < 3) return 1;
    ifstream ifs(argv[1]); stringstream ss; ss << ifs.rdbuf();
    string P = ss.str();
    vector<string> lines;
    { string line; istringstream ls(P); while (getline(ls, line)) lines.push_back(line); }

    // Parse delta block (B=0)
    int d_start = -1, d_end = -1;
    char dvar = 0;
    for (int i = 0; i < (int)lines.size(); i++) {
        if (lines[i].size() == 3 && isalpha(lines[i][0]) && lines[i][1] == '=' && lines[i][2] == '0') {
            d_start = i + 1; dvar = lines[i][0]; break;
        }
    }
    vector<pair<int, string>> delta_items;
    int cur_A = 0;
    for (int i = d_start; i < (int)lines.size(); i++) {
        const string& l = lines[i];
        if (l.size() > 6 && isalpha(l[0]) && l[1]=='(' && l[2]==dvar && (l[3]=='+'||l[3]=='-') && l[4]=='=') {
            size_t comma = l.find(',');
            int d = stoi(l.substr(5, comma - 5));
            if (l[3] == '-') d = -d;
            cur_A += d;
            delta_items.push_back({cur_A, l.substr(0, 2) + l.substr(comma)});
            d_end = i + 1;
        } else break;
    }
    string pre_delta, post_delta;
    for (int i = 0; i < d_start; i++) pre_delta += lines[i] + "\n";
    for (int i = d_end; i < (int)lines.size(); i++) {
        post_delta += lines[i];
        if (i + 1 < (int)lines.size()) post_delta += "\n";
    }

    auto make_prog = [&](const vector<pair<int, string>>& items) {
        string out = pre_delta;
        int cur = 0;
        for (auto& [cnt, rest] : items) {
            int d = cnt - cur; cur = cnt;
            out += rest.substr(0, 2);
            out += dvar;
            if (d >= 0) out += "+=" + to_string(d);
            else out += "-=" + to_string(-d);
            out += rest.substr(2) + "\n";
        }
        return out + post_delta;
    };

    // Quick check of base prog
    {
        auto tbl_p = std::make_unique<CntTable>(); CntTable& tbl = *tbl_p; vector<uint8_t> bits; vector<double> Q;
        double est = trace_exact(P, bits, Q, tbl);
        fprintf(stderr, "Base B=142 ideal=%.3f (B=141 ideal=%.3f)\n", est, est * log2(142.0) / log2(141.0));
    }

    // All 3-char thresholds TH (1e5..9e6, 1e7, 2e7)
    vector<int> ths = {9000000, 8000000, 7000000, 6000000, 5000000, 4000000, 3000000, 2000000, 1000000,
                       900000, 800000, 700000, 600000, 500000, 400000, 300000, 200000, 100000, 10000000, 20000000, 30000000};

    // Find all adjacent pairs in delta_items with small swap cost (same count or diff <= 1)
    vector<int> swap_pos;
    for (int i = 0; i + 1 < (int)delta_items.size(); i++) {
        if (abs(delta_items[i].first - delta_items[i + 1].first) <= 2) swap_pos.push_back(i);
    }
    fprintf(stderr, "Found %zu near-equal adjacent pairs in delta block\n", swap_pos.size());

    atomic<bool> found{false};
    atomic<int> best_bytes{99999};
    atomic<int> tries{0};
    mutex mtx;
    string best_prog;
    int best_th = 0;

    auto worker = [&](int tid) {
        auto tbl_p = std::make_unique<CntTable>(); CntTable& tbl = *tbl_p;
        vector<uint8_t> bits;
        vector<double> Q;
        uint64_t rng = 0x9e3779b97f4a7c15ULL * (tid + 1) + 1337;
        auto rnd = [&](int m) { rng = rng * 6364136223846793005ULL + 1; return (int)((rng >> 33) % m); };

        for (int iter = 0; iter < 4000 && !found.load(); iter++) {
            auto items = delta_items;
            if (iter > 0 || tid > 0) {
                // Apply 1 to 3 small adjacent swaps
                int nsw = 1 + rnd(3);
                for (int s = 0; s < nsw; s++) {
                    int idx = swap_pos[rnd(swap_pos.size())];
                    swap(items[idx], items[idx + 1]);
                }
            }
            string cand = make_prog(items);
            double est = trace_exact(cand, bits, Q, tbl);
            if (est > 2763.9) continue; // only keep ultra-low payload candidates!
            for (int th : ths) {
                tries++;
                int nb = try_encode_142(bits, Q, th, 5);
                if (nb > 0 && nb < best_bytes.load()) {
                    lock_guard<mutex> lk(mtx);
                    if (nb < best_bytes.load()) {
                        best_bytes = nb;
                        best_prog = cand;
                        best_th = th;
                        fprintf(stderr, "HIT!! tid=%d iter=%d th=%d ideal=%.3f payload=%d bytes!\n", tid, iter, th, est, nb);
                        if (nb <= 2763) found = true;
                    }
                }
            }
        }
    };

    thread t0(worker, 0), t1(worker, 1);
    t0.join(); t1.join();

    fprintf(stderr, "Total B=142 tries: %d, best_bytes=%d, best_th=%d\n", tries.load(), best_bytes.load(), best_th);
    if (!best_prog.empty()) {
        ofstream ofs(argv[2]);
        ofs << best_prog;
        printf("FOUND %d %d\n", best_bytes.load(), best_th);
    } else {
        printf("NOT_FOUND\n");
    }
    return 0;
}
