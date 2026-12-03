// Fast exact C++ simulator for wordlist.asc CM model
// Compile: /opt/homebrew/opt/llvm/bin/clang++ -O3 -mcpu=native -std=c++20 sim.cpp -o sim
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include <chrono>

using namespace std;

static inline uint32_t fnv_hash(const char* s, int len, uint32_t h = 0) {
    for (int k = len; k--;) {
        h = (h ^ (uint8_t)s[k]) * 16777619u;
    }
    return h;
}
static inline uint32_t fnv_hash(const string& s, uint32_t h = 0) {
    return fnv_hash(s.data(), (int)s.size(), h);
}

// Fast small string builder to avoid heap allocs
struct StrBuf {
    char buf[256];
    int len = 0;
    inline void clear() { len = 0; }
    inline void add(char c) { if (len < 255) buf[len++] = c; }
    inline void add(const char* s, int n) {
        if (len + n > 255) n = 255 - len;
        if (n > 0) { memcpy(buf + len, s, n); len += n; }
    }
    inline void add(const char* s) { add(s, (int)strlen(s)); }
    inline void add(const string& s) { add(s.data(), (int)s.size()); }
    inline void add_int(int v) {
        if (v < 0) { add('-'); v = -v; }
        char tmp[16]; int k = 0;
        do { tmp[k++] = '0' + (v % 10); v /= 10; } while (v);
        while (k--) add(tmp[k]);
    }
    inline void add_bool(bool b) {
        if (b) add("true", 4); else add("false", 5);
    }
    inline uint32_t hash(uint32_t h = 0) const { return fnv_hash(buf, len, h); }
    inline string str() const { return string(buf, len); }
};

static inline int popcnt32(uint32_t x) { return __builtin_popcount(x); }

// Trie node
struct Node {
    bool is_word = false;
    vector<pair<char, int>> ch;
};

struct Config {
    string b = "seiarlntoudygmcpbhfvwkzxjq";
    string b0 = "seiarlntoudygmcpbhfvwkzxjq";
    int M_bits = 28;
    float w_init = -0.004f;
    float lr_floor = 1.0f / 7000.0f;
    float lr_step = 28.0f;
    float lr_base = 650.0f;
    float hist_scale = 0.5f;
    float cnt_off = 0.15f;
    float bias_val = -5.0f;
    int w_hash_bits = 0; // 0 = exact unordered_map (uint64 hash), >0 = flat Float32 table of 1<<bits
    int match_hash_bits = 22; // 0 = exact map, >0 = Int32 table with 8-bit tag
    int phon_mode = 6; // 6 or 8
    int apm_mode = 0; // 0=off, 1=prob-space 3-table, 2=prob-space 4-table
    float apm_w0 = 0.62f, apm_w1 = 0.14f, apm_w2 = 0.09f, apm_w3 = 0.07f, apm_w4 = 0.08f;
    float apm_cap = 96.0f, apm_off = 12.0f;
    bool use_cuml = false;
    bool use_hist_all = true;
    uint64_t hist_mask = ~0ULL; // which contexts get history slot
    vector<int> ctx_ids;
    vector<int> sel_ids;
    int seen_sel_mode = 1; // 0=off, 1=baseline (first 7 ctx), 2=first 7 main only
    bool verify_baseline = false;
};

// Context IDs:
// 0..6:   s.slice(-1..-7)
// 7..21:  baseline ^l group:
//   7: p^l
//   8: s.slice(w0-1)^l
//   9: s.slice(w1)^l
//   10: (h+s[-1])^l
//   11: (t.substr(h,3)+s[-2..])^l
//   12: (w0+','+h)^l
//   13: t.slice(h)^l
//   14: (t[h]+s[-4..])^l
//   15: (t[-2..]+s[-1..])^l
//   16: vc10^l
//   17: fam3^l
//   18: (p+k)^l
//   19: (s[-3..]+k)^l
//   20: (s[-1..]+k)^l
//   21: fam3_2^l
// 22..29: baseline plain group:
//   22: p
//   23: s[-2..]+h
//   24: z3(h,h+3)+s[-2..]
//   25: s[-5..]+l
//   26: z2(h-1,h+2)+p
//   27: p+h
//   28: z3(h-2,h+1)
//   29: w_str+s[-1..]
// 30..35: LCP group:
//   30: lcp+'^'+tl[0..3)+s[-2..]
//   31: tl+'^'+sl
//   32: (h-lcp)+'^'+tl[0..3)+'^'+sl
//   33: tl+'^'+l
//   34: sl+'^'+t[lcp]
//   35: t[lcp-1..lcp+3)+'^'+s[-2..]
// 36..45: Masks group:
//   36: myMask+'^'+p
//   37: ancMask+'^'+p
//   38: ancMask+'^'+s[-2..]
//   39: parentMask+'^'+s[-2..]
//   40: myMask+'^'+s[-2..]
//   41: myMask+'^'+l
//   42: ancMask+'^'+(h-w0)+s[-1..]
//   43: parentMask+'^'+p
//   44: gpMask+'^'+s[-2..]
//   45: prevSibMask+'^'+s[-2..]
// 46..50: Phonetic group:
//   46: ph8
//   47: ph5+s[-1..]
//   48: ph4+'^'+l
//   49: phon(p)+'^'+l
//   50: phon(s[-3..])+'^'+phon(tl[0..3))
// 51..54: Extra LCP2 / family-LCP group:
//   51: z2(lcp,lcp+4)+'^'+sl
//   52: z3(lcp,lcp+2)+'^'+s[-2..]
//   53: (lcp==w0)+'^'+tl[0..3)+'^'+sl
//   54: myMask+'^'+tl[0..3)
// 55..66: Decision-dependent Match group (computed per callV):
//   55: M0: mb+'_'+ml
//   56: M1: mb+'_'+matchPref+'_'+min(ml,6)
//   57: M2: mb+'_'+prefIsWord+'_'+ml
//   58: M3: mb+'_'+ml+'_'+rem
//   59: M4: mb+'_'+ml+'_'+s[-2..]
//   60: S0: smb+'_'+somb+'_'+sl
//   61: S1: smb+'_'+sl+'_'+srem
//   62: S2: smb+'_'+sl+'_'+l
//   63: V0: mb2+'_'+min(ml2,7)
//   64: V1: smb2+'_'+min(sl,8)
//   65: V2: amb+'_'+min(h-lcp,5)
//   66: V3: psm+'_'+s[-2..]
// 67..69: Extra mask/prefix candidates:
//   67: anc2Mask+'^'+s[-2..]
//   68: s[0..2)+s[-3..]
//   69: myMask+'^'+ancMask

// Selector IDs:
// 0: g
// 1: g[0]+min(h,9)
// 2: g[0]+min(|p|,6)
// 3: g+s[-2..]
// 4: g+p[0..3)+l
// 5: g+s[-3..]
// 6: g[0]+s[-2..]+l
// 7: g[0]+t[h]
// 8: g+min(h-w0,2)+s[-1..]
// 9: g+z3[h]
// 10: g+s[-4..]
// 11: g+t[h..h+2)+s[-1..]
// 12: g[0]+s[-5..]
// 13: g+p[-3..]
// 14: seen-order (U[1] + seen flags of first 7 ctx)
// 15: g[0]+'M'+mb+min(ml,7)
// 16: g[0]+'S'+smb+somb+min(sl,8)
// 17: g[0]+'D'+min(h-lcp,6)+t[lcp]
// 18: g+'D'+min(h-lcp,4)+s[lcp..lcp+2)
// 19: g[0]+'K'+(myMask&31)+min(k,4)
// 20: g[0]+'Q'+(ancMask&31)+min(|p|,4)
// 21: LA/A cuml selector
// 22: g[0]+'P'+phon(s[-3..])
// 23: g+'F'+phon(s[-2..])
// 24: g[0]+'J'+mb+smb+amb
// 25: g+'B'+(myMask&15)
// 26: g[0]+'C'+min(h-lcp,5)+(lcp==w0)
// 27: g[0]+'M'+mb+min(ml,5)+'S'+smb

static char PHON6_TBL[128];
static char PHON8_TBL[128];
static void init_phon() {
    memset(PHON6_TBL, '9', 128);
    for (char c : string("aeiou")) PHON6_TBL[(int)c] = '0';
    PHON6_TBL['y'] = '1';
    for (char c : string("sxzc")) PHON6_TBL[(int)c] = '2';
    for (char c : string("tdnlr")) PHON6_TBL[(int)c] = '3';
    for (char c : string("pbmfvw")) PHON6_TBL[(int)c] = '4';
    for (char c : string("gkhjq")) PHON6_TBL[(int)c] = '5';

    memset(PHON8_TBL, '9', 128);
    for (char c : string("ie")) PHON8_TBL[(int)c] = '0';
    for (char c : string("aou")) PHON8_TBL[(int)c] = '1';
    PHON8_TBL['y'] = '2';
    for (char c : string("sxz")) PHON8_TBL[(int)c] = '3';
    for (char c : string("td")) PHON8_TBL[(int)c] = '4';
    for (char c : string("nlr")) PHON8_TBL[(int)c] = '5';
    for (char c : string("pbmfv")) PHON8_TBL[(int)c] = '6';
    for (char c : string("cgkhwjq")) PHON8_TBL[(int)c] = '7';
}

// JS slice helper: s.slice(start, end)
static inline string js_slice(const string& s, int start, int end = 1000000) {
    int n = (int)s.size();
    if (start < 0) start = max(0, n + start);
    if (start > n) start = n;
    if (end < 0) end = max(0, n + end);
    if (end > n) end = n;
    if (end <= start) return "";
    return s.substr(start, end - start);
}
static inline string js_substr(const string& s, int start, int len) {
    int n = (int)s.size();
    if (start < 0) start = max(0, n + start);
    if (start >= n || len <= 0) return "";
    return s.substr(start, min(len, n - start));
}
static inline string js_char(const string& s, int idx) {
    if (idx < 0 || idx >= (int)s.size()) return "undefined";
    return string(1, s[idx]);
}

struct Simulator {
    vector<string> words;
    vector<Node> nodes;
    int root = 0;

    // Reusable huge arrays (allocated once!)
    vector<float> n_arr;
    vector<uint8_t> o_arr;
    vector<uint8_t> c_arr;
    vector<uint8_t> H_arr;

    // Match hash tables
    vector<uint32_t> hNode, hSuf, hSuf2, hSufOr;
    vector<uint8_t> hNodeT, hSufT;

    // Flat weight hash table (when w_hash_bits > 0)
    vector<float> w_flat;

    Simulator(const string& wl_path) {
        init_phon();
        ifstream f(wl_path);
        string line;
        while (getline(f, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (!line.empty()) words.push_back(line);
        }
        // Build trie once
        nodes.reserve(260000);
        nodes.push_back(Node());
        for (const auto& w : words) {
            int cur = 0;
            for (char ch : w) {
                int nxt = -1;
                for (auto& pr : nodes[cur].ch) {
                    if (pr.first == ch) { nxt = pr.second; break; }
                }
                if (nxt < 0) {
                    nxt = (int)nodes.size();
                    nodes.push_back(Node());
                    nodes[cur].ch.push_back({ch, nxt});
                }
                cur = nxt;
            }
            nodes[cur].is_word = true;
        }
        uint32_t M = 1u << 28;
        n_arr.resize(M);
        o_arr.resize(M);
        c_arr.resize(M);
        H_arr.resize(M);
    }

    double run(const Config& cfg, double* out_sec = nullptr, int* out_wkeys = nullptr) {
        auto t0 = chrono::steady_clock::now();

        int rank[128], rank0[128];
        for (int i = 0; i < 26; i++) {
            rank[(int)cfg.b[i]] = i;
            rank0[(int)cfg.b0[i]] = i;
        }

        // Sort trie children according to b0 (root) and b (non-root)
        sort(nodes[0].ch.begin(), nodes[0].ch.end(), [&](auto& a, auto& bb) {
            return rank0[(int)a.first] < rank0[(int)bb.first];
        });
        for (size_t i = 1; i < nodes.size(); i++) {
            if (nodes[i].ch.size() > 1) {
                sort(nodes[i].ch.begin(), nodes[i].ch.end(), [&](auto& a, auto& bb) {
                    return rank[(int)a.first] < rank[(int)bb.first];
                });
            }
        }

        uint32_t M = 1u << cfg.M_bits;
        int shift = 32 - cfg.M_bits;
        uint32_t tag_mask = (1u << shift) - 1;
        fill(n_arr.begin(), n_arr.begin() + M, 0.5f);
        memset(o_arr.data(), 0, M);
        memset(c_arr.data(), 0, M);
        memset(H_arr.data(), 0, M);

        // Match tables
        bool need_match = false;
        for (int id : cfg.ctx_ids) if (id >= 55 && id <= 66) need_match = true;
        for (int id : cfg.sel_ids) if (id == 15 || id == 16 || id == 24 || id == 27) need_match = true;
        if (cfg.apm_mode == 2) need_match = true;

        unordered_map<string, uint32_t> nm_map, sm_map, sm2_map, sor_map;
        uint32_t HM = cfg.match_hash_bits ? (1u << cfg.match_hash_bits) : 0;
        uint32_t HMASK = HM ? (HM - 1) : 0;
        if (need_match && cfg.match_hash_bits > 0) {
            hNode.assign(HM, 0);
            hNodeT.assign(HM, 0);
            hSuf.assign(HM, 0);
            hSuf2.assign(HM, 0);
            hSufOr.assign(HM, 0);
            hSufT.assign(HM, 0);
        }

        auto getNM = [&](const char* s, int len) -> int {
            if (cfg.match_hash_bits == 0) {
                auto it = nm_map.find(string(s, len));
                return it == nm_map.end() ? -1 : (int)it->second;
            }
            uint32_t hh = fnv_hash(s, len);
            uint32_t idx = hh & HMASK;
            uint8_t tag = (hh >> cfg.match_hash_bits) & 255;
            if (hNode[idx] && hNodeT[idx] == tag) return (int)(hNode[idx] & ((1u << 27) - 1));
            return -1;
        };
        auto setNM = [&](const char* s, int len, uint32_t m) {
            if (cfg.match_hash_bits == 0) {
                nm_map[string(s, len)] = m;
                return;
            }
            uint32_t hh = fnv_hash(s, len);
            uint32_t idx = hh & HMASK;
            hNodeT[idx] = (hh >> cfg.match_hash_bits) & 255;
            hNode[idx] = m | (1u << 27);
        };
        auto getSM = [&](const char* s, int len, int& m1, int& m2, int& mor) -> bool {
            if (cfg.match_hash_bits == 0) {
                string key(s, len);
                auto it = sm_map.find(key);
                if (it == sm_map.end()) return false;
                m1 = (int)it->second;
                auto it2 = sm2_map.find(key);
                m2 = it2 == sm2_map.end() ? -1 : (int)it2->second;
                mor = (int)sor_map[key];
                return true;
            }
            uint32_t hh = fnv_hash(s, len);
            uint32_t idx = hh & HMASK;
            uint8_t tag = (hh >> cfg.match_hash_bits) & 255;
            if (hSuf[idx] && hSufT[idx] == tag) {
                m1 = (int)(hSuf[idx] & ((1u << 27) - 1));
                m2 = hSuf2[idx] ? (int)(hSuf2[idx] & ((1u << 27) - 1)) : -1;
                mor = (int)(hSufOr[idx] & ((1u << 27) - 1));
                return true;
            }
            return false;
        };
        auto setSM = [&](const char* s, int len, uint32_t m) {
            if (cfg.match_hash_bits == 0) {
                string key(s, len);
                auto it = sm_map.find(key);
                if (it != sm_map.end()) sm2_map[key] = it->second;
                sm_map[key] = m;
                sor_map[key] |= m;
                return;
            }
            uint32_t hh = fnv_hash(s, len);
            uint32_t idx = hh & HMASK;
            uint8_t tag = (hh >> cfg.match_hash_bits) & 255;
            if (hSuf[idx] && hSufT[idx] == tag) {
                hSuf2[idx] = hSuf[idx];
                hSufOr[idx] |= m | (1u << 27);
            } else {
                hSuf2[idx] = 0;
                hSufOr[idx] = m | (1u << 27);
            }
            hSufT[idx] = tag;
            hSuf[idx] = m | (1u << 27);
        };

        // Determine QLEN
        int n_ctx = (int)cfg.ctx_ids.size();
        vector<bool> ctx_has_hist(n_ctx, false);
        int q_len = 0;
        for (int i = 0; i < n_ctx; i++) {
            bool hh = cfg.use_hist_all && ((cfg.hist_mask >> i) & 1ULL);
            ctx_has_hist[i] = hh;
            q_len += hh ? 2 : 1;
        }
        int cuml_start = q_len;
        if (cfg.use_cuml) q_len += 5;
        q_len += 1; // bias
        int stride = q_len + 1; // +1 for update count

        // Weight storage
        unordered_map<uint64_t, uint32_t> w_idx_map;
        vector<float> w_pool;
        uint32_t W_MASK = 0;
        if (cfg.w_hash_bits > 0) {
            uint32_t W_SLOTS = 1u << cfg.w_hash_bits;
            W_MASK = W_SLOTS - 1;
            w_flat.assign((size_t)W_SLOTS * stride, cfg.w_init);
            for (uint32_t i = 0; i < W_SLOTS; i++) w_flat[(size_t)i * stride + q_len] = 0.0f;
        } else {
            w_idx_map.reserve(1000000);
            w_pool.reserve((size_t)800000 * stride);
        }

        // APM storage
        unordered_map<uint64_t, vector<float>> apm_tbl[4];
        auto getApm = [&](int tid, uint64_t key) -> float* {
            auto& tbl = apm_tbl[tid];
            auto it = tbl.find(key);
            if (it == tbl.end()) {
                vector<float> arr(66, 0.0f);
                for (int i = 0; i < 33; i++) arr[i] = 1.0f / (1.0f + expf(-((i - 16) * 0.5f)));
                auto res = tbl.emplace(key, move(arr));
                return res.first->second.data();
            }
            return it->second.data();
        };

        // Two-hash 64-bit key for selector strings (zero collision)
        auto key64 = [](const char* s, int len, int sel_idx) -> uint64_t {
            uint32_t h1 = fnv_hash(s, len, (uint32_t)(sel_idx * 2654435761u + 1));
            uint32_t h2 = fnv_hash(s, len, (uint32_t)(sel_idx * 2246822519u + 0x9e3779b9u));
            return ((uint64_t)h1 << 32) | h2;
        };

        const char* phon_tbl = cfg.phon_mode == 8 ? PHON8_TBL : PHON6_TBL;
        auto toPhon = [&](const string& s) -> string {
            string res(s.size(), '9');
            for (size_t i = 0; i < s.size(); i++) res[i] = phon_tbl[(uint8_t)s[i]];
            return res;
        };

        auto getMatchBit = [](uint32_t mask, char g0, int l, int cIdx) -> int {
            if (g0 == 'E') return (mask >> 26) & 1;
            if (g0 == 'M') return ((mask & ((1u << 26) - 1)) >> (l + 1)) ? 1 : 0;
            return (mask >> cIdx) & 1;
        };
        auto getRemCnt = [](uint32_t mask, int l) -> int {
            return popcnt32((mask & ((1u << 26) - 1)) >> (l + 1));
        };

        vector<string> out_words;
        out_words.reserve(words.size());
        string t_prev = "";
        double total_bits = 0.0;
        bool custom_root = (cfg.b0 != cfg.b);

        // Pre-split static vs dynamic (match) contexts
        vector<int> static_pos, dyn_pos;
        for (int i = 0; i < n_ctx; i++) {
            if (cfg.ctx_ids[i] >= 55 && cfg.ctx_ids[i] <= 66) dyn_pos.push_back(i);
            else static_pos.push_back(i);
        }

        // Scratch buffers for v()
        vector<uint32_t> x_slots(q_len);
        vector<float> q_vals(q_len);
        vector<float*> ws_ptrs(cfg.sel_ids.size());

        auto eval_v = [&](const string& g, const vector<uint32_t>& C_hashes,
                          const vector<string>& sel_strs, bool true_bit,
                          float acc, float surp, float lastP, float pE, float pM,
                          const string& mbKey) -> float {
            int qi = 0;
            uint32_t g0_char = (uint8_t)g[0];
            string g0_str(1, g[0]);
            for (int k = 0; k < n_ctx; k++) {
                uint32_t hh = fnv_hash(g, C_hashes[k]);
                uint32_t r = hh >> shift;
                uint8_t tag = (uint8_t)(hh & tag_mask);
                if (c_arr[r] != tag) {
                    c_arr[r] = tag;
                    n_arr[r] = 0.5f;
                    o_arr[r] = 0;
                    H_arr[r] = 0;
                }
                if (ctx_has_hist[k]) {
                    uint32_t j2 = fnv_hash(g0_str, (uint32_t)(k + H_arr[r] * 99)) >> shift;
                    x_slots[qi] = j2;
                    q_vals[qi++] = logf(1.0f / n_arr[j2] - 1.0f) * cfg.hist_scale;
                }
                x_slots[qi] = r;
                q_vals[qi++] = logf(1.0f / n_arr[r] - 1.0f);
            }
            if (cfg.use_cuml) {
                q_vals[qi++] = acc;
                q_vals[qi++] = surp;
                q_vals[qi++] = lastP;
                q_vals[qi++] = pE;
                q_vals[qi++] = pM;
            }
            q_vals[qi++] = cfg.bias_val;

            // Build seen-order selector if present
            int n_sel = (int)cfg.sel_ids.size();
            float logit = 0.0f;
            for (int si = 0; si < n_sel; si++) {
                int sid = cfg.sel_ids[si];
                const char* sp; int slen;
                StrBuf seen_sb;
                if (sid == 14) {
                    seen_sb.add(sel_strs[si]); // already has U[1]
                    if (cfg.seen_sel_mode == 1) {
                        int lim = min(14, cuml_start);
                        for (int j = 0; j < lim; j++) {
                            if (j) seen_sb.add(',');
                            seen_sb.add_bool(o_arr[x_slots[j]] == 0);
                        }
                    } else if (cfg.seen_sel_mode == 2) {
                        int cnt = 0;
                        for (int k = 0; k < min(7, n_ctx); k++) {
                            if (ctx_has_hist[k]) cnt++;
                            if (k) seen_sb.add(',');
                            seen_sb.add_bool(o_arr[x_slots[cnt]] == 0);
                            cnt++;
                        }
                    }
                    sp = seen_sb.buf; slen = seen_sb.len;
                } else {
                    sp = sel_strs[si].data(); slen = (int)sel_strs[si].size();
                }

                float* wv;
                if (cfg.w_hash_bits > 0) {
                    uint32_t wh = fnv_hash(sp, slen, (uint32_t)(si * 16777619u + 1)) & W_MASK;
                    wv = &w_flat[(size_t)wh * stride];
                } else {
                    uint64_t k64 = key64(sp, slen, si);
                    auto it = w_idx_map.find(k64);
                    if (it == w_idx_map.end()) {
                        uint32_t off = (uint32_t)w_pool.size();
                        w_pool.resize(off + stride, cfg.w_init);
                        w_pool[off + q_len] = 0.0f;
                        w_idx_map.emplace(k64, off);
                        wv = &w_pool[off];
                    } else {
                        wv = &w_pool[it->second];
                    }
                }
                ws_ptrs[si] = wv;
                for (int j = 0; j < q_len; j++) logit += wv[j] * q_vals[j];
            }

            float p = 0.99999f / (1.0f + expf(-logit));
            float pFinal = p;

            float* apm_a[4] = {nullptr, nullptr, nullptr, nullptr};
            int apm_qi = 0; float apm_frac = 0.0f;
            int n_apm = 0;
            if (cfg.apm_mode > 0) {
                float lg = max(-8.0f, min(7.999f, logit));
                float fq = (lg + 8.0f) * 2.0f;
                apm_qi = (int)fq;
                apm_frac = fq - apm_qi;
                apm_a[0] = getApm(0, key64(g.data(), (int)g.size(), 100));
                // U[1] and U[2] keys
                // Find U[1] and U[2] from sel_strs or pass directly -> let's use sel_strs[1], sel_strs[2] if present
                apm_a[1] = getApm(1, key64(sel_strs[1].data(), (int)sel_strs[1].size(), 101));
                apm_a[2] = getApm(2, key64(sel_strs[2].data(), (int)sel_strs[2].size(), 102));
                float p1 = apm_a[0][apm_qi] * (1.0f - apm_frac) + apm_a[0][apm_qi + 1] * apm_frac;
                float p2 = apm_a[1][apm_qi] * (1.0f - apm_frac) + apm_a[1][apm_qi + 1] * apm_frac;
                float p3 = apm_a[2][apm_qi] * (1.0f - apm_frac) + apm_a[2][apm_qi + 1] * apm_frac;
                if (cfg.apm_mode == 2) {
                    n_apm = 4;
                    apm_a[3] = getApm(3, key64(mbKey.data(), (int)mbKey.size(), 103));
                    float p4 = apm_a[3][apm_qi] * (1.0f - apm_frac) + apm_a[3][apm_qi + 1] * apm_frac;
                    pFinal = cfg.apm_w0 * p + cfg.apm_w1 * p1 + cfg.apm_w2 * p2 + cfg.apm_w3 * p3 + cfg.apm_w4 * p4;
                } else {
                    n_apm = 3;
                    float rem = 1.0f - cfg.apm_w4;
                    pFinal = (cfg.apm_w0 * p + cfg.apm_w1 * p1 + cfg.apm_w2 * p2 + cfg.apm_w3 * p3) / rem;
                }
                pFinal = max(1e-5f, min(0.99999f, pFinal));
            }

            double pb = true_bit ? (double)pFinal : (double)(1.0f - pFinal);
            total_bits -= log2(pb);
            float bf = true_bit ? 1.0f : 0.0f;

            // Update APM
            for (int i = 0; i < n_apm; i++) {
                float* a = apm_a[i];
                float c0 = min(a[33 + apm_qi], cfg.apm_cap);
                float c1 = min(a[33 + apm_qi + 1], cfg.apm_cap);
                a[apm_qi] += (bf - a[apm_qi]) * (1.0f - apm_frac) / (c0 + cfg.apm_off);
                a[apm_qi + 1] += (bf - a[apm_qi + 1]) * apm_frac / (c1 + cfg.apm_off);
                if (a[33 + apm_qi] < cfg.apm_cap) a[33 + apm_qi] += (1.0f - apm_frac);
                if (a[33 + apm_qi + 1] < cfg.apm_cap) a[33 + apm_qi + 1] += apm_frac;
            }

            // Update mixer weights
            for (int si = 0; si < n_sel; si++) {
                float* wv = ws_ptrs[si];
                float cnt = wv[q_len];
                cnt = (cnt != 0.0f) ? (cnt + cfg.lr_step) : cfg.lr_base;
                wv[q_len] = cnt;
                float e = (bf - p) * (cfg.lr_floor + 1.0f / cnt);
                for (int j = 0; j < q_len; j++) wv[j] += e * q_vals[j];
            }

            // Update counters
            int b_int = true_bit ? 1 : 0;
            for (int i = 0; i < cuml_start; i++) {
                uint32_t j = x_slots[i];
                H_arr[j] = (uint8_t)((H_arr[j] * 2 + 1 + b_int) & 255);
                if (o_arr[j] < 255) o_arr[j]++;
                n_arr[j] += (bf - n_arr[j]) / ((float)o_arr[j] + cfg.cnt_off);
            }

            return pFinal;
        };

        // Recursive DFS
        function<uint32_t(int, const string&, vector<int>, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)> dfs =
        [&](int nid, const string& s, vector<int> w_anc, uint32_t parentMask, uint32_t ancMask, uint32_t anc2Mask, uint32_t gpMask, uint32_t prevSibMask) -> uint32_t {
            int h = (int)s.size();
            int l = -1, k = 0;
            int r_idx = -1; // -1 represents JS undefined
            bool has_u = false;
            vector<uint32_t> C_hashes(n_ctx, 0);
            uint32_t myMask = 0;

            // Precompute matches for this node
            int matchMask = -1, matchLen = 0, matchK = -1;
            int matchMask2 = -1, matchLen2 = 0;
            int sMatchMask = -1, sMatchMask2 = -1, sMatchOr = -1, sMatchLen = 0;
            string matchPref;
            if (need_match) {
                for (int kk = 1; kk <= h - 2; kk++) {
                    int mm = getNM(s.data() + kk, h - kk);
                    if (mm >= 0) {
                        if (matchMask < 0) {
                            matchMask = mm; matchLen = h - kk; matchK = kk;
                            matchPref = s.substr(0, kk);
                        } else {
                            matchMask2 = mm; matchLen2 = h - kk;
                            break;
                        }
                    }
                }
                for (int L = h - 1; L >= 3; L--) {
                    int m1, m2, mor;
                    if (getSM(s.data() + (h - L), L, m1, m2, mor)) {
                        sMatchMask = m1; sMatchMask2 = m2; sMatchOr = mor; sMatchLen = L;
                        break;
                    }
                }
            }

            int lcp = 0;
            auto calcLcp = [&]() {
                int lim = min(h, (int)t_prev.size());
                int i = 0;
                while (i < lim && s[i] == t_prev[i]) i++;
                lcp = i;
            };
            calcLcp();

            auto compute_static = [&]() {
                if (has_u) return;
                has_u = true;
                calcLcp();
                int w0 = w_anc[0], w1 = w_anc[1];
                string p_str = js_slice(s, w0);
                string tl = js_slice(t_prev, lcp);
                string sl = js_slice(s, lcp);
                string s1 = js_slice(s, -1), s2 = js_slice(s, -2), s3 = js_slice(s, -3);
                string ph8;
                bool ph_ready = false;
                auto ensure_ph = [&]() { if (!ph_ready) { ph8 = toPhon(js_slice(s, -8)); ph_ready = true; } };

                // Family helper: out_words.slice(-3).slice(r - out_words.length || 9)
                auto fam_str = [&](int len_lim) -> string {
                    int on = (int)out_words.size();
                    int s3_start = max(0, on - 3);
                    int s3_len = on - s3_start;
                    int off = (r_idx < 0) ? 9 : ((r_idx - on) ? (r_idx - on) : 9);
                    int sub_start = off < 0 ? max(0, s3_len + off) : min(s3_len, off);
                    string res;
                    for (int idx = sub_start; idx < s3_len; idx++) {
                        if (idx > sub_start) res.push_back(',');
                        const string& ow = out_words[s3_start + idx];
                        if (len_lim < 0) res += js_slice(ow, h);
                        else res += js_slice(ow, h, h + len_lim);
                    }
                    return res;
                };
                auto z_slice_map = [&](int nlast, int a, int b_end) -> string {
                    int on = (int)out_words.size();
                    int st = max(0, on - nlast);
                    string res;
                    for (int idx = st; idx < on; idx++) {
                        if (idx > st) res.push_back(',');
                        res += js_slice(out_words[idx], a, b_end);
                    }
                    return res;
                };

                string l_str = to_string(l);
                string k_str = to_string(k);
                string h_str = to_string(h);

                for (int pos : static_pos) {
                    int id = cfg.ctx_ids[pos];
                    string str;
                    switch (id) {
                        case 0: str = s1; break;
                        case 1: str = s2; break;
                        case 2: str = s3; break;
                        case 3: str = js_slice(s, -4); break;
                        case 4: str = js_slice(s, -5); break;
                        case 5: str = js_slice(s, -6); break;
                        case 6: str = js_slice(s, -7); break;
                        case 7: str = p_str + "^" + l_str; break;
                        case 8: str = js_slice(s, w0 - 1) + "^" + l_str; break;
                        case 9: str = js_slice(s, w1) + "^" + l_str; break;
                        case 10: str = h_str + s1 + "^" + l_str; break;
                        case 11: str = js_substr(t_prev, h, 3) + s2 + "^" + l_str; break;
                        case 12: str = to_string(w0) + "," + h_str + "^" + l_str; break;
                        case 13: str = js_slice(t_prev, h) + "^" + l_str; break;
                        case 14: str = js_char(t_prev, h) + js_slice(s, -4) + "^" + l_str; break;
                        case 15: str = js_slice(t_prev, -2) + s1 + "^" + l_str; break;
                        case 16: {
                            string sub = js_slice(s, -10);
                            for (char& ch : sub) ch = (ch=='a'||ch=='e'||ch=='i'||ch=='o'||ch=='u') ? '0' : '1';
                            str = sub + "^" + l_str;
                            break;
                        }
                        case 17: str = fam_str(-1) + "^" + l_str; break;
                        case 18: str = p_str + k_str + "^" + l_str; break;
                        case 19: str = s3 + k_str + "^" + l_str; break;
                        case 20: str = s1 + k_str + "^" + l_str; break;
                        case 21: str = fam_str(2) + "^" + l_str; break;
                        case 22: str = p_str; break;
                        case 23: str = s2 + h_str; break;
                        case 24: str = z_slice_map(3, h, h + 3) + s2; break;
                        case 25: str = js_slice(s, -5) + l_str; break;
                        case 26: str = z_slice_map(2, h - 1, h + 2) + p_str; break;
                        case 27: str = p_str + h_str; break;
                        case 28: str = z_slice_map(3, h - 2, h + 1); break;
                        case 29: {
                            string ws;
                            for (size_t wi = 0; wi < w_anc.size(); wi++) {
                                if (wi) ws.push_back(',');
                                ws += to_string(w_anc[wi]);
                            }
                            str = ws + s1;
                            break;
                        }
                        // LCP
                        case 30: str = to_string(lcp) + "^" + js_slice(tl, 0, 3) + s2; break;
                        case 31: str = tl + "^" + sl; break;
                        case 32: str = to_string(h - lcp) + "^" + js_slice(tl, 0, 3) + "^" + sl; break;
                        case 33: str = tl + "^" + l_str; break;
                        case 34: str = sl + "^" + js_char(t_prev, lcp); break;
                        case 35: str = js_slice(t_prev, lcp - 1, lcp + 3) + "^" + s2; break;
                        // Masks
                        case 36: str = to_string(myMask) + "^" + p_str; break;
                        case 37: str = to_string(ancMask) + "^" + p_str; break;
                        case 38: str = to_string(ancMask) + "^" + s2; break;
                        case 39: str = to_string(parentMask) + "^" + s2; break;
                        case 40: str = to_string(myMask) + "^" + s2; break;
                        case 41: str = to_string(myMask) + "^" + l_str; break;
                        case 42: str = to_string(ancMask) + "^" + to_string(h - w0) + s1; break;
                        case 43: str = to_string(parentMask) + "^" + p_str; break;
                        case 44: str = to_string(gpMask) + "^" + s2; break;
                        case 45: str = to_string(prevSibMask) + "^" + s2; break;
                        // Phonetic
                        case 46: ensure_ph(); str = ph8; break;
                        case 47: ensure_ph(); str = js_slice(ph8, -5) + s1; break;
                        case 48: ensure_ph(); str = js_slice(ph8, -4) + "^" + l_str; break;
                        case 49: str = toPhon(p_str) + "^" + l_str; break;
                        case 50: str = toPhon(s3) + "^" + toPhon(js_slice(tl, 0, 3)); break;
                        // Extra LCP2
                        case 51: str = z_slice_map(2, lcp, lcp + 4) + "^" + sl; break;
                        case 52: str = z_slice_map(3, lcp, lcp + 2) + "^" + s2; break;
                        case 53: str = string(lcp == w0 ? "1" : "0") + "^" + js_slice(tl, 0, 3) + "^" + sl; break;
                        case 54: str = to_string(myMask) + "^" + js_slice(tl, 0, 3); break;
                        // Extra
                        case 67: str = to_string(anc2Mask) + "^" + s2; break;
                        case 68: str = js_slice(s, 0, 2) + s3; break;
                        case 69: str = to_string(myMask) + "^" + to_string(ancMask); break;
                    }
                    string full = to_string(pos) + str;
                    C_hashes[pos] = fnv_hash(full);
                }
            };

            vector<string> sel_strs(cfg.sel_ids.size());
            auto callV = [&](const string& g, bool true_bit, int cIdx = -1,
                             float acc = 0, float surp = 0, float lastP = 0, float pE = 0, float pM = 0) -> float {
                compute_static();
                int w0 = w_anc[0];
                string p_str = js_slice(s, w0);
                string s1 = js_slice(s, -1), s2 = js_slice(s, -2), s3 = js_slice(s, -3);
                char g0 = g[0];
                string g0s(1, g0);

                // Compute dynamic match bits
                int mb = matchMask >= 0 ? getMatchBit(matchMask, g0, l, cIdx) : 2;
                int smb = sMatchMask >= 0 ? getMatchBit(sMatchMask, g0, l, cIdx) : 2;
                int somb = sMatchOr >= 0 ? getMatchBit(sMatchOr, g0, l, cIdx) : 2;
                int mb2 = matchMask2 >= 0 ? getMatchBit(matchMask2, g0, l, cIdx) : 2;
                int smb2 = sMatchMask2 >= 0 ? getMatchBit(sMatchMask2, g0, l, cIdx) : 2;
                int amb = 2;
                if (need_match && (int)t_prev.size() >= h && h >= 2) {
                    int pa = getNM(t_prev.data(), h);
                    if (pa >= 0) amb = getMatchBit(pa, g0, l, cIdx);
                }
                int psm = prevSibMask ? getMatchBit(prevSibMask, g0, l, cIdx) : 2;

                for (int pos : dyn_pos) {
                    int id = cfg.ctx_ids[pos];
                    string str;
                    switch (id) {
                        case 55: str = matchMask >= 0 ? ("M0" + to_string(mb) + "_" + to_string(min(matchLen, 9))) : "M0N"; break;
                        case 56: str = matchMask >= 0 ? ("M1" + to_string(mb) + "_" + matchPref + "_" + to_string(min(matchLen, 6))) : "M1N"; break;
                        case 57: {
                            if (matchMask >= 0) {
                                int pm0 = getNM(matchPref.data(), (int)matchPref.size());
                                int piw = pm0 >= 0 ? ((pm0 >> 26) & 1) : 2;
                                str = "M2" + to_string(mb) + "_" + to_string(piw) + "_" + to_string(min(matchLen, 9));
                            } else str = "M2N";
                            break;
                        }
                        case 58: str = matchMask >= 0 ? ("M3" + to_string(mb) + "_" + to_string(min(matchLen, 9)) + "_" + to_string(min(getRemCnt(matchMask, l), 4))) : "M3N"; break;
                        case 59: str = matchMask >= 0 ? ("M4" + to_string(mb) + "_" + to_string(min(matchLen, 9)) + "_" + s2) : "M4N"; break;
                        case 60: str = sMatchMask >= 0 ? ("S0" + to_string(smb) + "_" + to_string(somb) + "_" + to_string(min(sMatchLen, 10))) : "S0N"; break;
                        case 61: str = sMatchMask >= 0 ? ("S1" + to_string(smb) + "_" + to_string(min(sMatchLen, 10)) + "_" + to_string(min(getRemCnt(sMatchMask, l), 4))) : "S1N"; break;
                        case 62: str = sMatchMask >= 0 ? ("S2" + to_string(smb) + "_" + to_string(min(sMatchLen, 10)) + "_" + to_string(l)) : "S2N"; break;
                        case 63: str = "V0" + to_string(mb2) + "_" + to_string(min(matchLen2, 7)); break;
                        case 64: str = "V1" + to_string(smb2) + "_" + to_string(min(sMatchLen, 8)); break;
                        case 65: str = "V2" + to_string(amb) + "_" + to_string(min(h - lcp, 5)); break;
                        case 66: str = "V3" + to_string(psm) + "_" + s2; break;
                    }
                    C_hashes[pos] = fnv_hash(str);
                }

                // Build selector strings
                string u1 = g0s + to_string(min(h, 9));
                for (size_t si = 0; si < cfg.sel_ids.size(); si++) {
                    int sid = cfg.sel_ids[si];
                    switch (sid) {
                        case 0: sel_strs[si] = g; break;
                        case 1: sel_strs[si] = u1; break;
                        case 2: sel_strs[si] = g0s + to_string(min((int)p_str.size(), 6)); break;
                        case 3: sel_strs[si] = g + s2; break;
                        case 4: sel_strs[si] = g + js_slice(p_str, 0, 3) + to_string(l); break;
                        case 5: sel_strs[si] = g + s3; break;
                        case 6: sel_strs[si] = g0s + s2 + to_string(l); break;
                        case 7: sel_strs[si] = g0s + js_char(t_prev, h); break;
                        case 8: sel_strs[si] = g + to_string(min(h - w0, 2)) + s1; break;
                        case 9: {
                            int on = (int)out_words.size();
                            int st = max(0, on - 3);
                            string res = g;
                            for (int idx = st; idx < on; idx++) {
                                if (idx > st) res.push_back(',');
                                if (h < (int)out_words[idx].size()) res.push_back(out_words[idx][h]);
                            }
                            sel_strs[si] = res;
                            break;
                        }
                        case 10: sel_strs[si] = g + js_slice(s, -4); break;
                        case 11: sel_strs[si] = g + js_slice(t_prev, h, h + 2) + s1; break;
                        case 12: sel_strs[si] = g0s + js_slice(s, -5); break;
                        case 13: sel_strs[si] = g + js_slice(p_str, -3); break;
                        case 14: sel_strs[si] = u1; break;
                        case 15: sel_strs[si] = matchMask >= 0 ? (g0s + "M" + to_string(mb) + to_string(min(matchLen, 7))) : (g0s + "MN"); break;
                        case 16: sel_strs[si] = sMatchMask >= 0 ? (g0s + "S" + to_string(smb) + to_string(somb) + to_string(min(sMatchLen, 8))) : (g0s + "SN"); break;
                        case 17: sel_strs[si] = g0s + "D" + to_string(min(h - lcp, 6)) + (lcp < (int)t_prev.size() ? string(1, t_prev[lcp]) : ""); break;
                        case 18: sel_strs[si] = g + "D" + to_string(min(h - lcp, 4)) + js_slice(s, lcp, lcp + 2); break;
                        case 19: sel_strs[si] = g0s + "K" + to_string(myMask & 31) + to_string(min(k, 4)); break;
                        case 20: sel_strs[si] = g0s + "Q" + to_string(ancMask & 31) + to_string(min((int)p_str.size(), 4)); break;
                        case 21: {
                            if (g0 == 'L') sel_strs[si] = "LA" + to_string(min((int)(acc * 4.0f), 8)) + "_" + to_string(min((int)(pM * 4.0f), 3));
                            else sel_strs[si] = g0s + "A" + to_string(min((int)(pE * 4.0f), 3));
                            break;
                        }
                        case 22: sel_strs[si] = g0s + "P" + toPhon(s3); break;
                        case 23: sel_strs[si] = g + "F" + toPhon(s2); break;
                        case 24: sel_strs[si] = g0s + "J" + to_string(mb) + to_string(smb) + to_string(amb); break;
                        case 25: sel_strs[si] = g + "B" + to_string(myMask & 15); break;
                        case 26: sel_strs[si] = g0s + "C" + to_string(min(h - lcp, 5)) + (lcp == w0 ? "1" : "0"); break;
                        case 27: sel_strs[si] = g0s + "M" + to_string(mb) + to_string(min(matchLen, 5)) + "S" + to_string(smb); break;
                    }
                }

                string mbKey = g0s + (matchMask >= 0 ? ("M" + to_string(mb)) : "N") + (sMatchMask >= 0 ? to_string(smb) : "");
                return eval_v(g, C_hashes, sel_strs, true_bit, acc, surp, lastP, pE, pM, mbKey);
            };

            const Node& nd = nodes[nid];
            bool e = false;
            float pE = 0.5f;
            if (!s.empty()) {
                pE = callV("E", nd.is_word);
                e = nd.is_word;
            }
            if (e) {
                myMask |= (1u << 26);
                t_prev = s;
                w_anc.insert(w_anc.begin(), h);
                has_u = false;
                out_words.push_back(s);
            }
            r_idx = (int)out_words.size();

            if (s.empty() && custom_root) {
                uint32_t psm = 0;
                for (auto& pr : nd.ch) {
                    psm = dfs(pr.second, string(1, pr.first), w_anc, 0, 0, 0, 0, psm);
                }
                return 0;
            }

            uint32_t nextAncMask = e ? myMask : ancMask;
            uint32_t nextAnc2Mask = e ? ancMask : anc2Mask;
            uint32_t childPrevMask = 0;
            for (;;) {
                bool has_ch = k < (int)nd.ch.size();
                float pM = 1.0f;
                if (!(!k && !e && !s.empty())) {
                    string mkey = "M";
                    if (s.empty()) mkey += ""; // JS: e = ''
                    else mkey += (e ? "true" : "false");
                    mkey += (!k ? "true" : "false");
                    pM = callV(mkey, has_ch, -1, 0, 0, 0, pE, 0);
                }
                if (!has_ch) break;
                char ch_c = nd.ch[k].first;
                int ch_nid = nd.ch[k].second;
                int r_ch = rank[(int)ch_c];
                int c = l;
                float acc = 0.0f, surp = 0.0f, lastP = 0.0f;
                while (++c < 25) {
                    bool is_hit = (c == r_ch);
                    string lkey = "L"; lkey.push_back(cfg.b[c]);
                    float pL = callV(lkey, is_hit, c, acc, surp, lastP, pE, pM);
                    if (is_hit) break;
                    acc += pL;
                    surp -= logf(max(1e-6f, 1.0f - pL));
                    lastP = pL;
                }
                myMask |= (1u << r_ch);
                if (e) nextAncMask = myMask;
                childPrevMask = dfs(ch_nid, s + ch_c, w_anc, myMask, nextAncMask, nextAnc2Mask, parentMask, childPrevMask);
                l = r_ch;
                has_u = false;
                k++;
            }

            if (need_match && h >= 1) {
                setNM(s.data(), h, myMask);
                int maxL = min(h, 12);
                for (int L = maxL; L >= 3; L--) {
                    setSM(s.data() + (h - L), L, myMask);
                }
            }
            return myMask;
        };

        dfs(0, "", {0, 0}, 0, 0, 0, 0, 0);
        auto t1 = chrono::steady_clock::now();
        if (out_sec) *out_sec = chrono::duration<double>(t1 - t0).count();
        if (out_wkeys) *out_wkeys = (int)w_idx_map.size();
        return total_bits / log2(144.0);
    }
};

// Parse comma-separated int list
vector<int> parse_ints(const string& s) {
    vector<int> res;
    stringstream ss(s);
    string item;
    while (getline(ss, item, ',')) {
        if (!item.empty()) res.push_back(stoi(item));
    }
    return res;
}

int main(int argc, char** argv) {
    string wl = "/Users/senokay/Works/git/golfhorse/wordlist.asc/wordlist.asc";
    Simulator sim(wl);
    string mode = argc > 1 ? argv[1] : "verify";

    if (mode == "verify") {
        Config cfg;
        for (int i = 0; i < 30; i++) cfg.ctx_ids.push_back(i);
        for (int i = 0; i <= 14; i++) cfg.sel_ids.push_back(i);
        double sec; int wkeys;
        double res = sim.run(cfg, &sec, &wkeys);
        printf("baseline verify: ideal144=%.2f (expected 80466.21) sec=%.2f wkeys=%d\n", res, sec, wkeys);

        // Also test flat weight hash tables 1<<18..1<<21
        for (int wb : {18, 19, 20, 21}) {
            cfg.w_hash_bits = wb;
            double res2 = sim.run(cfg, &sec, &wkeys);
            printf("  w_hash_bits=%d: ideal144=%.2f (diff=%+.2f) sec=%.2f\n", wb, res2, res2 - res, sec);
        }
    } else if (mode == "sweep") {
        // Test full expanded feature set + variations fast!
        Config base;
        base.b0 = "stacflghwvebkmyrpdinoujqzx";
        base.w_init = -0.0018f;
        base.lr_floor = 1.0f / 14000.0f;
        base.lr_step = 55.0f;
        base.lr_base = 1400.0f;
        base.use_cuml = true;
        base.apm_mode = 2;
        base.match_hash_bits = 22;
        for (int i = 0; i <= 50; i++) base.ctx_ids.push_back(i);
        for (int i = 55; i <= 66; i++) base.ctx_ids.push_back(i);
        for (int i = 0; i <= 21; i++) base.sel_ids.push_back(i);

        auto run_tag = [&](const string& tag, const Config& c) {
            double sec; int wk;
            double v = sim.run(c, &sec, &wk);
            printf("%-22s ideal144=%8.2f  sec=%5.2f  wkeys=%d\n", tag.c_str(), v, sec, wk);
            fflush(stdout);
            return v;
        };

        run_tag("full_14k_hash22", base);

        // Test exact map vs hash22 vs hash21 vs hash20 for match
        { Config c = base; c.match_hash_bits = 0; run_tag("full_exact_match", c); }
        { Config c = base; c.match_hash_bits = 21; run_tag("full_match_21", c); }
        { Config c = base; c.match_hash_bits = 20; run_tag("full_match_20", c); }

        // Test flat weight hash 19, 20, 21
        { Config c = base; c.w_hash_bits = 20; run_tag("full_whash_20", c); }
        { Config c = base; c.w_hash_bits = 21; run_tag("full_whash_21", c); }

        // Test LR sweep on full
        { Config c = base; c.lr_floor = 1.0f/16000; c.lr_step = 65; c.lr_base = 1600; c.w_init = -0.0015f; run_tag("full_lr_16k", c); }
        { Config c = base; c.lr_floor = 1.0f/18000; c.lr_step = 75; c.lr_base = 1800; c.w_init = -0.0013f; run_tag("full_lr_18k", c); }
        { Config c = base; c.lr_floor = 1.0f/22000; c.lr_step = 90; c.lr_base = 2200; c.w_init = -0.0010f; run_tag("full_lr_22k", c); }

        // Test extra LCP2 + phon8 + extra sels + extra masks
        { Config c = base; for (int id : {51,52,53,54}) c.ctx_ids.push_back(id); run_tag("plus_lcp2", c); }
        { Config c = base; c.phon_mode = 8; run_tag("plus_phon8", c); }
        { Config c = base; for (int id : {22,23,24,25,26,27}) c.sel_ids.push_back(id); run_tag("plus_sels6", c); }
        { Config c = base; for (int id : {67,68,69}) c.ctx_ids.push_back(id); run_tag("plus_extra3", c); }
        { Config c = base; c.apm_mode = 0; run_tag("no_apm", c); }
        { Config c = base; c.use_cuml = false; c.sel_ids.erase(find(c.sel_ids.begin(), c.sel_ids.end(), 21)); run_tag("no_cuml", c); }

        // Super combo
        {
            Config c = base;
            c.phon_mode = 8;
            for (int id : {51,52,53,54,67,68,69}) c.ctx_ids.push_back(id);
            for (int id : {22,23,24,25,26,27}) c.sel_ids.push_back(id);
            c.lr_floor = 1.0f/18000; c.lr_step = 75; c.lr_base = 1800; c.w_init = -0.0012f;
            run_tag("super_all", c);
        }
    }
    return 0;
}
