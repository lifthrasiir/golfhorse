// b4/sim4.cpp — Exact v12l C++ simulator + fast feature/mixer/morph experiment harness
// Compile: /opt/homebrew/opt/llvm/bin/clang++ -O3 -mcpu=native -std=c++20 -pthread b4/sim4.cpp -o b4/sim4
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

using namespace std;

static inline uint32_t fnv_hash(const char* s, int len, uint32_t h = 0) {
    for (int k = len; k--;) h = (h ^ (uint8_t)s[k]) * 16777619u;
    return h;
}
static inline uint32_t fnv_hash(const string& s, uint32_t h = 0) {
    return fnv_hash(s.data(), (int)s.size(), h);
}
static inline int popcnt32(uint32_t x) { return __builtin_popcount(x); }
static inline int pop4(uint32_t x) { int c = __builtin_popcount(x); return c > 4 ? 4 : c; }

static inline string js_slice(const string& s, int start, int end = 1000000) {
    int n = (int)s.size();
    if (start < 0) start = max(0, n + start);
    if (start > n) start = n;
    if (end < 0) end = max(0, n + end);
    if (end > n) end = n;
    if (end <= start) return "";
    return s.substr(start, end - start);
}
static inline string js_char(const string& s, int idx) {
    if (idx < 0 || idx >= (int)s.size()) return "undefined";
    return string(1, s[idx]);
}

static char PHON6[128];
static void init_phon() {
    memset(PHON6, '9', 128);
    for (char c : string("aeiou")) PHON6[(int)c] = '0';
    PHON6['y'] = '1';
    for (char c : string("sxzc")) PHON6[(int)c] = '2';
    for (char c : string("tdnlr")) PHON6[(int)c] = '3';
    for (char c : string("pbmfvw")) PHON6[(int)c] = '4';
    for (char c : string("gkhjq")) PHON6[(int)c] = '5';
}
static string toPhon(const string& s) {
    string r(s.size(), '9');
    for (size_t i = 0; i < s.size(); i++) r[i] = PHON6[(uint8_t)s[i]];
    return r;
}

struct Node { bool is_word = false; vector<pair<char, int>> ch; };

struct WordlistData {
    vector<string> words;
    vector<Node> base_nodes;
    WordlistData(const string& path) {
        init_phon();
        ifstream f(path);
        string line;
        while (getline(f, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (!line.empty()) words.push_back(line);
        }
        base_nodes.reserve(260000);
        base_nodes.push_back(Node());
        for (const auto& w : words) {
            int cur = 0;
            for (char ch : w) {
                int nxt = -1;
                for (auto& pr : base_nodes[cur].ch) if (pr.first == ch) { nxt = pr.second; break; }
                if (nxt < 0) { nxt = (int)base_nodes.size(); base_nodes.push_back(Node()); base_nodes[cur].ch.push_back({ch, nxt}); }
                cur = nxt;
            }
            base_nodes[cur].is_word = true;
        }
    }
};

struct Config {
    string name;
    string b = "seyirlnouatgmdcphbwfvqjxzk";
    string b0 = "vctlgsfwhbkjmpadyeirzoqnux";
    float w_init = -0.0013f;
    float lr_floor = 1.0f / 20000.0f;
    float lr_step = 30.0f;
    float lr_base = 1600.0f;
    // Optional split lr for F-keyed (dense) vs y-keyed (sparse) selectors
    float y_lr_mult = 1.0f;
    float f_lr_mult = 1.0f;
    // Optional per-decision-type lr multiplier
    float lr_e_mult = 1.0f, lr_m_mult = 1.0f, lr_l_mult = 1.0f;
    float w_decay = 0.0f;

    float hist_scale = 0.5f;
    float cnt_off = 0.18f;
    float hist_off = -1.0f; // <0 = same as cnt_off
    float bias_val = -5.0f;
    int suf_max_len = 9;
    int suf_start_h = 0; // 0: start at h-1 (v12l), 1: start at h (full s match in m!)
    int suf_overwrite_mode = 0; // 0: always, 1: skip leaf overwrite if exists, 2: keep higher popcnt
    int suf_3state = 0; // 0: q(d), 1: q(d)+q(dOr), 2: q(d)+q(dOr)+q(dAnd)
    int o_cap = 255;
    int hist_o_cap = -1; // <0 = same as o_cap
    int hist_mask = 63;
    int hist_mode = 0; // 0: k&hist_mask, 1: non-colliding o==0?0:(k&63)+1, 2: o<6?k:64+(k&63), 3: (k&63)+64*(o>6), 4: (k&31)+32*min(o>>2,3)
    int hist_key_mode = 0; // 0: g0, 1: g for e/m and g0 for l, 2: g for m and g0 for e/l, 3: g0 + (g0=='l' && cIdx<5 ? 1 : 0)
    int seen_extra = 0; // 0: prim7 (v12l), 1: prim7 + has_f + has_d, 2: prim7 + has_f + has_d + has_e, 3: prim7 + has_f
    int sse_mode = 0; // 0: off, 1: 1-tbl (g0), 2: 2-tbl (g0 + g), 3: 1-tbl (g)
    float sse_blend = 0.25f;
    float sse_rate = 16.0f;
    float cnt_conf_a = 0.0f; // if >0, scale primary q by (1 - a/(o+a+1))
    float n_init_0 = 0.5f; // counter init
    int l_min_len = 2; // v12l: o < h-1 => min matched len 2

    vector<int> ctx_ids;
    vector<int> sel_ids;
    bool report_sel_keys = false;
};

struct EvalResult {
    double ideal144 = 0.0;
    size_t total_wkeys = 0;
    vector<size_t> per_sel_keys;
};

// Note: exact v12l bit layout:
// bit 0 = E (is_word), bit (c+1) = child c (c in 0..25)
// q(x): x ? (F=='e' ? x&1 : F=='m' ? !!(x>>>(U+2)) : (x>>>(c+1))&1) : 2
// j(x>>>(U+2)): pop4(x >>> (U+2))
static inline int getMatchBitV12(uint32_t mask, char g0, int U, int cIdx) {
    if (!mask) return 2;
    if (g0 == 'e') return mask & 1;
    if (g0 == 'm') return (mask >> (U + 2)) ? 1 : 0;
    return (mask >> (cIdx + 1)) & 1;
}
static inline int getRemV12(uint32_t mask, int U) {
    return pop4(mask >> (U + 2));
}

struct WorkerMem {
    vector<Node> nodes;
    vector<float> n_arr;
    vector<uint16_t> o_arr;
    vector<uint8_t> c_arr;
    vector<uint8_t> H_arr;
    WorkerMem(const WordlistData& wd) : nodes(wd.base_nodes) {
        uint32_t M = 1u << 28;
        n_arr.resize(M); o_arr.resize(M); c_arr.resize(M); H_arr.resize(M);
    }

    EvalResult eval(const Config& cfg) {
        EvalResult res;
        int rank[128], rank0[128];
        for (int i = 0; i < 26; i++) { rank[(int)cfg.b[i]] = i; rank0[(int)cfg.b0[i]] = i; }
        sort(nodes[0].ch.begin(), nodes[0].ch.end(), [&](auto& a, auto& bb) { return rank0[(int)a.first] < rank0[(int)bb.first]; });
        for (size_t i = 1; i < nodes.size(); i++)
            if (nodes[i].ch.size() > 1)
                sort(nodes[i].ch.begin(), nodes[i].ch.end(), [&](auto& a, auto& bb) { return rank[(int)a.first] < rank[(int)bb.first]; });

        uint32_t M = 1u << 28;
        fill(n_arr.begin(), n_arr.end(), cfg.n_init_0);
        memset(o_arr.data(), 0, M * sizeof(uint16_t));
        memset(c_arr.data(), 0, M);
        memset(H_arr.data(), 0, M);

        unordered_map<string, uint32_t> l_map, m_map, mor_map, mand_map, m2_map;
        l_map.reserve(300000); m_map.reserve(1000000);
        bool need_mor = (cfg.suf_3state >= 1);
        bool need_mand = (cfg.suf_3state >= 2);
        bool need_m2 = false;
        bool need_morph = false;
        bool need_wa = false;
        bool need_f2 = false;
        for (int id : cfg.ctx_ids) {
            if (id >= 100 && id <= 109) need_morph = true;
            if (id == 110 || id == 111) need_mor = true;
            if (id == 112) need_m2 = true;
            if (id == 89) need_wa = true;
            if (id == 88) need_f2 = true;
        }
        for (int id : cfg.sel_ids) {
            if (id >= 100 && id <= 109) need_morph = true;
            if (id == 110 || id == 111) need_mor = true;
            if (id == 112) need_m2 = true;
            if (id == 44) need_wa = true;
            if (id == 43) need_f2 = true;
        }
        if (need_mor) mor_map.reserve(1000000);
        if (need_mand) mand_map.reserve(1000000);
        if (need_m2) m2_map.reserve(1000000);

        int n_ctx = (int)cfg.ctx_ids.size();
        int q_len = n_ctx * 2 + 1;
        int stride = q_len + 1;
        int n_sel = (int)cfg.sel_ids.size();

        vector<int> static_pos, dyn_pos;
        for (int i = 0; i < n_ctx; i++) {
            int id = cfg.ctx_ids[i];
            if ((id >= 50 && id <= 62) || (id >= 72 && id <= 130)) dyn_pos.push_back(i);
            else static_pos.push_back(i);
        }

        unordered_map<uint64_t, uint32_t> w_idx_map;
        vector<float> w_pool;
        w_idx_map.reserve(1600000);
        w_pool.reserve((size_t)1500000 * stride);
        vector<size_t> per_sel_keys(n_sel, 0);

        auto key64 = [](const char* s, int len, int sel_idx) -> uint64_t {
            uint32_t h1 = fnv_hash(s, len, (uint32_t)(sel_idx * 2654435761u + 1));
            uint32_t h2 = fnv_hash(s, len, (uint32_t)(sel_idx * 2246822519u + 0x9e3779b9u));
            return ((uint64_t)h1 << 32) | h2;
        };

        // Optional SSE tables: 32 logit bins * context
        const int SSE_BINS = 33;
        unordered_map<uint32_t, array<float, SSE_BINS>> sse1, sse2;
        unordered_map<uint32_t, array<float, SSE_BINS>> sse1n, sse2n;
        auto get_sse = [&](unordered_map<uint32_t, array<float, SSE_BINS>>& tbl, uint32_t key) -> array<float, SSE_BINS>& {
            auto it = tbl.find(key);
            if (it != tbl.end()) return it->second;
            auto& arr = tbl[key];
            for (int i = 0; i < SSE_BINS; i++) {
                float x = (i - 16) * 0.5f;
                arr[i] = 1.0f / (1.0f + expf(-x));
            }
            return arr;
        };

        vector<string> out_words; out_words.reserve(110000);
        string t_prev = "";
        double total_bits = 0.0;
        vector<uint32_t> x_slots(n_ctx * 2);
        vector<float> q_vals(q_len);
        vector<float*> ws_ptrs(n_sel);

        // Identify which selectors are F-keyed vs y-keyed for optional split LR
        auto is_F_sel = [](int sid) -> bool {
            // F-keyed in v12l: 1,2,6,12,19,22,26,51,28,36,37,14, and new F-keyed ones
            if (sid == 1 || sid == 2 || sid == 6 || sid == 12 || sid == 19 || sid == 22 ||
                sid == 26 || sid == 51 || sid == 28 || sid == 36 || sid == 37 || sid == 14 ||
                sid == 44 || sid == 45 || sid == 46 || sid == 47 || sid == 48 || sid == 50 ||
                sid == 54 || sid == 55 || sid == 100 || sid == 102 || sid == 104 || sid == 106 ||
                sid == 110 || sid == 111 || sid == 115 || sid == 117 || sid == 120) return true;
            return false;
        };

        auto eval_v = [&](const string& g, const vector<uint32_t>& C_hashes,
                          const vector<string>& sel_strs, bool true_bit, const string& u0_str,
                          int extra_seen_bits, int cIdx) {
            uint8_t g0 = (uint8_t)g[0];
            uint8_t g1 = (uint8_t)g[1];
            uint32_t seen_b = 0;
            for (int u = n_ctx - 1; u >= 0; u--) {
                uint32_t s_h = ((C_hashes[u] ^ g1) * 16777619u ^ g0) * 16777619u;
                uint32_t idx = s_h >> 4;
                uint8_t tag = (uint8_t)(s_h & 15);
                if (c_arr[idx] != tag) {
                    c_arr[idx] = tag;
                    n_arr[idx] = cfg.n_init_0;
                    o_arr[idx] = 0;
                    H_arr[idx] = 0;
                }
                int j = u * 2 + 1;
                x_slots[j] = idx;
                float qv = logf(1.0f / n_arr[idx] - 1.0f);
                if (cfg.cnt_conf_a > 0.0f && o_arr[idx] > 0) {
                    qv *= (1.0f - cfg.cnt_conf_a / ((float)o_arr[idx] + cfg.cnt_conf_a + 1.0f));
                }
                q_vals[j] = qv;

                uint32_t hk = H_arr[idx] & (uint32_t)cfg.hist_mask;
                if (cfg.hist_mode == 1) hk = (o_arr[idx] == 0) ? 0u : ((H_arr[idx] & 63u) + 1u);
                else if (cfg.hist_mode == 2) hk = (o_arr[idx] < 6) ? (uint32_t)H_arr[idx] : (64u + (H_arr[idx] & 63u));
                else if (cfg.hist_mode == 3) hk = (H_arr[idx] & 63u) + (o_arr[idx] > 6 ? 64u : 0u);
                else if (cfg.hist_mode == 4) { int ob = min((int)(o_arr[idx] >> 2), 3); hk = (H_arr[idx] & 31u) + (uint32_t)ob * 32u; }
                else if (cfg.hist_mode == 5) hk = (H_arr[idx] & 63u) + (o_arr[idx] == 0 ? 0u : (o_arr[idx] < 5 ? 64u : 128u));

                uint32_t h_g = g0;
                if (cfg.hist_key_mode == 1) h_g = (g0 == 'l') ? (uint32_t)g0 : ((uint32_t)g0 * 257u + g1);
                else if (cfg.hist_key_mode == 2) h_g = (g0 == 'm') ? ((uint32_t)g0 * 257u + g1) : (uint32_t)g0;
                else if (cfg.hist_key_mode == 3) h_g = (g0 == 'l') ? ((uint32_t)g0 + (cIdx < 5 ? 256u : 0u)) : ((uint32_t)g0 * 257u + g1);

                uint32_t h_idx = (((uint32_t)u + hk * 99u) ^ h_g) * 16777619u >> 4;
                x_slots[j - 1] = h_idx;
                q_vals[j - 1] = logf(1.0f / n_arr[h_idx] - 1.0f) * cfg.hist_scale;
                if (u < 7) seen_b += seen_b + (o_arr[idx] == 0 ? 1u : 0u);
            }
            q_vals[n_ctx * 2] = cfg.bias_val;

            float logit = 0.0f;
            for (int si = 0; si < n_sel; si++) {
                int sid = cfg.sel_ids[si];
                string tmp;
                const string* sp = &sel_strs[si];
                if (sid == 14) {
                    uint32_t sb = seen_b;
                    if (cfg.seen_extra > 0) sb += ((uint32_t)extra_seen_bits << 7);
                    tmp = u0_str + to_string(sb);
                    sp = &tmp;
                }
                uint64_t k64 = key64(sp->data(), (int)sp->size(), si);
                auto it = w_idx_map.find(k64);
                float* wv;
                if (it == w_idx_map.end()) {
                    uint32_t off = (uint32_t)w_pool.size();
                    w_pool.resize(off + stride, cfg.w_init);
                    w_pool[off + q_len] = 0.0f;
                    w_idx_map.emplace(k64, off);
                    wv = &w_pool[off];
                    per_sel_keys[si]++;
                } else wv = &w_pool[it->second];
                ws_ptrs[si] = wv;
                for (int j = 0; j < q_len; j++) logit += wv[j] * q_vals[j];
            }

            float p_mix = 0.99999f / (1.0f + expf(-logit));
            float p_out = p_mix;
            int sse_bin = 0;
            float sse_w = 0.0f;
            uint32_t sk1 = 0, sk2 = 0;
            if (cfg.sse_mode > 0) {
                float scaled = logit * 2.0f + 16.0f;
                if (scaled < 0.0f) scaled = 0.0f;
                if (scaled > (float)(SSE_BINS - 2)) scaled = (float)(SSE_BINS - 2);
                sse_bin = (int)scaled;
                sse_w = scaled - (float)sse_bin;
                if (cfg.sse_mode == 1) sk1 = g0;
                else if (cfg.sse_mode == 2) { sk1 = g0; sk2 = ((uint32_t)g0 << 8) | g1; }
                else if (cfg.sse_mode == 3) sk1 = ((uint32_t)g0 << 8) | g1;
                auto& a1 = get_sse(sse1, sk1);
                float ps1 = a1[sse_bin] * (1.0f - sse_w) + a1[sse_bin + 1] * sse_w;
                if (cfg.sse_mode == 2) {
                    auto& a2 = get_sse(sse2, sk2);
                    float ps2 = a2[sse_bin] * (1.0f - sse_w) + a2[sse_bin + 1] * sse_w;
                    p_out = p_mix * (1.0f - cfg.sse_blend) + 0.5f * cfg.sse_blend * (ps1 + ps2);
                } else {
                    p_out = p_mix * (1.0f - cfg.sse_blend) + cfg.sse_blend * ps1;
                }
                if (p_out < 1e-6f) p_out = 1e-6f;
                if (p_out > 0.99999f) p_out = 0.99999f;
            }

            double pb = true_bit ? (double)p_out : (double)(1.0f - p_out);
            total_bits -= log2(pb);
            float bf = true_bit ? 1.0f : 0.0f;

            if (cfg.sse_mode > 0) {
                auto upd_sse = [&](unordered_map<uint32_t, array<float, SSE_BINS>>& tbl,
                                   unordered_map<uint32_t, array<float, SSE_BINS>>& ntbl, uint32_t key) {
                    auto& a = get_sse(tbl, key);
                    auto& na = ntbl[key];
                    float r0 = 1.0f / (min(na[sse_bin] += 1.0f, cfg.sse_rate) + 2.0f);
                    float r1 = 1.0f / (min(na[sse_bin + 1] += 1.0f, cfg.sse_rate) + 2.0f);
                    a[sse_bin] += (bf - a[sse_bin]) * r0 * (1.0f - sse_w);
                    a[sse_bin + 1] += (bf - a[sse_bin + 1]) * r1 * sse_w;
                };
                upd_sse(sse1, sse1n, sk1);
                if (cfg.sse_mode == 2) upd_sse(sse2, sse2n, sk2);
            }

            float type_mult = (g0 == 'e') ? cfg.lr_e_mult : (g0 == 'm' ? cfg.lr_m_mult : cfg.lr_l_mult);
            for (int si = 0; si < n_sel; si++) {
                float* wv = ws_ptrs[si];
                float cnt = wv[q_len];
                cnt = (cnt < 1.0f) ? cfg.lr_base : (cnt + cfg.lr_step);
                wv[q_len] = cnt;
                float smult = is_F_sel(cfg.sel_ids[si]) ? cfg.f_lr_mult : cfg.y_lr_mult;
                float e = (bf - p_mix) * (cfg.lr_floor + 1.0f / cnt) * smult * type_mult;
                if (cfg.w_decay > 0.0f) {
                    float d = 1.0f - cfg.w_decay;
                    for (int j = 0; j < q_len; j++) wv[j] = wv[j] * d + e * q_vals[j];
                } else {
                    for (int j = 0; j < q_len; j++) wv[j] += e * q_vals[j];
                }
            }

            int b_int = true_bit ? 1 : 0;
            int hcap = cfg.hist_o_cap > 0 ? cfg.hist_o_cap : cfg.o_cap;
            for (int u = 0; u < n_ctx * 2; u++) {
                uint32_t l = x_slots[u];
                bool is_hist = (u % 2 == 0);
                H_arr[l] = (uint8_t)((H_arr[l] * 2 + 1 + b_int) & 255);
                int cap = is_hist ? hcap : cfg.o_cap;
                if (o_arr[l] < cap) o_arr[l]++;
                float off = (cfg.hist_off >= 0.0f && is_hist) ? cfg.hist_off : cfg.cnt_off;
                float nv = n_arr[l] + (bf - n_arr[l]) / ((float)o_arr[l] + off);
                if (cap < 255) {
                    if (nv < 1e-6f) nv = 1e-6f;
                    if (nv > 1.0f - 1e-6f) nv = 1.0f - 1e-6f;
                }
                n_arr[l] = nv;
            }
        };

        function<uint32_t(int, const string&, vector<int>, uint32_t, uint32_t, uint32_t, uint32_t, const string&)> dfs =
        [&](int nid, const string& s, vector<int> w_anc, uint32_t pMask, uint32_t gMask, uint32_t eMask, uint32_t uncleOr, const string& xPhon) -> uint32_t {
            int h = (int)s.size();
            int U = -1, k = 0, r_idx = -1;
            bool has_u = false;
            vector<uint32_t> C_hashes(n_ctx, 0);
            uint32_t myMask = 0;
            uint32_t childSibOr = 0;

            uint32_t fMask = 0, fMask2 = 0;
            string M_pref, M_pref2;
            int fLen = 0, fLen2 = 0;
            for (int o = 1; o <= h - cfg.l_min_len; o++) {
                auto it = l_map.find(s.substr(o));
                if (it != l_map.end() && it->second) {
                    if (!fMask) {
                        fMask = it->second; M_pref = s.substr(0, o); fLen = h - o;
                        if (!need_f2) break;
                    } else {
                        fMask2 = it->second; M_pref2 = s.substr(0, o); fLen2 = h - o;
                        break;
                    }
                }
            }

            uint32_t dMask = 0, dOr = 0, dAnd = 0, d2Mask = 0;
            int aLen = 0;
            int a_start = cfg.suf_start_h ? h : (h - 1);
            for (int a = a_start; a > 2; a--) {
                string sub = s.substr(h - a);
                auto it = m_map.find(sub);
                if (it != m_map.end() && it->second) {
                    dMask = it->second;
                    aLen = a;
                    if (need_mor) dOr = mor_map[sub];
                    if (need_mand) dAnd = mand_map[sub];
                    if (need_m2) { auto it2 = m2_map.find(sub); if (it2 != m2_map.end()) d2Mask = it2->second; }
                    break;
                }
            }

            // Morphological stem-edit lookups in l_map!
            uint32_t m_y1 = 0, m_e1 = 0, m_y2 = 0, m_e2 = 0;
            int morph_bits = 0;
            if (need_morph) {
                if (h >= 2) {
                    string s_y1 = s.substr(0, h - 1) + 'y';
                    auto it = l_map.find(s_y1); if (it != l_map.end()) m_y1 = it->second;
                    string s_e1 = s.substr(0, h - 1) + 'e';
                    it = l_map.find(s_e1); if (it != l_map.end()) m_e1 = it->second;
                }
                if (h >= 3) {
                    string s_y2 = s.substr(0, h - 2) + 'y';
                    auto it = l_map.find(s_y2); if (it != l_map.end()) m_y2 = it->second;
                    string s_e2 = s.substr(0, h - 2) + 'e';
                    it = l_map.find(s_e2); if (it != l_map.end()) m_e2 = it->second;
                }
                int dbl1 = (h >= 2 && s[h - 1] == s[h - 2] && (pMask & 1)) ? 1 : 0;
                int dbl2 = (h >= 3 && s[h - 2] == s[h - 3] && (gMask & 1)) ? 1 : 0;
                morph_bits = ((m_y1 & 1) ? 1 : 0) | ((m_e1 & 1) ? 2 : 0) | ((m_y2 & 1) ? 4 : 0) |
                             ((m_e2 & 1) ? 8 : 0) | (dbl1 << 4) | (dbl2 << 5);
            }

            uint32_t waMask = 0;
            if (need_wa && w_anc[0] > 0 && h - w_anc[0] >= 2) {
                auto it = l_map.find(s.substr(w_anc[0]));
                if (it != l_map.end()) waMask = it->second;
            }

            int lcp1 = 0, lcp2 = 0, lcp3 = 0;
            string u_a, u_b0, u_b1, u_b2;
            auto compute_static = [&]() {
                if (has_u) return;
                has_u = true;
                int on = (int)out_words.size();
                {
                    int lim = min(h, (int)t_prev.size());
                    int i = 0; while (i < lim && s[i] == t_prev[i]) i++; lcp1 = i;
                }
                const string& z_a = (on >= 2) ? out_words[on - 2] : t_prev;
                const string& z_d = (on >= 3) ? out_words[on - 3] : t_prev;
                {
                    int lim = min(h, (int)z_a.size());
                    int i = 0; while (i < lim && s[i] == z_a[i]) i++; lcp2 = i;
                }
                {
                    int lim = min(h, (int)z_d.size());
                    int i = 0; while (i < lim && s[i] == z_d[i]) i++; lcp3 = i;
                }

                int w0 = w_anc[0], w1 = w_anc[1];
                string i_str = js_slice(s, w0);
                string s1 = js_slice(s, -1), s2 = js_slice(s, -2), s3 = js_slice(s, -3);
                string tl1 = js_slice(t_prev, lcp1), sl1 = js_slice(s, lcp1);

                // u.a = '' + v.map(x => x[h])
                {
                    int st = max(0, on - 3);
                    u_a.clear();
                    for (int idx = st; idx < on; idx++) {
                        if (idx > st) u_a.push_back(',');
                        if (h < (int)out_words[idx].size()) u_a.push_back(out_words[idx][h]);
                    }
                }
                u_b0 = to_string(min(h - lcp1, 4)) + js_slice(s, lcp1, lcp1 + 2);
                u_b1 = to_string(min(h - lcp3, 4)) + js_slice(s, lcp3, lcp3 + 2);
                u_b2 = to_string(min(h - lcp2, 4)) + js_slice(s, lcp2, lcp2 + 2);

                auto fam_str = [&](int len_lim) -> string {
                    int s3_start = max(0, on - 3); int s3_len = on - s3_start;
                    int off = (r_idx < 0) ? 9 : ((r_idx - on) ? (r_idx - on) : 9);
                    int sub_start = off < 0 ? max(0, s3_len + off) : min(s3_len, off);
                    string r;
                    for (int idx = sub_start; idx < s3_len; idx++) {
                        if (idx > sub_start) r.push_back(',');
                        const string& ow = out_words[s3_start + idx];
                        r += len_lim < 0 ? js_slice(ow, h) : js_slice(ow, h, h + len_lim);
                    }
                    return r;
                };
                auto z3_h3 = [&]() -> string {
                    int st = max(0, on - 3);
                    string r;
                    for (int idx = st; idx < on; idx++) {
                        if (idx > st) r.push_back(',');
                        r += js_slice(out_words[idx], h, h + 3);
                    }
                    return r;
                };

                string U_str = to_string(U), k_str = to_string(k), h_str = to_string(h);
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
                        case 7: str = i_str + "^" + U_str; break;
                        case 8: str = js_slice(s, w0 - 1) + "^" + U_str; break;
                        case 9: str = js_slice(s, w1) + "^" + U_str; break;
                        case 10: str = h_str + s1 + "^" + U_str; break;
                        case 12: str = to_string(w0) + "," + h_str + "^" + U_str; break;
                        case 14: str = js_char(t_prev, h) + js_slice(s, -4) + "^" + U_str; break;
                        case 15: str = js_slice(t_prev, -2) + s1 + "^" + U_str; break;
                        case 16: {
                            string sub = js_slice(xPhon, -10);
                            string r;
                            for (size_t qi = 0; qi < sub.size(); qi++) {
                                if (qi) r.push_back(',');
                                r.push_back(sub[qi] == '0' ? '1' : '0');
                            }
                            str = r + "^" + U_str;
                            break;
                        }
                        case 17: str = fam_str(-1) + "^" + U_str; break;
                        case 18: str = i_str + k_str + "^" + U_str; break;
                        case 19: str = s3 + k_str + "^" + U_str; break;
                        case 20: str = s1 + k_str + "^" + U_str; break;
                        case 21: str = fam_str(2) + "^" + U_str; break;
                        case 22: str = i_str; break;
                        case 23: str = s2 + h_str; break;
                        case 24: str = z3_h3() + s2; break;
                        case 25: str = js_slice(s, -5) + U_str; break;
                        case 27: str = i_str + h_str; break;
                        case 29: {
                            string ws;
                            for (size_t wi = 0; wi < w_anc.size(); wi++) { if (wi) ws.push_back(','); ws += to_string(w_anc[wi]); }
                            str = ws + s1; break;
                        }
                        case 30: str = to_string(lcp1) + "," + js_slice(tl1, 0, 3) + s2; break;
                        case 31: str = tl1 + "," + sl1; break;
                        case 32: str = to_string(h - lcp1) + "," + js_slice(tl1, 0, 3) + "," + sl1; break;
                        case 34: str = sl1 + "," + js_char(t_prev, lcp1); break;
                        case 35: str = js_slice(t_prev, lcp1 - 1, lcp1 + 3) + "," + s2; break;
                        case 39: str = to_string(pMask) + "," + s2; break;
                        case 40: str = to_string(myMask) + "," + s2; break;
                        case 41: str = to_string(myMask) + "," + U_str; break;
                        case 43: str = to_string(pMask) + "," + i_str; break;
                        case 44: str = to_string(gMask) + "," + s2; break;
                        case 45: str = to_string(eMask) + "," + s2; break;
                        case 46: str = js_slice(xPhon, -8); break;
                        case 47: str = js_slice(xPhon, -5) + s1; break;
                        case 64: str = js_slice(z_a, lcp2) + "," + js_slice(s, lcp2); break;
                        case 69: str = to_string(h - lcp3) + "," + js_slice(z_d, lcp3, lcp3 + 3) + "," + js_slice(s, lcp3); break;
                        case 70: str = js_slice(tl1, 0, 2) + "," + js_slice(z_a, lcp2, lcp2 + 2) + "," + sl1; break;
                        // NEW static contexts (131+)
                        case 131: str = to_string(childSibOr) + "," + s2; break;
                        case 132: str = to_string(childSibOr) + "," + U_str; break;
                        case 133: str = to_string(uncleOr) + "," + s2; break;
                        case 134: str = string(1, s[0]) + "," + s2; break;
                        case 135: str = to_string(pMask & 63) + "," + to_string(myMask & 63) + "," + s1; break;
                        case 136: str = to_string(childSibOr & 63) + "," + to_string(myMask & 63) + "," + U_str; break;
                    }
                    C_hashes[pos] = fnv_hash(to_string(pos) + "^" + str);
                }
            };

            vector<string> sel_strs(n_sel);
            auto callV = [&](const string& g, bool true_bit, int cIdx = -1) {
                compute_static();
                int w0 = w_anc[0];
                string i_str = js_slice(s, w0);
                string s1 = js_slice(s, -1), s2 = js_slice(s, -2), s3 = js_slice(s, -3);
                char Fch = g[0];
                string Fs(1, Fch);

                int mb = getMatchBitV12(fMask, Fch, U, cIdx);
                int mrem = getRemV12(fMask, U);
                int smb = getMatchBitV12(dMask, Fch, U, cIdx);
                int srem = getRemV12(dMask, U);
                int somb = need_mor ? getMatchBitV12(dOr, Fch, U, cIdx) : 2;
                int samb = need_mand ? getMatchBitV12(dAnd, Fch, U, cIdx) : 2;
                int d_code = smb;
                if (cfg.suf_3state == 1) d_code = dMask ? (smb + somb) : 3;
                else if (cfg.suf_3state == 2) d_code = dMask ? (smb + somb + samb) : 4;
                int sor = getMatchBitV12(eMask, Fch, U, cIdx);
                int orem = getRemV12(eMask, U);
                int uor = getMatchBitV12(uncleOr, Fch, U, cIdx);
                int urem = getRemV12(uncleOr, U);
                int yor = getMatchBitV12(childSibOr, Fch, U, cIdx);
                int yrem = getRemV12(childSibOr, U);
                int mb2 = need_f2 ? getMatchBitV12(fMask2, Fch, U, cIdx) : 2;
                int mrem2 = need_f2 ? getRemV12(fMask2, U) : 0;
                int wamb = need_wa ? getMatchBitV12(waMask, Fch, U, cIdx) : 2;
                int warem = need_wa ? getRemV12(waMask, U) : 0;
                int d2b = need_m2 ? getMatchBitV12(d2Mask, Fch, U, cIdx) : 2;

                // Dynamic check of l_map.get(s + 'e') (populated after child 'e' returns!)
                uint32_t m_se = 0;
                if (need_morph) {
                    auto it = l_map.find(s + 'e');
                    if (it != l_map.end()) m_se = it->second;
                }
                int mbits = morph_bits | ((m_se & 1) ? 64 : 0);

                for (int pos : dyn_pos) {
                    int id = cfg.ctx_ids[pos];
                    string str;
                    switch (id) {
                        // v12l dynamic contexts
                        case 57: str = dMask ? (to_string(d_code) + "," + to_string(srem) + "," + to_string(min(aLen, 10))) : "0"; break;
                        case 76: str = to_string(sor) + "," + to_string(orem); break;
                        case 72: str = fMask ? (to_string(mb) + "," + M_pref + "," + to_string(mrem)) : "0"; break;
                        case 73: str = fMask ? (to_string(mb) + "," + M_pref + "," + s1) : "0"; break;
                        case 81: str = fMask ? (to_string(mb) + "," + M_pref + "," + to_string(mrem) + "," + to_string(min(fLen, 6))) : "0"; break;
                        case 84: str = fMask ? (to_string(mb) + "," + M_pref + "," + to_string(fMask & 63)) : "0"; break;
                        // NEW dynamic contexts!
                        case 88: str = fMask2 ? (to_string(mb2) + "," + M_pref2 + "," + to_string(mrem2)) : "0"; break;
                        case 89: str = waMask ? (to_string(wamb) + "," + to_string(warem) + "," + to_string(min(h - w0, 8))) : "0"; break;
                        // Suffix d extra contexts
                        case 90: str = dMask ? (to_string(d_code) + "," + s1) : "0"; break;
                        case 91: str = dMask ? (to_string(d_code) + "," + to_string(dMask & 63)) : "0"; break;
                        case 92: str = dMask ? (to_string(d_code) + "," + to_string(srem) + "," + to_string(min(h - aLen, 6))) : "0"; break;
                        case 93: str = dMask ? (to_string(d_code) + "," + s.substr(0, h - aLen) + "," + to_string(srem)) : "0"; break;
                        case 94: str = dMask ? (to_string(d_code) + "," + s2 + "," + to_string(srem)) : "0"; break;
                        case 95: str = dMask ? (to_string(d_code) + "," + to_string(srem) + "," + to_string(aLen == h ? 1 : 0)) : "0"; break;
                        // sibOr / uncleOr / childSibOr dynamic contexts
                        case 96: str = to_string(sor) + "," + to_string(eMask & 63); break;
                        case 97: str = to_string(sor) + "," + s1; break;
                        case 98: str = to_string(uor) + "," + to_string(urem); break;
                        case 99: str = to_string(yor) + "," + to_string(yrem); break;
                        // Morph contexts (100..109)
                        case 100: str = to_string(mbits) + "," + s2; break;
                        case 101: str = to_string(mbits) + "," + to_string(U); break;
                        case 102: str = to_string(m_y1 & 63) + "," + to_string(m_e1 & 63) + "," + s1; break;
                        case 103: str = to_string(m_se & 63) + "," + s2; break;
                        case 104: str = to_string(mbits) + "," + i_str; break;
                        // mOr / m2 contexts (110..112)
                        case 110: str = dMask ? (to_string(somb) + "," + to_string(getRemV12(dOr, U)) + "," + to_string(min(aLen, 10))) : "0"; break;
                        case 111: str = dMask ? (to_string(smb) + "," + to_string(somb) + "," + to_string(srem) + "," + to_string(min(aLen, 8))) : "0"; break;
                        case 112: str = d2Mask ? (to_string(d2b) + "," + to_string(smb) + "," + to_string(min(aLen, 8))) : "0"; break;
                    }
                    C_hashes[pos] = fnv_hash(to_string(50 + pos) + "^" + str);
                }

                string u0 = Fs + to_string(min(h, 9));
                int extra_sb = 0;
                if (cfg.seen_extra == 1) extra_sb = (fMask ? 1 : 0) + (dMask ? 2 : 0);
                else if (cfg.seen_extra == 2) extra_sb = (fMask ? 1 : 0) + (dMask ? 2 : 0) + (eMask ? 4 : 0);
                else if (cfg.seen_extra == 3) extra_sb = (fMask ? 1 : 0);

                for (int si = 0; si < n_sel; si++) {
                    int sid = cfg.sel_ids[si];
                    switch (sid) {
                        // v12l F-keyed selectors
                        case 1: sel_strs[si] = u0; break;
                        case 2: sel_strs[si] = Fs + to_string(min(h - w0, 6)); break;
                        case 6: sel_strs[si] = Fs + s2 + to_string(U); break;
                        case 12: sel_strs[si] = Fs + js_slice(s, -5); break;
                        case 19: sel_strs[si] = Fs + to_string(myMask & 127) + "," + to_string(min(k, 4)); break;
                        case 22: sel_strs[si] = Fs + js_slice(xPhon, -3); break;
                        case 26: sel_strs[si] = Fs + to_string(pMask & 63) + "," + to_string(min(h, 6)); break;
                        case 51: sel_strs[si] = Fs + to_string(gMask & 63) + "," + to_string(min(h, 6)); break;
                        case 28: sel_strs[si] = fMask ? (Fs + to_string(mb) + js_slice(M_pref, 0, 2)) : (Fs + "0"); break;
                        case 36: sel_strs[si] = fMask ? (Fs + to_string(mb) + "," + to_string(mrem) + "," + to_string(min(fLen, 5))) : (Fs + "0"); break;
                        case 37: sel_strs[si] = dMask ? (Fs + to_string(d_code) + "," + to_string(srem) + "," + to_string(min(aLen, 5))) : (Fs + "0"); break;
                        // v12l y-keyed selectors
                        case 3: sel_strs[si] = g + s2; break;
                        case 4: sel_strs[si] = g + js_slice(i_str, 0, 3) + to_string(U); break;
                        case 5: sel_strs[si] = g + s3; break;
                        case 8: sel_strs[si] = g + to_string(min(h - w0, 2)) + s1; break;
                        case 9: sel_strs[si] = g + u_a; break;
                        case 10: sel_strs[si] = g + js_slice(s, -4); break;
                        case 11: sel_strs[si] = g + js_slice(t_prev, h, h + 2) + s1; break;
                        case 13: sel_strs[si] = g + js_slice(i_str, -3); break;
                        case 18: sel_strs[si] = g + u_b0; break;
                        case 53: sel_strs[si] = g + u_b1; break;
                        case 24: sel_strs[si] = g + js_slice(xPhon, -2); break;
                        case 32: sel_strs[si] = g + to_string(myMask & 63); break;
                        case 49: sel_strs[si] = g + to_string(sor) + "," + to_string(orem); break;
                        case 14: sel_strs[si] = u0; break;
                        // NEW candidate selectors!
                        case 42: sel_strs[si] = g + u_b2; break; // LCP2 div
                        case 43: sel_strs[si] = Fs + to_string(mb) + "," + to_string(mb2) + "," + to_string(mrem2); break;
                        case 44: sel_strs[si] = Fs + to_string(wamb) + "," + to_string(warem) + "," + to_string(min(h - w0, 5)); break;
                        case 45: sel_strs[si] = Fs + to_string(min(k, 5)) + "," + to_string(U); break;
                        case 56: sel_strs[si] = g + to_string(eMask & 63); break; // sibOr mask y-keyed
                        case 59: sel_strs[si] = g + to_string(pMask & 63); break; // parent mask y-keyed
                        case 63: sel_strs[si] = g + to_string(min(k, 4)) + "," + to_string(U); break;
                        // Morph selectors (100..109)
                        case 100: sel_strs[si] = Fs + to_string(mbits) + "," + to_string(min(h, 6)); break;
                        case 101: sel_strs[si] = g + to_string(mbits); break;
                        case 102: sel_strs[si] = Fs + to_string(mbits) + "," + s1; break;
                        case 103: sel_strs[si] = g + to_string(m_se & 31); break;
                        case 104: sel_strs[si] = Fs + to_string(m_se & 63) + "," + to_string(min(h, 6)); break;
                        // mOr / d extra selectors (110..119)
                        case 110: sel_strs[si] = dMask ? (Fs + to_string(somb) + "," + to_string(getRemV12(dOr, U)) + "," + to_string(min(aLen, 5))) : (Fs + "0"); break;
                        case 111: sel_strs[si] = dMask ? (Fs + to_string(smb) + "," + to_string(somb) + "," + to_string(srem) + "," + to_string(min(aLen, 5))) : (Fs + "0"); break;
                        case 112: sel_strs[si] = dMask ? (g + to_string(d_code) + "," + to_string(srem)) : (g + "0"); break;
                        case 113: sel_strs[si] = dMask ? (g + to_string(d_code) + "," + to_string(srem) + "," + to_string(min(aLen, 4))) : (g + "0"); break;
                        case 114: sel_strs[si] = fMask ? (g + to_string(mb) + "," + to_string(mrem)) : (g + "0"); break;
                        case 115: sel_strs[si] = dMask ? (Fs + to_string(d_code) + "," + to_string(min(h - aLen, 5)) + "," + to_string(srem)) : (Fs + "0"); break;
                        // childSibOr / uncleOr / match-combo / root selectors (116..125)
                        case 116: sel_strs[si] = g + to_string(childSibOr & 63); break;
                        case 117: sel_strs[si] = Fs + to_string(childSibOr & 63) + "," + to_string(min(h, 6)); break;
                        case 118: sel_strs[si] = g + to_string(uor) + "," + to_string(urem); break;
                        case 119: sel_strs[si] = g + to_string(yor) + "," + to_string(yrem); break;
                        case 120: sel_strs[si] = Fs + to_string((fMask ? 1 : 0) + (dMask ? 2 : 0) + (eMask ? 4 : 0) + (w0 > 0 ? 8 : 0)) + "," + to_string(min(h, 6)); break;
                        case 121: sel_strs[si] = g + string(1, s[0]); break;
                        case 122: sel_strs[si] = Fs + to_string(childSibOr & 63) + "," + to_string(U); break;
                        case 123: sel_strs[si] = g + to_string(min(w0, 5)) + "," + s1; break;
                    }
                }
                eval_v(g, C_hashes, sel_strs, true_bit, u0, extra_sb, cIdx);
            };

            const Node& nd = nodes[nid];
            bool e = false;
            if (!s.empty()) {
                callV("e0", nd.is_word);
                e = nd.is_word;
            }
            if (e) {
                myMask = 1;
                t_prev = s;
                w_anc.insert(w_anc.begin(), h);
                has_u = false;
                out_words.push_back(s);
            }
            r_idx = (int)out_words.size();

            if (s.empty()) {
                uint32_t sOr = 0;
                for (auto& pr : nd.ch) {
                    string cs(1, pr.first);
                    sOr = dfs(pr.second, cs, w_anc, 0, 0, sOr, 0, toPhon(cs));
                }
                return 0;
            }

            for (;;) {
                bool has_ch = k < (int)nd.ch.size();
                if (!(!k && !myMask)) {
                    int mcode = (myMask & 1) + 2 * (!k ? 1 : 0);
                    string mkey = "m"; mkey.push_back((char)('0' + mcode));
                    callV(mkey, has_ch, -1);
                }
                if (!has_ch) break;
                char ch_c = nd.ch[k].first;
                int ch_nid = nd.ch[k].second;
                int r_ch = rank[(int)ch_c];
                int c = U;
                while (++c < 25) {
                    bool is_hit = (c == r_ch);
                    string lkey = "l"; lkey.push_back(cfg.b[c]);
                    callV(lkey, is_hit, c);
                    if (is_hit) break;
                }
                myMask |= (2u << r_ch);
                string nx = xPhon; nx.push_back(PHON6[(uint8_t)ch_c]);
                childSibOr |= dfs(ch_nid, s + ch_c, w_anc, myMask, pMask, childSibOr, eMask, nx);
                U = r_ch;
                has_u = false;
                k++;
            }

            if (h >= 1) {
                l_map[s] = myMask;
                int maxL = min(h, cfg.suf_max_len);
                for (int L = maxL; L > 2; L--) {
                    string sub = s.substr(h - L);
                    if (need_m2) {
                        auto it = m_map.find(sub);
                        if (it != m_map.end()) m2_map[sub] = it->second;
                    }
                    if (cfg.suf_overwrite_mode == 0) {
                        m_map[sub] = myMask;
                    } else if (cfg.suf_overwrite_mode == 1) {
                        auto it = m_map.find(sub);
                        if (it == m_map.end() || myMask > 1) m_map[sub] = myMask;
                    } else if (cfg.suf_overwrite_mode == 2) {
                        auto it = m_map.find(sub);
                        if (it == m_map.end() || popcnt32(myMask) >= popcnt32(it->second)) m_map[sub] = myMask;
                    }
                    if (need_mor) mor_map[sub] |= myMask;
                    if (need_mand) {
                        auto it = mand_map.find(sub);
                        if (it == mand_map.end()) mand_map[sub] = myMask;
                        else it->second &= myMask;
                    }
                }
            }
            return myMask;
        };

        dfs(0, "", {0, 0}, 0, 0, 0, 0, "");
        res.ideal144 = total_bits / log2(144.0);
        res.total_wkeys = w_idx_map.size();
        res.per_sel_keys = per_sel_keys;
        return res;
    }
};

vector<EvalResult> eval_batch(const WordlistData& wd, const vector<Config>& cfgs, int P = 3) {
    int N = (int)cfgs.size();
    vector<EvalResult> res(N);
    atomic<int> next_idx(0);
    vector<thread> threads;
    for (int t = 0; t < min(P, N); t++) {
        threads.emplace_back([&]() {
            WorkerMem wm(wd);
            while (true) {
                int idx = next_idx.fetch_add(1);
                if (idx >= N) break;
                res[idx] = wm.eval(cfgs[idx]);
            }
        });
    }
    for (auto& th : threads) th.join();
    return res;
}

Config base_v12l() {
    Config c;
    c.name = "v12l_base";
    // Exact 48 contexts of entry.tmpl.js
    c.ctx_ids = {
        0,1,2,3,4,5,6,
        7,8,9,10,12,14,15,16,17,18,19,20,21,
        22,23,24,25,27,29,30,31,32,34,
        39,40,44,45,35,
        41,43,46,47,64,69,70,
        57,76,72,73,81,84
    };
    // Exact 25 selectors of entry.tmpl.js
    c.sel_ids = {
        1,2,6,12,19,22,26,51,28,36,37,
        3,4,5,8,9,10,11,13,18,53,24,32,49,14
    };
    return c;
}

int main(int argc, char** argv) {
    WordlistData wd("/Users/senokay/Works/git/golfhorse/wordlist.asc/wordlist.asc");
    string mode = argc > 1 ? argv[1] : "base";
    int threads = argc > 2 ? atoi(argv[2]) : 3;

    if (mode == "base") {
        Config c = base_v12l();
        auto t0 = chrono::steady_clock::now();
        auto r = eval_batch(wd, {c}, 1)[0];
        printf("v12l_base: ideal144=%.2f  wkeys=%zu  sec=%.2f\n", r.ideal144, r.total_wkeys,
               chrono::duration<double>(chrono::steady_clock::now() - t0).count());
        printf("Per-selector keys:\n");
        for (size_t i = 0; i < c.sel_ids.size(); i++) {
            printf("  sel[%2zu] id=%3d  keys=%7zu\n", i, c.sel_ids[i], r.per_sel_keys[i]);
        }
    } else if (mode == "wave1_math") {
        // Test suffix-m fixes, mixer math, ICM/history, seen-order, SSE!
        Config b = base_v12l();
        vector<Config> jobs;
        auto add = [&](string nm, function<void(Config&)> fn) { Config c = b; c.name = nm; fn(c); jobs.push_back(c); };
        add("base", [](Config&){});
        // Suffix m fixes (ZERO or tiny code!)
        add("m_start_h", [](Config& c){ c.suf_start_h = 1; });
        add("m_start_h_max12", [](Config& c){ c.suf_start_h = 1; c.suf_max_len = 12; });
        add("m_start_h_max20", [](Config& c){ c.suf_start_h = 1; c.suf_max_len = 20; });
        add("m_no_leaf_ow", [](Config& c){ c.suf_overwrite_mode = 1; });
        add("m_popcnt_ow", [](Config& c){ c.suf_overwrite_mode = 2; });
        add("m_3state_or", [](Config& c){ c.suf_3state = 1; });
        add("m_4state_or_and", [](Config& c){ c.suf_3state = 2; });
        add("m_start_h_3state", [](Config& c){ c.suf_start_h = 1; c.suf_3state = 1; });
        add("l_minlen1", [](Config& c){ c.l_min_len = 1; });
        // ICM / Bit-history improvements
        add("hist_noncol", [](Config& c){ c.hist_mode = 1; });
        add("hist_o6_128", [](Config& c){ c.hist_mode = 2; });
        add("hist_o6_bit", [](Config& c){ c.hist_mode = 3; });
        add("hist_cnt4_32", [](Config& c){ c.hist_mode = 4; });
        add("hist_cnt3_64", [](Config& c){ c.hist_mode = 5; });
        add("hist_key_em", [](Config& c){ c.hist_key_mode = 1; });
        add("hist_key_m", [](Config& c){ c.hist_key_mode = 2; });
        add("hist_key_eml5", [](Config& c){ c.hist_key_mode = 3; });
        add("hist_off_1.0", [](Config& c){ c.hist_off = 1.0f; });
        add("hist_off_2.0", [](Config& c){ c.hist_off = 2.0f; });
        add("o_cap_512", [](Config& c){ c.o_cap = 512; });
        add("o_cap_1024", [](Config& c){ c.o_cap = 1024; });
        add("hist_ocap_512", [](Config& c){ c.hist_o_cap = 512; });
        // Seen-order extra bits
        add("seen_fd", [](Config& c){ c.seen_extra = 1; });
        add("seen_fde", [](Config& c){ c.seen_extra = 2; });
        add("seen_f", [](Config& c){ c.seen_extra = 3; });
        // LR splits & SSE & confidence
        add("lr_F0.8_y1.2", [](Config& c){ c.f_lr_mult = 0.8f; c.y_lr_mult = 1.2f; });
        add("lr_F1.2_y0.8", [](Config& c){ c.f_lr_mult = 1.2f; c.y_lr_mult = 0.8f; });
        add("lr_e1.3_m1.1_l0.9", [](Config& c){ c.lr_e_mult = 1.3f; c.lr_m_mult = 1.1f; c.lr_l_mult = 0.9f; });
        add("lr_e0.8_m1.0_l1.1", [](Config& c){ c.lr_e_mult = 0.8f; c.lr_m_mult = 1.0f; c.lr_l_mult = 1.1f; });
        add("cnt_conf_0.5", [](Config& c){ c.cnt_conf_a = 0.5f; });
        add("sse_g0_0.25", [](Config& c){ c.sse_mode = 1; c.sse_blend = 0.25f; c.sse_rate = 16.0f; });
        add("sse_g_0.25", [](Config& c){ c.sse_mode = 3; c.sse_blend = 0.25f; c.sse_rate = 16.0f; });
        add("sse_2tbl_0.30", [](Config& c){ c.sse_mode = 2; c.sse_blend = 0.30f; c.sse_rate = 24.0f; });

        auto t0 = chrono::steady_clock::now();
        auto res = eval_batch(wd, jobs, threads);
        printf("wave1_math (%zu jobs) done in %.1f s\n", jobs.size(),
               chrono::duration<double>(chrono::steady_clock::now() - t0).count());
        for (size_t i = 0; i < jobs.size(); i++) {
            printf("  %-20s -> %8.2f (%+7.2f)  wkeys=%zu\n",
                   jobs[i].name.c_str(), res[i].ideal144, res[i].ideal144 - res[0].ideal144, res[i].total_wkeys);
        }
    } else if (mode == "wave2_feats") {
        // Test NEW contexts and selectors (morph, childSibOr y, uncleOr, d-extra, root, match-combo)!
        Config b = base_v12l();
        vector<Config> jobs;
        auto add = [&](string nm, function<void(Config&)> fn) { Config c = b; c.name = nm; fn(c); jobs.push_back(c); };
        add("base", [](Config&){});
        // New contexts
        add("+ctx131_y_s2", [](Config& c){ c.ctx_ids.push_back(131); });
        add("+ctx132_y_U", [](Config& c){ c.ctx_ids.push_back(132); });
        add("+ctx133_unc_s2", [](Config& c){ c.ctx_ids.push_back(133); });
        add("+ctx134_root_s2", [](Config& c){ c.ctx_ids.push_back(134); });
        add("+ctx135_pm_nm_s1", [](Config& c){ c.ctx_ids.push_back(135); });
        add("+ctx136_ym_nm_U", [](Config& c){ c.ctx_ids.push_back(136); });
        add("+ctx88_f2", [](Config& c){ c.ctx_ids.push_back(88); });
        add("+ctx89_wa", [](Config& c){ c.ctx_ids.push_back(89); });
        add("+ctx90_d_s1", [](Config& c){ c.ctx_ids.push_back(90); });
        add("+ctx91_d_d63", [](Config& c){ c.ctx_ids.push_back(91); });
        add("+ctx92_d_unmlen", [](Config& c){ c.ctx_ids.push_back(92); });
        add("+ctx93_d_unmpref", [](Config& c){ c.ctx_ids.push_back(93); });
        add("+ctx94_d_s2", [](Config& c){ c.ctx_ids.push_back(94); });
        add("+ctx95_d_eqh", [](Config& c){ c.suf_start_h = 1; c.ctx_ids.push_back(95); });
        add("+ctx96_sor_e63", [](Config& c){ c.ctx_ids.push_back(96); });
        add("+ctx97_sor_s1", [](Config& c){ c.ctx_ids.push_back(97); });
        add("+ctx98_uor", [](Config& c){ c.ctx_ids.push_back(98); });
        add("+ctx99_yor", [](Config& c){ c.ctx_ids.push_back(99); });
        add("+ctx100_morph_s2", [](Config& c){ c.ctx_ids.push_back(100); });
        add("+ctx101_morph_U", [](Config& c){ c.ctx_ids.push_back(101); });
        add("+ctx102_ye_masks", [](Config& c){ c.ctx_ids.push_back(102); });
        add("+ctx103_se_mask", [](Config& c){ c.ctx_ids.push_back(103); });
        add("+ctx104_morph_i", [](Config& c){ c.ctx_ids.push_back(104); });
        add("+ctx110_dOr", [](Config& c){ c.ctx_ids.push_back(110); });
        add("+ctx111_d_dOr", [](Config& c){ c.ctx_ids.push_back(111); });
        add("+ctx112_d2", [](Config& c){ c.ctx_ids.push_back(112); });
        // New selectors
        add("+sel42_lcp2", [](Config& c){ c.sel_ids.push_back(42); });
        add("+sel44_wa", [](Config& c){ c.sel_ids.push_back(44); });
        add("+sel45_kU_F", [](Config& c){ c.sel_ids.push_back(45); });
        add("+sel56_e63_y", [](Config& c){ c.sel_ids.push_back(56); });
        add("+sel59_p63_y", [](Config& c){ c.sel_ids.push_back(59); });
        add("+sel63_kU_y", [](Config& c){ c.sel_ids.push_back(63); });
        add("+sel100_morph_Fh", [](Config& c){ c.sel_ids.push_back(100); });
        add("+sel101_morph_y", [](Config& c){ c.sel_ids.push_back(101); });
        add("+sel102_morph_Fs1", [](Config& c){ c.sel_ids.push_back(102); });
        add("+sel103_se_y", [](Config& c){ c.sel_ids.push_back(103); });
        add("+sel104_se_Fh", [](Config& c){ c.sel_ids.push_back(104); });
        add("+sel110_dOr_F", [](Config& c){ c.sel_ids.push_back(110); });
        add("+sel111_ddOr_F", [](Config& c){ c.sel_ids.push_back(111); });
        add("+sel112_d_y", [](Config& c){ c.sel_ids.push_back(112); });
        add("+sel113_da_y", [](Config& c){ c.sel_ids.push_back(113); });
        add("+sel114_f_y", [](Config& c){ c.sel_ids.push_back(114); });
        add("+sel115_dunm_F", [](Config& c){ c.sel_ids.push_back(115); });
        add("+sel116_y63_y", [](Config& c){ c.sel_ids.push_back(116); });
        add("+sel117_y63_Fh", [](Config& c){ c.sel_ids.push_back(117); });
        add("+sel118_uor_y", [](Config& c){ c.sel_ids.push_back(118); });
        add("+sel119_yor_y", [](Config& c){ c.sel_ids.push_back(119); });
        add("+sel120_mcombo_Fh", [](Config& c){ c.sel_ids.push_back(120); });
        add("+sel121_root_y", [](Config& c){ c.sel_ids.push_back(121); });
        add("+sel122_y63_FU", [](Config& c){ c.sel_ids.push_back(122); });
        add("+sel123_w0s1_y", [](Config& c){ c.sel_ids.push_back(123); });

        auto t0 = chrono::steady_clock::now();
        auto res = eval_batch(wd, jobs, threads);
        printf("wave2_feats (%zu jobs) done in %.1f s\n", jobs.size(),
               chrono::duration<double>(chrono::steady_clock::now() - t0).count());
        for (size_t i = 0; i < jobs.size(); i++) {
            printf("  %-20s -> %8.2f (%+7.2f)  wkeys=%zu (d=%+zd)\n",
                   jobs[i].name.c_str(), res[i].ideal144, res[i].ideal144 - res[0].ideal144,
                   res[i].total_wkeys, (ssize_t)res[i].total_wkeys - (ssize_t)res[0].total_wkeys);
        }
    } else if (mode == "loo") {
        Config b = base_v12l();
        vector<Config> jobs;
        vector<string> labs;
        jobs.push_back(b); labs.push_back("BASE");
        for (size_t i = 0; i < b.ctx_ids.size(); i++) {
            Config c = b; c.ctx_ids.erase(c.ctx_ids.begin() + i);
            jobs.push_back(c); labs.push_back("CTX_pos" + to_string(i) + "_id" + to_string(b.ctx_ids[i]));
        }
        for (size_t i = 0; i < b.sel_ids.size(); i++) {
            Config c = b; c.sel_ids.erase(c.sel_ids.begin() + i);
            jobs.push_back(c); labs.push_back("SEL_pos" + to_string(i) + "_id" + to_string(b.sel_ids[i]));
        }
        auto t0 = chrono::steady_clock::now();
        auto res = eval_batch(wd, jobs, threads);
        printf("loo (%zu jobs) done in %.1f s | BASE=%.2f wkeys=%zu\n", jobs.size(),
               chrono::duration<double>(chrono::steady_clock::now() - t0).count(),
               res[0].ideal144, res[0].total_wkeys);
        vector<pair<double, string>> ci, si;
        for (size_t i = 0; i < b.ctx_ids.size(); i++)
            ci.push_back({res[1 + i].ideal144 - res[0].ideal144, labs[1 + i]});
        for (size_t i = 0; i < b.sel_ids.size(); i++) {
            size_t idx = 1 + b.ctx_ids.size() + i;
            string lb = labs[idx] + " (keys=" + to_string(res[0].per_sel_keys[i]) + ")";
            si.push_back({res[idx].ideal144 - res[0].ideal144, lb});
        }
        sort(ci.begin(), ci.end());
        sort(si.begin(), si.end());
        printf("\n=== CTX LOO ===\n");
        for (auto& pr : ci) printf("  %+7.2f  %s\n", pr.first, pr.second.c_str());
        printf("\n=== SEL LOO ===\n");
        for (auto& pr : si) printf("  %+7.2f  %s\n", pr.first, pr.second.c_str());
    }
    return 0;
}
