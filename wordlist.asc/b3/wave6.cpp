// Wave 6 C++ experiments: test big new ideas on top of our 78,923 B model
// Compile: /opt/homebrew/opt/llvm/bin/clang++ -O3 -mcpu=native -std=c++20 wave6.cpp -o wave6
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>
#include <chrono>

using namespace std;

static inline uint32_t fnv_hash(const char* s, int len, uint32_t h = 0) {
    for (int k = len; k--;) h = (h ^ (uint8_t)s[k]) * 16777619u;
    return h;
}
static inline uint32_t fnv_hash(const string& s, uint32_t h = 0) {
    return fnv_hash(s.data(), (int)s.size(), h);
}
static inline int popcnt32(uint32_t x) { return __builtin_popcount(x); }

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

struct Node {
    bool is_word = false;
    vector<pair<char, int>> ch;
};

struct ExpCfg {
    string name;
    string b = "seiarlntoudygmcpbhfvwkzxjq";
    string b0 = "stacflghwvebkmyrpdinoujqzx";
    float w_init = -0.0014f;
    float lr_floor = 1.0f / 18000.0f;
    float lr_step = 72.0f;
    float lr_base = 1800.0f;
    float hist_scale = 0.5f;
    float cnt_off = 0.15f;
    int o_cap = 255;       // counter o cap (255, 1024, 4096)
    int o_cap_hist = 255;  // separate cap for hist slot
    int hist_mode = 0;     // 0=baseline H, 1=H+(o>7)*256, 2=H+((o>7)+(o>31))*256, 3=H16(10-bit), 4=H+g_full_for_small
    int apm_mode = 1;      // 0=off, 1=4-tbl prob blend, 2=65-bin 4-tbl, 3=learned logit-mixer over 5 APMs, 4=cascaded 2-stage APM, 5=learned prob-mixer over 6 APMs
    bool use_suf_cnt = false;   // add sufCnt bucket to sufMatch
    bool use_morph_match = false; // silent-e / y->i / doubled-letter nodeMask match + nodeMask[p]
    bool use_lcp2 = false;      // lcp with 2nd-to-last word z[-2]
    bool use_lr_pow = false;    // power-law lr schedule
    float lr_pow = 0.8f;
    bool use_bias_fast = false; // 2x LR on bias
    bool use_l2 = false;        // tiny L2 weight decay
    bool use_clamp_q = false;   // clamp q to [-5, 5]
    bool use_M27 = false;       // test 2^27 vs 2^28
};

struct Engine {
    vector<string> words;
    vector<Node> nodes;
    vector<float> n_arr;
    vector<uint16_t> o_arr;
    vector<uint8_t> c_arr;
    vector<uint16_t> H_arr;

    Engine(const string& wl_path) {
        init_phon();
        ifstream f(wl_path);
        string line;
        while (getline(f, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (!line.empty()) words.push_back(line);
        }
        nodes.reserve(260000);
        nodes.push_back(Node());
        for (const auto& w : words) {
            int cur = 0;
            for (char ch : w) {
                int nxt = -1;
                for (auto& pr : nodes[cur].ch) if (pr.first == ch) { nxt = pr.second; break; }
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

    double run(const ExpCfg& cfg, double* out_sec = nullptr) {
        auto t0 = chrono::steady_clock::now();
        int rank[128], rank0[128];
        for (int i = 0; i < 26; i++) {
            rank[(int)cfg.b[i]] = i;
            rank0[(int)cfg.b0[i]] = i;
        }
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

        int mbits = cfg.use_M27 ? 27 : 28;
        uint32_t M = 1u << mbits;
        int shift = 32 - mbits;
        uint32_t tag_mask = (1u << shift) - 1;
        fill(n_arr.begin(), n_arr.begin() + M, 0.5f);
        memset(o_arr.data(), 0, M * sizeof(uint16_t));
        memset(c_arr.data(), 0, M);
        memset(H_arr.data(), 0, M * sizeof(uint16_t));

        unordered_map<string, uint32_t> nm_map, sm_map, sm2_map, sor_map, scnt_map;
        nm_map.reserve(300000);
        sm_map.reserve(1000000);

        int base_ctx = 63;
        int extra_ctx = (cfg.use_suf_cnt ? 2 : 0) + (cfg.use_morph_match ? 4 : 0) + (cfg.use_lcp2 ? 3 : 0);
        int n_ctx = base_ctx + extra_ctx;
        int q_len = n_ctx * 2 + 1;
        int stride = q_len + 1;
        int n_sel = 21; // 0..20 (without cuml sel 21)

        unordered_map<uint64_t, uint32_t> w_idx_map;
        vector<float> w_pool;
        w_idx_map.reserve(1400000);
        w_pool.reserve((size_t)1300000 * stride);

        auto key64 = [](const char* s, int len, int sel_idx) -> uint64_t {
            uint32_t h1 = fnv_hash(s, len, (uint32_t)(sel_idx * 2654435761u + 1));
            uint32_t h2 = fnv_hash(s, len, (uint32_t)(sel_idx * 2246822519u + 0x9e3779b9u));
            return ((uint64_t)h1 << 32) | h2;
        };

        // APMs (support 33 or 65 bins)
        int apm_bins = (cfg.apm_mode == 2) ? 65 : 33;
        float apm_scale = (cfg.apm_mode == 2) ? 4.0f : 2.0f;
        unordered_map<uint64_t, vector<float>> apm_tbl[8];
        auto getApm = [&](int tid, uint64_t key) -> float* {
            auto& tbl = apm_tbl[tid];
            auto it = tbl.find(key);
            if (it == tbl.end()) {
                vector<float> arr(apm_bins * 2, 0.0f);
                int mid = apm_bins / 2;
                for (int i = 0; i < apm_bins; i++) arr[i] = 1.0f / (1.0f + expf(-((i - mid) / apm_scale)));
                auto res = tbl.emplace(key, std::move(arr));
                return res.first->second.data();
            }
            return it->second.data();
        };

        // Learned mixer over APMs (keyed by g[0] -> 3 sets of 8 weights)
        float apm_mw[3][8];
        for (int i = 0; i < 3; i++) {
            apm_mw[i][0] = 0.65f;
            for (int j = 1; j < 7; j++) apm_mw[i][j] = 0.07f;
            apm_mw[i][7] = 0.0f; // bias
        }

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

        vector<uint32_t> x_slots(n_ctx * 2);
        vector<float> q_vals(q_len);
        vector<float*> ws_ptrs(n_sel);

        auto eval_v = [&](const string& g, const vector<uint32_t>& C_hashes,
                          const vector<string>& sel_strs, bool true_bit,
                          const string& mbKey, int l_val, const string& lastCh) -> float {
            int qi = 0;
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
                uint32_t hkey;
                if (cfg.hist_mode == 0) hkey = (uint32_t)(k + (H_arr[r] & 255) * 99);
                else if (cfg.hist_mode == 1) hkey = (uint32_t)(k + ((H_arr[r] & 255) + (o_arr[r] > 7 ? 256 : 0)) * 99);
                else if (cfg.hist_mode == 2) hkey = (uint32_t)(k + ((H_arr[r] & 255) + ((o_arr[r] > 7) + (o_arr[r] > 31)) * 256) * 99);
                else hkey = (uint32_t)(k + (H_arr[r] & 1023) * 99);

                uint32_t j2 = fnv_hash(g0_str, hkey) >> shift;
                x_slots[qi] = j2;
                float qh = logf(1.0f / n_arr[j2] - 1.0f) * cfg.hist_scale;
                float qm = logf(1.0f / n_arr[r] - 1.0f);
                if (cfg.use_clamp_q) {
                    qh = max(-4.5f, min(4.5f, qh));
                    qm = max(-5.0f, min(5.0f, qm));
                }
                q_vals[qi++] = qh;
                x_slots[qi] = r;
                q_vals[qi++] = qm;
            }
            q_vals[qi++] = -5.0f;

            float logit = 0.0f;
            for (int si = 0; si < n_sel; si++) {
                string tmp;
                const string* sp = &sel_strs[si];
                if (si == 14) {
                    tmp = sel_strs[1];
                    for (int j = 0; j < 14; j++) {
                        if (j) tmp.push_back(',');
                        tmp += (o_arr[x_slots[j]] == 0 ? "true" : "false");
                    }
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
                } else {
                    wv = &w_pool[it->second];
                }
                ws_ptrs[si] = wv;
                for (int j = 0; j < q_len; j++) logit += wv[j] * q_vals[j];
            }

            float p = 0.99999f / (1.0f + expf(-logit));
            float pFinal = p;

            auto toLogit = [](float pr) {
                pr = max(1e-5f, min(1.0f - 1e-5f, pr));
                return logf(pr / (1.0f - pr));
            };

            float* apm_a[6] = {};
            int apm_qi = 0; float apm_frac = 0.0f;
            int n_apm = 0;
            // Stage 2 for cascaded APM
            float* apm2_a[2] = {};
            int apm2_qi = 0; float apm2_frac = 0.0f;
            float apm_lgs[7] = {};
            int g0_idx = (g[0] == 'E') ? 0 : (g[0] == 'M' ? 1 : 2);

            if (cfg.apm_mode > 0) {
                float lg = max(-8.0f, min(7.999f, logit));
                float fq = (lg + 8.0f) * apm_scale;
                apm_qi = min(apm_bins - 2, max(0, (int)fq));
                apm_frac = fq - apm_qi;

                apm_a[0] = getApm(0, key64(g.data(), (int)g.size(), 100));
                apm_a[1] = getApm(1, key64(sel_strs[1].data(), (int)sel_strs[1].size(), 101));
                apm_a[2] = getApm(2, key64(sel_strs[2].data(), (int)sel_strs[2].size(), 102));
                apm_a[3] = getApm(3, key64(mbKey.data(), (int)mbKey.size(), 103));
                n_apm = 4;

                float ps[6];
                for (int i = 0; i < 4; i++)
                    ps[i] = apm_a[i][apm_qi] * (1.0f - apm_frac) + apm_a[i][apm_qi + 1] * apm_frac;

                if (cfg.apm_mode == 1 || cfg.apm_mode == 2) {
                    pFinal = 0.62f * p + 0.14f * ps[0] + 0.09f * ps[1] + 0.07f * ps[2] + 0.08f * ps[3];
                } else if (cfg.apm_mode == 3) {
                    string kl = g0_str + to_string(l_val);
                    string kc = g0_str + lastCh;
                    apm_a[4] = getApm(4, key64(kl.data(), (int)kl.size(), 104));
                    apm_a[5] = getApm(5, key64(kc.data(), (int)kc.size(), 105));
                    n_apm = 6;
                    ps[4] = apm_a[4][apm_qi] * (1.0f - apm_frac) + apm_a[4][apm_qi + 1] * apm_frac;
                    ps[5] = apm_a[5][apm_qi] * (1.0f - apm_frac) + apm_a[5][apm_qi + 1] * apm_frac;
                    apm_lgs[0] = logit;
                    for (int i = 0; i < 6; i++) apm_lgs[i + 1] = toLogit(ps[i]);
                    float lt = apm_mw[g0_idx][7];
                    for (int i = 0; i < 7; i++) lt += apm_mw[g0_idx][i] * apm_lgs[i];
                    pFinal = 0.99999f / (1.0f + expf(-lt));
                } else if (cfg.apm_mode == 4) {
                    // Cascaded 2-stage APM
                    float p1 = 0.65f * p + 0.20f * ps[0] + 0.15f * ps[1];
                    float lg2 = max(-8.0f, min(7.999f, toLogit(p1)));
                    float fq2 = (lg2 + 8.0f) * apm_scale;
                    apm2_qi = min(apm_bins - 2, max(0, (int)fq2));
                    apm2_frac = fq2 - apm2_qi;
                    string kl = g0_str + to_string(l_val);
                    apm2_a[0] = getApm(4, key64(mbKey.data(), (int)mbKey.size(), 104));
                    apm2_a[1] = getApm(5, key64(kl.data(), (int)kl.size(), 105));
                    float q0 = apm2_a[0][apm2_qi] * (1.0f - apm2_frac) + apm2_a[0][apm2_qi + 1] * apm2_frac;
                    float q1 = apm2_a[1][apm2_qi] * (1.0f - apm2_frac) + apm2_a[1][apm2_qi + 1] * apm2_frac;
                    n_apm = 2; // only 0,1 used in stage 1
                    pFinal = 0.72f * p1 + 0.16f * q0 + 0.12f * q1;
                } else if (cfg.apm_mode == 5) {
                    // 6-table prob blend
                    string kl = g0_str + to_string(l_val);
                    string kc = g0_str + lastCh;
                    apm_a[4] = getApm(4, key64(kl.data(), (int)kl.size(), 104));
                    apm_a[5] = getApm(5, key64(kc.data(), (int)kc.size(), 105));
                    n_apm = 6;
                    ps[4] = apm_a[4][apm_qi] * (1.0f - apm_frac) + apm_a[4][apm_qi + 1] * apm_frac;
                    ps[5] = apm_a[5][apm_qi] * (1.0f - apm_frac) + apm_a[5][apm_qi + 1] * apm_frac;
                    pFinal = 0.55f * p + 0.12f * ps[0] + 0.08f * ps[1] + 0.06f * ps[2] + 0.07f * ps[3] + 0.06f * ps[4] + 0.06f * ps[5];
                }
                pFinal = max(1e-5f, min(0.99999f, pFinal));
            }

            double pb = true_bit ? (double)pFinal : (double)(1.0f - pFinal);
            total_bits -= log2(pb);
            float bf = true_bit ? 1.0f : 0.0f;

            // Update APM
            for (int i = 0; i < n_apm; i++) {
                float* a = apm_a[i];
                float c0 = min(a[apm_bins + apm_qi], 96.0f);
                float c1 = min(a[apm_bins + apm_qi + 1], 96.0f);
                a[apm_qi] += (bf - a[apm_qi]) * (1.0f - apm_frac) / (c0 + 12.0f);
                a[apm_qi + 1] += (bf - a[apm_qi + 1]) * apm_frac / (c1 + 12.0f);
                if (a[apm_bins + apm_qi] < 96.0f) a[apm_bins + apm_qi] += (1.0f - apm_frac);
                if (a[apm_bins + apm_qi + 1] < 96.0f) a[apm_bins + apm_qi + 1] += apm_frac;
            }
            if (cfg.apm_mode == 4) {
                for (int i = 0; i < 2; i++) {
                    float* a = apm2_a[i];
                    float c0 = min(a[apm_bins + apm2_qi], 96.0f);
                    float c1 = min(a[apm_bins + apm2_qi + 1], 96.0f);
                    a[apm2_qi] += (bf - a[apm2_qi]) * (1.0f - apm2_frac) / (c0 + 12.0f);
                    a[apm2_qi + 1] += (bf - a[apm2_qi + 1]) * apm2_frac / (c1 + 12.0f);
                    if (a[apm_bins + apm2_qi] < 96.0f) a[apm_bins + apm2_qi] += (1.0f - apm2_frac);
                    if (a[apm_bins + apm2_qi + 1] < 96.0f) a[apm_bins + apm2_qi + 1] += apm2_frac;
                }
            }
            if (cfg.apm_mode == 3) {
                float err = (bf - pFinal) * 0.0005f;
                for (int i = 0; i < 7; i++) apm_mw[g0_idx][i] += err * apm_lgs[i];
                apm_mw[g0_idx][7] += err;
            }

            // Update mixer weights
            for (int si = 0; si < n_sel; si++) {
                float* wv = ws_ptrs[si];
                float lr;
                if (cfg.use_lr_pow) {
                    wv[q_len] += 1.0f;
                    lr = cfg.lr_floor + 1.0f / (cfg.lr_step * powf(wv[q_len], cfg.lr_pow) + cfg.lr_base);
                } else {
                    float cnt = wv[q_len];
                    cnt = (cnt != 0.0f) ? (cnt + cfg.lr_step) : cfg.lr_base;
                    wv[q_len] = cnt;
                    lr = cfg.lr_floor + 1.0f / cnt;
                }
                float e = (bf - p) * lr;
                if (cfg.use_l2) {
                    for (int j = 0; j < q_len; j++) wv[j] = wv[j] * 0.99998f + e * q_vals[j];
                } else if (cfg.use_bias_fast) {
                    for (int j = 0; j < q_len - 1; j++) wv[j] += e * q_vals[j];
                    wv[q_len - 1] += e * 2.0f * q_vals[q_len - 1];
                } else {
                    for (int j = 0; j < q_len; j++) wv[j] += e * q_vals[j];
                }
            }

            // Update counters
            int b_int = true_bit ? 1 : 0;
            for (int i = 0; i < n_ctx * 2; i++) {
                uint32_t j = x_slots[i];
                bool is_hist = (i % 2 == 0);
                int cap = is_hist ? cfg.o_cap_hist : cfg.o_cap;
                if (cfg.hist_mode == 3) H_arr[j] = (uint16_t)((H_arr[j] * 2 + 1 + b_int) & 1023);
                else H_arr[j] = (uint16_t)((H_arr[j] * 2 + 1 + b_int) & 255);
                if (o_arr[j] < cap) o_arr[j]++;
                n_arr[j] += (bf - n_arr[j]) / ((float)o_arr[j] + cfg.cnt_off);
            }

            return pFinal;
        };

        function<uint32_t(int, const string&, vector<int>, uint32_t, uint32_t, uint32_t, uint32_t)> dfs =
        [&](int nid, const string& s, vector<int> w_anc, uint32_t parentMask, uint32_t ancMask, uint32_t gpMask, uint32_t prevSibMask) -> uint32_t {
            int h = (int)s.size();
            int l = -1, k = 0;
            int r_idx = -1;
            bool has_u = false;
            vector<uint32_t> C_hashes(n_ctx, 0);
            uint32_t myMask = 0;

            // Exact match lookups
            int matchMask = -1, matchLen = 0;
            int matchMask2 = -1, matchLen2 = 0;
            int sMatchMask = -1, sMatchMask2 = -1, sMatchOr = -1, sMatchLen = 0, sMatchCnt = 0;
            string matchPref;
            for (int kk = 1; kk <= h - 2; kk++) {
                auto it = nm_map.find(s.substr(kk));
                if (it != nm_map.end()) {
                    if (matchMask < 0) {
                        matchMask = (int)it->second; matchLen = h - kk; matchPref = s.substr(0, kk);
                    } else {
                        matchMask2 = (int)it->second; matchLen2 = h - kk; break;
                    }
                }
            }
            for (int L = h - 1; L >= 3; L--) {
                string sub = s.substr(h - L);
                auto it = sm_map.find(sub);
                if (it != sm_map.end()) {
                    sMatchMask = (int)it->second;
                    auto it2 = sm2_map.find(sub);
                    sMatchMask2 = it2 == sm2_map.end() ? -1 : (int)it2->second;
                    sMatchOr = (int)sor_map[sub];
                    sMatchCnt = (int)scnt_map[sub];
                    sMatchLen = L;
                    break;
                }
            }

            // Morph matches (silent-e, y->i, doubled-letter, p root match)
            int mSilentE = -1, mY2I = -1, mDbl = -1, mPRoot = -1;
            if (cfg.use_morph_match && h >= 3) {
                auto itE = nm_map.find(s + "e");
                if (itE != nm_map.end()) mSilentE = (int)itE->second;
                if (s[h - 1] == 'y') {
                    auto itI = nm_map.find(s.substr(0, h - 1) + "i");
                    if (itI != nm_map.end()) mY2I = (int)itI->second;
                }
                if (s[h - 1] == s[h - 2]) {
                    auto itD = nm_map.find(s.substr(0, h - 1));
                    if (itD != nm_map.end()) mDbl = (int)itD->second;
                }
            }

            int lcp = 0, lcp2 = 0;
            auto calcLcp = [&]() {
                int lim = min(h, (int)t_prev.size());
                int i = 0; while (i < lim && s[i] == t_prev[i]) i++; lcp = i;
                if (cfg.use_lcp2 && out_words.size() >= 2) {
                    const string& t2 = out_words[out_words.size() - 2];
                    int lim2 = min(h, (int)t2.size());
                    int j = 0; while (j < lim2 && s[j] == t2[j]) j++; lcp2 = j;
                } else lcp2 = 0;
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
                string ph8 = toPhon(js_slice(s, -8));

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

                string l_str = to_string(l), k_str = to_string(k), h_str = to_string(h);
                string vc10 = js_slice(s, -10);
                for (char& ch : vc10) ch = (ch=='a'||ch=='e'||ch=='i'||ch=='o'||ch=='u') ? '0' : '1';
                string ws;
                for (size_t wi = 0; wi < w_anc.size(); wi++) { if (wi) ws.push_back(','); ws += to_string(w_anc[wi]); }

                string strs[55];
                int idx = 0;
                strs[idx++] = s1;
                strs[idx++] = s2;
                strs[idx++] = s3;
                strs[idx++] = js_slice(s, -4);
                strs[idx++] = js_slice(s, -5);
                strs[idx++] = js_slice(s, -6);
                strs[idx++] = js_slice(s, -7);
                strs[idx++] = p_str + "^" + l_str;
                strs[idx++] = js_slice(s, w0 - 1) + "^" + l_str;
                strs[idx++] = js_slice(s, w1) + "^" + l_str;
                strs[idx++] = h_str + s1 + "^" + l_str;
                strs[idx++] = js_substr(t_prev, h, 3) + s2 + "^" + l_str;
                strs[idx++] = to_string(w0) + "," + h_str + "^" + l_str;
                strs[idx++] = js_slice(t_prev, h) + "^" + l_str;
                strs[idx++] = js_char(t_prev, h) + js_slice(s, -4) + "^" + l_str;
                strs[idx++] = js_slice(t_prev, -2) + s1 + "^" + l_str;
                strs[idx++] = vc10 + "^" + l_str;
                strs[idx++] = fam_str(-1) + "^" + l_str;
                strs[idx++] = p_str + k_str + "^" + l_str;
                strs[idx++] = s3 + k_str + "^" + l_str;
                strs[idx++] = s1 + k_str + "^" + l_str;
                strs[idx++] = fam_str(2) + "^" + l_str;
                strs[idx++] = p_str;
                strs[idx++] = s2 + h_str;
                strs[idx++] = z_slice_map(3, h, h + 3) + s2;
                strs[idx++] = js_slice(s, -5) + l_str;
                strs[idx++] = z_slice_map(2, h - 1, h + 2) + p_str;
                strs[idx++] = p_str + h_str;
                strs[idx++] = z_slice_map(3, h - 2, h + 1);
                strs[idx++] = ws + s1;
                // 30..35 LCP
                strs[idx++] = to_string(lcp) + "^" + js_slice(tl, 0, 3) + s2;
                strs[idx++] = tl + "^" + sl;
                strs[idx++] = to_string(h - lcp) + "^" + js_slice(tl, 0, 3) + "^" + sl;
                strs[idx++] = tl + "^" + l_str;
                strs[idx++] = sl + "^" + js_char(t_prev, lcp);
                strs[idx++] = js_slice(t_prev, lcp - 1, lcp + 3) + "^" + s2;
                // 36..45 Masks
                strs[idx++] = to_string(myMask) + "^" + p_str;
                strs[idx++] = to_string(ancMask) + "^" + p_str;
                strs[idx++] = to_string(ancMask) + "^" + s2;
                strs[idx++] = to_string(parentMask) + "^" + s2;
                strs[idx++] = to_string(myMask) + "^" + s2;
                strs[idx++] = to_string(myMask) + "^" + l_str;
                strs[idx++] = to_string(ancMask) + "^" + to_string(h - w0) + s1;
                strs[idx++] = to_string(parentMask) + "^" + p_str;
                strs[idx++] = to_string(gpMask) + "^" + s2;
                strs[idx++] = to_string(prevSibMask) + "^" + s2;
                // 46..50 Phon6
                strs[idx++] = ph8;
                strs[idx++] = js_slice(ph8, -5) + s1;
                strs[idx++] = js_slice(ph8, -4) + "^" + l_str;
                strs[idx++] = toPhon(p_str) + "^" + l_str;
                strs[idx++] = toPhon(s3) + "^" + toPhon(js_slice(tl, 0, 3));

                for (int i = 0; i < 51; i++) C_hashes[i] = fnv_hash(to_string(i) + strs[i]);

                int epos = 63;
                if (cfg.use_suf_cnt) epos += 2;
                if (cfg.use_morph_match) epos += 4;
                if (cfg.use_lcp2) {
                    const string& t2 = out_words.size() >= 2 ? out_words[out_words.size() - 2] : t_prev;
                    string tl2 = js_slice(t2, lcp2);
                    string sl2 = js_slice(s, lcp2);
                    C_hashes[epos++] = fnv_hash("L2A" + to_string(lcp2) + "^" + js_slice(tl2, 0, 3) + s2);
                    C_hashes[epos++] = fnv_hash("L2B" + tl2 + "^" + sl2);
                    C_hashes[epos++] = fnv_hash("L2C" + to_string(h - lcp2) + "^" + js_slice(tl2, 0, 3) + "^" + sl2);
                }
            };

            vector<string> sel_strs(n_sel);
            auto callV = [&](const string& g, bool true_bit, int cIdx = -1) -> float {
                compute_static();
                int w0 = w_anc[0];
                string p_str = js_slice(s, w0);
                string s1 = js_slice(s, -1), s2 = js_slice(s, -2), s3 = js_slice(s, -3);
                char g0 = g[0];
                string g0s(1, g0);

                int mb = matchMask >= 0 ? getMatchBit(matchMask, g0, l, cIdx) : 2;
                int smb = sMatchMask >= 0 ? getMatchBit(sMatchMask, g0, l, cIdx) : 2;
                int somb = sMatchOr >= 0 ? getMatchBit(sMatchOr, g0, l, cIdx) : 2;
                int mb2 = matchMask2 >= 0 ? getMatchBit(matchMask2, g0, l, cIdx) : 2;
                int smb2 = sMatchMask2 >= 0 ? getMatchBit(sMatchMask2, g0, l, cIdx) : 2;
                int amb = 2;
                if ((int)t_prev.size() >= h && h >= 2) {
                    auto it = nm_map.find(t_prev.substr(0, h));
                    if (it != nm_map.end()) amb = getMatchBit(it->second, g0, l, cIdx);
                }
                int psm = prevSibMask ? getMatchBit(prevSibMask, g0, l, cIdx) : 2;

                int pos = 51;
                if (matchMask >= 0) {
                    auto itP = nm_map.find(matchPref);
                    int piw = itP != nm_map.end() ? ((itP->second >> 26) & 1) : 2;
                    C_hashes[pos++] = fnv_hash("M0" + to_string(mb) + "_" + to_string(min(matchLen, 9)));
                    C_hashes[pos++] = fnv_hash("M1" + to_string(mb) + "_" + matchPref + "_" + to_string(min(matchLen, 6)));
                    C_hashes[pos++] = fnv_hash("M2" + to_string(mb) + "_" + to_string(piw) + "_" + to_string(min(matchLen, 9)));
                    C_hashes[pos++] = fnv_hash("M3" + to_string(mb) + "_" + to_string(min(matchLen, 9)) + "_" + to_string(min(getRemCnt(matchMask, l), 4)));
                    C_hashes[pos++] = fnv_hash("M4" + to_string(mb) + "_" + to_string(min(matchLen, 9)) + "_" + s2);
                } else {
                    C_hashes[pos++] = fnv_hash("M0N");
                    C_hashes[pos++] = fnv_hash("M1N");
                    C_hashes[pos++] = fnv_hash("M2N");
                    C_hashes[pos++] = fnv_hash("M3N");
                    C_hashes[pos++] = fnv_hash("M4N");
                }
                if (sMatchMask >= 0) {
                    C_hashes[pos++] = fnv_hash("S0" + to_string(smb) + "_" + to_string(somb) + "_" + to_string(min(sMatchLen, 10)));
                    C_hashes[pos++] = fnv_hash("S1" + to_string(smb) + "_" + to_string(min(sMatchLen, 10)) + "_" + to_string(min(getRemCnt(sMatchMask, l), 4)));
                    C_hashes[pos++] = fnv_hash("S2" + to_string(smb) + "_" + to_string(min(sMatchLen, 10)) + "_" + to_string(l));
                } else {
                    C_hashes[pos++] = fnv_hash("S0N");
                    C_hashes[pos++] = fnv_hash("S1N");
                    C_hashes[pos++] = fnv_hash("S2N");
                }
                C_hashes[pos++] = fnv_hash("V0" + to_string(mb2) + "_" + to_string(min(matchLen2, 7)));
                C_hashes[pos++] = fnv_hash("V1" + to_string(smb2) + "_" + to_string(min(sMatchLen, 8)));
                C_hashes[pos++] = fnv_hash("V2" + to_string(amb) + "_" + to_string(min(h - lcp, 5)));
                C_hashes[pos++] = fnv_hash("V3" + to_string(psm) + "_" + s2);

                if (cfg.use_suf_cnt) {
                    int cb = sMatchCnt <= 1 ? sMatchCnt : sMatchCnt <= 3 ? 2 : sMatchCnt <= 12 ? 3 : 4;
                    C_hashes[pos++] = fnv_hash("SC0" + to_string(smb) + "_" + to_string(cb) + "_" + to_string(min(sMatchLen, 8)));
                    C_hashes[pos++] = fnv_hash("SC1" + to_string(somb) + "_" + to_string(cb) + "_" + to_string(min(sMatchLen, 8)));
                }
                if (cfg.use_morph_match) {
                    if (p_str.size() >= 2) {
                        auto itPR = nm_map.find(p_str);
                        mPRoot = itPR != nm_map.end() ? (int)itPR->second : -1;
                    } else mPRoot = -1;
                    int bE = mSilentE >= 0 ? getMatchBit(mSilentE, g0, l, cIdx) : 2;
                    int bY = mY2I >= 0 ? getMatchBit(mY2I, g0, l, cIdx) : 2;
                    int bD = mDbl >= 0 ? getMatchBit(mDbl, g0, l, cIdx) : 2;
                    int bP = mPRoot >= 0 ? getMatchBit(mPRoot, g0, l, cIdx) : 2;
                    C_hashes[pos++] = fnv_hash("MM0" + to_string(bE) + "_" + s2);
                    C_hashes[pos++] = fnv_hash("MM1" + to_string(bY) + "_" + s2);
                    C_hashes[pos++] = fnv_hash("MM2" + to_string(bD) + "_" + s2);
                    C_hashes[pos++] = fnv_hash("MM3" + to_string(bP) + "_" + to_string(min((int)p_str.size(), 6)));
                }

                string u1 = g0s + to_string(min(h, 9));
                sel_strs[0] = g;
                sel_strs[1] = u1;
                sel_strs[2] = g0s + to_string(min((int)p_str.size(), 6));
                sel_strs[3] = g + s2;
                sel_strs[4] = g + js_slice(p_str, 0, 3) + to_string(l);
                sel_strs[5] = g + s3;
                sel_strs[6] = g0s + s2 + to_string(l);
                sel_strs[7] = g0s + js_char(t_prev, h);
                sel_strs[8] = g + to_string(min(h - w0, 2)) + s1;
                {
                    int on = (int)out_words.size();
                    int st = max(0, on - 3);
                    string res = g;
                    for (int idx = st; idx < on; idx++) {
                        if (idx > st) res.push_back(',');
                        if (h < (int)out_words[idx].size()) res.push_back(out_words[idx][h]);
                    }
                    sel_strs[9] = res;
                }
                sel_strs[10] = g + js_slice(s, -4);
                sel_strs[11] = g + js_slice(t_prev, h, h + 2) + s1;
                sel_strs[12] = g0s + js_slice(s, -5);
                sel_strs[13] = g + js_slice(p_str, -3);
                sel_strs[14] = u1;
                sel_strs[15] = matchMask >= 0 ? (g0s + "M" + to_string(mb) + to_string(min(matchLen, 7))) : (g0s + "MN");
                sel_strs[16] = sMatchMask >= 0 ? (g0s + "S" + to_string(smb) + to_string(somb) + to_string(min(sMatchLen, 8))) : (g0s + "SN");
                sel_strs[17] = g0s + "D" + to_string(min(h - lcp, 6)) + (lcp < (int)t_prev.size() ? string(1, t_prev[lcp]) : "");
                sel_strs[18] = g + "D" + to_string(min(h - lcp, 4)) + js_slice(s, lcp, lcp + 2);
                sel_strs[19] = g0s + "K" + to_string(myMask & 31) + to_string(min(k, 4));
                sel_strs[20] = g0s + "Q" + to_string(ancMask & 31) + to_string(min((int)p_str.size(), 4));

                string mbKey = g0s + (matchMask >= 0 ? ("M" + to_string(mb)) : "N") + (sMatchMask >= 0 ? to_string(smb) : "");
                return eval_v(g, C_hashes, sel_strs, true_bit, mbKey, l, s1);
            };

            const Node& nd = nodes[nid];
            bool e = false;
            if (!s.empty()) {
                callV("E", nd.is_word);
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

            if (s.empty()) {
                uint32_t psm = 0;
                for (auto& pr : nd.ch) psm = dfs(pr.second, string(1, pr.first), w_anc, 0, 0, 0, psm);
                return 0;
            }

            uint32_t nextAncMask = e ? myMask : ancMask;
            uint32_t childPrevMask = 0;
            for (;;) {
                bool has_ch = k < (int)nd.ch.size();
                if (!(!k && !e && !s.empty())) {
                    string mkey = "M"; mkey += (e ? "true" : "false"); mkey += (!k ? "true" : "false");
                    callV(mkey, has_ch, -1);
                }
                if (!has_ch) break;
                char ch_c = nd.ch[k].first;
                int ch_nid = nd.ch[k].second;
                int r_ch = rank[(int)ch_c];
                int c = l;
                while (++c < 25) {
                    bool is_hit = (c == r_ch);
                    string lkey = "L"; lkey.push_back(cfg.b[c]);
                    callV(lkey, is_hit, c);
                    if (is_hit) break;
                }
                myMask |= (1u << r_ch);
                if (e) nextAncMask = myMask;
                childPrevMask = dfs(ch_nid, s + ch_c, w_anc, myMask, nextAncMask, parentMask, childPrevMask);
                l = r_ch;
                has_u = false;
                k++;
            }

            if (h >= 1) {
                nm_map[s] = myMask;
                int maxL = min(h, 12);
                for (int L = maxL; L >= 3; L--) {
                    string sub = s.substr(h - L);
                    auto it = sm_map.find(sub);
                    if (it != sm_map.end()) sm2_map[sub] = it->second;
                    sm_map[sub] = myMask;
                    sor_map[sub] |= myMask;
                    scnt_map[sub]++;
                }
            }
            return myMask;
        };

        dfs(0, "", {0, 0}, 0, 0, 0, 0);
        auto t1 = chrono::steady_clock::now();
        if (out_sec) *out_sec = chrono::duration<double>(t1 - t0).count();
        return total_bits / log2(144.0);
    }
};

int main() {
    Engine eng("/Users/senokay/Works/git/golfhorse/wordlist.asc/wordlist.asc");
    ExpCfg base; base.name = "w6_base";
    vector<ExpCfg> cfgs;
    cfgs.push_back(base);

    // 1. History & Counter Cap experiments
    { auto c = base; c.name = "hist_o7"; c.hist_mode = 1; cfgs.push_back(c); }
    { auto c = base; c.name = "hist_o7_31"; c.hist_mode = 2; cfgs.push_back(c); }
    { auto c = base; c.name = "hist_10bit"; c.hist_mode = 3; cfgs.push_back(c); }
    { auto c = base; c.name = "ocap_1024"; c.o_cap = 1024; c.o_cap_hist = 1024; cfgs.push_back(c); }
    { auto c = base; c.name = "ocap_h64"; c.o_cap = 255; c.o_cap_hist = 64; cfgs.push_back(c); }
    { auto c = base; c.name = "ocap_m1024_h128"; c.o_cap = 1024; c.o_cap_hist = 128; cfgs.push_back(c); }

    // 2. APM experiments
    { auto c = base; c.name = "apm_65bin"; c.apm_mode = 2; cfgs.push_back(c); }
    { auto c = base; c.name = "apm_logit_mix"; c.apm_mode = 3; cfgs.push_back(c); }
    { auto c = base; c.name = "apm_casc2"; c.apm_mode = 4; cfgs.push_back(c); }
    { auto c = base; c.name = "apm_prob6"; c.apm_mode = 5; cfgs.push_back(c); }

    // 3. New feature groups
    { auto c = base; c.name = "suf_cnt"; c.use_suf_cnt = true; cfgs.push_back(c); }
    { auto c = base; c.name = "morph_match"; c.use_morph_match = true; cfgs.push_back(c); }
    { auto c = base; c.name = "lcp2"; c.use_lcp2 = true; cfgs.push_back(c); }

    // 4. Mixer schedule / regularization
    { auto c = base; c.name = "lr_pow08"; c.use_lr_pow = true; c.lr_pow = 0.8f; c.lr_step = 180.0f; cfgs.push_back(c); }
    { auto c = base; c.name = "bias_fast"; c.use_bias_fast = true; cfgs.push_back(c); }
    { auto c = base; c.name = "l2_decay"; c.use_l2 = true; cfgs.push_back(c); }
    { auto c = base; c.name = "clamp_q"; c.use_clamp_q = true; cfgs.push_back(c); }
    { auto c = base; c.name = "M27_mem"; c.use_M27 = true; cfgs.push_back(c); }

    double baseVal = 0;
    for (size_t i = 0; i < cfgs.size(); i++) {
        double sec;
        double v = eng.run(cfgs[i], &sec);
        if (i == 0) baseVal = v;
        printf("%-18s ideal144=%8.2f (diff=%+7.2f) sec=%5.2f\n", cfgs[i].name.c_str(), v, v - baseVal, sec);
        fflush(stdout);
    }
    return 0;
}
