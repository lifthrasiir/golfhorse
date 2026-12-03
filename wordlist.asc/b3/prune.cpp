// Multi-threaded C++ LOO profiler, greedy pruner, order searcher, and hyperparameter tuner
// Compile: /opt/homebrew/opt/llvm/bin/clang++ -O3 -mcpu=native -std=c++20 -pthread prune.cpp -o prune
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
#include <mutex>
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

static const char* CTX_NAMES[72] = {
    "s-1","s-2","s-3","s-4","s-5","s-6","s-7",
    "p^l","sw0m1^l","sw1^l","hs1^l","t3s2^l","w0h^l","th^l","ths4^l","t2s1^l","vc10^l","fam^l","pk^l","s3k^l","s1k^l","fam2^l",
    "p","s2h","z3h3s2","s5l","z2h12p","ph","z3h21","ws1",
    "lcp1_t3s2","lcp1_tlsl","lcp1_dt3sl","lcp1_tll","lcp1_sltc","lcp1_tm13s2",
    "myM_p","ancM_p","ancM_s2","parM_s2","myM_s2","myM_l","ancM_ds1","parM_p","gpM_s2","psibM_s2",
    "ph8","ph5s1","ph4l","php_l","phs3_pht3",
    "M0_mbml","M1_mbpref","M2_mbpiw","M3_mbrem","M4_mbs2","S0_smbor","S1_smbrem","S2_smbl","V0_mb2","V1_smb2","V2_amb","V3_psm",
    "lcp2_t3s2","lcp2_tlsl","lcp2_dt3sl","lcp2_tll",
    "lcp3_t3s2","lcp3_tlsl","lcp3_dt3sl",
    "lcp12_jt","myM_t3"
};

static const char* SEL_NAMES[23] = {
    "U0_g","U1_g0h","U2_g0p","U3_gs2","U4_gp3l","U5_gs3","U6_g0s2l","U7_g0th","U8_gds1","U9_gz3h",
    "U10_gs4","U11_gt2s1","U12_g0s5","U13_gp3","U14_seen",
    "S15_M","S16_S","S17_D1","S18_D1f","S19_myM","S20_ancM","S21_D2","S22_phon"
};

struct Node {
    bool is_word = false;
    vector<pair<char, int>> ch;
};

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
                if (nxt < 0) {
                    nxt = (int)base_nodes.size();
                    base_nodes.push_back(Node());
                    base_nodes[cur].ch.push_back({ch, nxt});
                }
                cur = nxt;
            }
            base_nodes[cur].is_word = true;
        }
    }
};

struct Config {
    string b = "seiarlntoudygmcpbhfvwkzxjq";
    string b0 = "stacflghwvebkmyrpdinoujqzx";
    float w_init = -0.0014f;
    float lr_floor = 1.0f / 18000.0f;
    float lr_step = 72.0f;
    float lr_base = 1800.0f;
    float hist_scale = 0.5f;
    float cnt_off = 0.15f;
    float bias_val = -5.0f;
    int apm_mode = 1; // 0=off, 1=4-tbl, 2=2-tbl(g,U1), 3=3-tbl(g,U1,mb)
    float apm_w0 = 0.62f, apm_w1 = 0.14f, apm_w2 = 0.09f, apm_w3 = 0.07f, apm_w4 = 0.08f;
    float apm_cap = 96.0f, apm_off = 12.0f;
    int match_hash_bits = 0; // 0=exact map, >0=Int32 hash table
    int M_bits = 28;
    vector<int> ctx_ids;
    vector<int> sel_ids;
};

struct WorkerMem {
    vector<Node> nodes;
    vector<float> n_arr;
    vector<uint8_t> o_arr;
    vector<uint8_t> c_arr;
    vector<uint8_t> H_arr;
    WorkerMem(const WordlistData& wd) : nodes(wd.base_nodes) {
        uint32_t M = 1u << 28;
        n_arr.resize(M);
        o_arr.resize(M);
        c_arr.resize(M);
        H_arr.resize(M);
    }

    double eval(const Config& cfg) {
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

        uint32_t M = 1u << cfg.M_bits;
        int shift = 32 - cfg.M_bits;
        uint32_t tag_mask = (1u << shift) - 1;
        fill(n_arr.begin(), n_arr.begin() + M, 0.5f);
        memset(o_arr.data(), 0, M);
        memset(c_arr.data(), 0, M);
        memset(H_arr.data(), 0, M);

        // Check what features are needed
        bool need_nm = false, need_sm = false, need_lcp2 = false, need_lcp3 = false, need_phon = false;
        for (int id : cfg.ctx_ids) {
            if ((id >= 51 && id <= 55) || id == 59 || id == 61) need_nm = true;
            if ((id >= 56 && id <= 58) || id == 60) need_sm = true;
            if ((id >= 63 && id <= 66) || id == 70) need_lcp2 = true;
            if (id >= 67 && id <= 69) need_lcp3 = true;
            if (id >= 46 && id <= 50) need_phon = true;
        }
        for (int id : cfg.sel_ids) {
            if (id == 15) need_nm = true;
            if (id == 16) need_sm = true;
            if (id == 21) need_lcp2 = true;
            if (id == 22) need_phon = true;
        }
        if (cfg.apm_mode == 1 || cfg.apm_mode == 3) { need_nm = true; need_sm = true; }

        unordered_map<string, uint32_t> nm_map, sm_map, sm2_map, sor_map;
        if (need_nm) nm_map.reserve(300000);
        if (need_sm) { sm_map.reserve(900000); sm2_map.reserve(500000); sor_map.reserve(900000); }

        int n_ctx = (int)cfg.ctx_ids.size();
        int q_len = n_ctx * 2 + 1;
        int stride = q_len + 1;
        int n_sel = (int)cfg.sel_ids.size();

        vector<int> static_pos, dyn_pos;
        for (int i = 0; i < n_ctx; i++) {
            int id = cfg.ctx_ids[i];
            if (id >= 51 && id <= 62) dyn_pos.push_back(i);
            else static_pos.push_back(i);
        }

        unordered_map<uint64_t, uint32_t> w_idx_map;
        vector<float> w_pool;
        w_idx_map.reserve(1350000);
        w_pool.reserve((size_t)1280000 * stride);

        auto key64 = [](const char* s, int len, int sel_idx) -> uint64_t {
            uint32_t h1 = fnv_hash(s, len, (uint32_t)(sel_idx * 2654435761u + 1));
            uint32_t h2 = fnv_hash(s, len, (uint32_t)(sel_idx * 2246822519u + 0x9e3779b9u));
            return ((uint64_t)h1 << 32) | h2;
        };

        unordered_map<uint64_t, vector<float>> apm_tbl[4];
        auto getApm = [&](int tid, uint64_t key) -> float* {
            auto& tbl = apm_tbl[tid];
            auto it = tbl.find(key);
            if (it == tbl.end()) {
                vector<float> arr(66, 0.0f);
                for (int i = 0; i < 33; i++) arr[i] = 1.0f / (1.0f + expf(-((i - 16) * 0.5f)));
                auto res = tbl.emplace(key, std::move(arr));
                return res.first->second.data();
            }
            return it->second.data();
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
        out_words.reserve(110000);
        string t_prev = "";
        double total_bits = 0.0;

        vector<uint32_t> x_slots(n_ctx * 2);
        vector<float> q_vals(q_len);
        vector<float*> ws_ptrs(n_sel);

        auto eval_v = [&](const string& g, const vector<uint32_t>& C_hashes,
                          const vector<string>& sel_strs, bool true_bit,
                          const string& u1_str, const string& u2_str, const string& mbKey) -> float {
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
                uint32_t j2 = fnv_hash(g0_str, (uint32_t)(k + H_arr[r] * 99)) >> shift;
                x_slots[qi] = j2;
                q_vals[qi++] = logf(1.0f / n_arr[j2] - 1.0f) * cfg.hist_scale;
                x_slots[qi] = r;
                q_vals[qi++] = logf(1.0f / n_arr[r] - 1.0f);
            }
            q_vals[qi++] = cfg.bias_val;

            float logit = 0.0f;
            for (int si = 0; si < n_sel; si++) {
                int sid = cfg.sel_ids[si];
                string tmp;
                const string* sp = &sel_strs[si];
                if (sid == 14) {
                    tmp = u1_str;
                    int lim = min(14, n_ctx * 2);
                    for (int j = 0; j < lim; j++) {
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

            float* apm_a[4] = {};
            int apm_qi = 0; float apm_frac = 0.0f;
            int n_apm = 0;
            if (cfg.apm_mode > 0) {
                float lg = max(-8.0f, min(7.999f, logit));
                float fq = (lg + 8.0f) * 2.0f;
                apm_qi = min(31, max(0, (int)fq));
                apm_frac = fq - apm_qi;
                apm_a[0] = getApm(0, key64(g.data(), (int)g.size(), 100));
                apm_a[1] = getApm(1, key64(u1_str.data(), (int)u1_str.size(), 101));
                float p1 = apm_a[0][apm_qi] * (1.0f - apm_frac) + apm_a[0][apm_qi + 1] * apm_frac;
                float p2 = apm_a[1][apm_qi] * (1.0f - apm_frac) + apm_a[1][apm_qi + 1] * apm_frac;
                if (cfg.apm_mode == 1) {
                    apm_a[2] = getApm(2, key64(u2_str.data(), (int)u2_str.size(), 102));
                    apm_a[3] = getApm(3, key64(mbKey.data(), (int)mbKey.size(), 103));
                    float p3 = apm_a[2][apm_qi] * (1.0f - apm_frac) + apm_a[2][apm_qi + 1] * apm_frac;
                    float p4 = apm_a[3][apm_qi] * (1.0f - apm_frac) + apm_a[3][apm_qi + 1] * apm_frac;
                    n_apm = 4;
                    pFinal = cfg.apm_w0 * p + cfg.apm_w1 * p1 + cfg.apm_w2 * p2 + cfg.apm_w3 * p3 + cfg.apm_w4 * p4;
                } else if (cfg.apm_mode == 2) {
                    n_apm = 2;
                    pFinal = 0.72f * p + 0.16f * p1 + 0.12f * p2;
                } else if (cfg.apm_mode == 3) {
                    apm_a[2] = getApm(3, key64(mbKey.data(), (int)mbKey.size(), 103));
                    float p3 = apm_a[2][apm_qi] * (1.0f - apm_frac) + apm_a[2][apm_qi + 1] * apm_frac;
                    n_apm = 3;
                    pFinal = 0.66f * p + 0.15f * p1 + 0.10f * p2 + 0.09f * p3;
                }
                pFinal = max(1e-5f, min(0.99999f, pFinal));
            }

            double pb = true_bit ? (double)pFinal : (double)(1.0f - pFinal);
            total_bits -= log2(pb);
            float bf = true_bit ? 1.0f : 0.0f;

            for (int i = 0; i < n_apm; i++) {
                float* a = apm_a[i];
                float c0 = min(a[33 + apm_qi], cfg.apm_cap);
                float c1 = min(a[33 + apm_qi + 1], cfg.apm_cap);
                a[apm_qi] += (bf - a[apm_qi]) * (1.0f - apm_frac) / (c0 + cfg.apm_off);
                a[apm_qi + 1] += (bf - a[apm_qi + 1]) * apm_frac / (c1 + cfg.apm_off);
                if (a[33 + apm_qi] < cfg.apm_cap) a[33 + apm_qi] += (1.0f - apm_frac);
                if (a[33 + apm_qi + 1] < cfg.apm_cap) a[33 + apm_qi + 1] += apm_frac;
            }

            for (int si = 0; si < n_sel; si++) {
                float* wv = ws_ptrs[si];
                float cnt = wv[q_len];
                cnt = (cnt != 0.0f) ? (cnt + cfg.lr_step) : cfg.lr_base;
                wv[q_len] = cnt;
                float e = (bf - p) * (cfg.lr_floor + 1.0f / cnt);
                for (int j = 0; j < q_len; j++) wv[j] += e * q_vals[j];
            }

            int b_int = true_bit ? 1 : 0;
            for (int i = 0; i < n_ctx * 2; i++) {
                uint32_t j = x_slots[i];
                H_arr[j] = (uint8_t)((H_arr[j] * 2 + 1 + b_int) & 255);
                if (o_arr[j] < 255) o_arr[j]++;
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

            int matchMask = -1, matchLen = 0;
            int matchMask2 = -1, matchLen2 = 0;
            int sMatchMask = -1, sMatchMask2 = -1, sMatchOr = -1, sMatchLen = 0;
            string matchPref;
            if (need_nm) {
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
            }
            if (need_sm) {
                for (int L = h - 1; L >= 3; L--) {
                    string sub = s.substr(h - L);
                    auto it = sm_map.find(sub);
                    if (it != sm_map.end()) {
                        sMatchMask = (int)it->second;
                        auto it2 = sm2_map.find(sub);
                        sMatchMask2 = it2 == sm2_map.end() ? -1 : (int)it2->second;
                        sMatchOr = (int)sor_map[sub];
                        sMatchLen = L;
                        break;
                    }
                }
            }

            int lcp1 = 0, lcp2 = 0, lcp3 = 0;
            auto calcLcps = [&]() {
                int lim = min(h, (int)t_prev.size());
                int i = 0; while (i < lim && s[i] == t_prev[i]) i++; lcp1 = i;
                if (need_lcp2 && out_words.size() >= 2) {
                    const string& t2 = out_words[out_words.size() - 2];
                    int lim2 = min(h, (int)t2.size());
                    int j = 0; while (j < lim2 && s[j] == t2[j]) j++; lcp2 = j;
                } else lcp2 = 0;
                if (need_lcp3 && out_words.size() >= 3) {
                    const string& t3 = out_words[out_words.size() - 3];
                    int lim3 = min(h, (int)t3.size());
                    int j = 0; while (j < lim3 && s[j] == t3[j]) j++; lcp3 = j;
                } else lcp3 = 0;
            };
            calcLcps();

            auto compute_static = [&]() {
                if (has_u) return;
                has_u = true;
                calcLcps();
                int w0 = w_anc[0], w1 = w_anc[1];
                string p_str = js_slice(s, w0);
                string tl1 = js_slice(t_prev, lcp1);
                string sl1 = js_slice(s, lcp1);
                const string& t2 = (need_lcp2 && out_words.size() >= 2) ? out_words[out_words.size() - 2] : t_prev;
                const string& t3 = (need_lcp3 && out_words.size() >= 3) ? out_words[out_words.size() - 3] : t_prev;
                string tl2 = need_lcp2 ? js_slice(t2, lcp2) : "";
                string sl2 = need_lcp2 ? js_slice(s, lcp2) : "";
                string tl3 = need_lcp3 ? js_slice(t3, lcp3) : "";
                string sl3 = need_lcp3 ? js_slice(s, lcp3) : "";

                string s1 = js_slice(s, -1), s2 = js_slice(s, -2), s3 = js_slice(s, -3);
                string ph8 = need_phon ? toPhon(js_slice(s, -8)) : "";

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
                            for (size_t wi = 0; wi < w_anc.size(); wi++) { if (wi) ws.push_back(','); ws += to_string(w_anc[wi]); }
                            str = ws + s1;
                            break;
                        }
                        case 30: str = to_string(lcp1) + "^" + js_slice(tl1, 0, 3) + s2; break;
                        case 31: str = tl1 + "^" + sl1; break;
                        case 32: str = to_string(h - lcp1) + "^" + js_slice(tl1, 0, 3) + "^" + sl1; break;
                        case 33: str = tl1 + "^" + l_str; break;
                        case 34: str = sl1 + "^" + js_char(t_prev, lcp1); break;
                        case 35: str = js_slice(t_prev, lcp1 - 1, lcp1 + 3) + "^" + s2; break;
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
                        case 46: str = ph8; break;
                        case 47: str = js_slice(ph8, -5) + s1; break;
                        case 48: str = js_slice(ph8, -4) + "^" + l_str; break;
                        case 49: str = toPhon(p_str) + "^" + l_str; break;
                        case 50: str = toPhon(s3) + "^" + toPhon(js_slice(tl1, 0, 3)); break;
                        case 63: str = to_string(lcp2) + "^" + js_slice(tl2, 0, 3) + s2; break;
                        case 64: str = tl2 + "^" + sl2; break;
                        case 65: str = to_string(h - lcp2) + "^" + js_slice(tl2, 0, 3) + "^" + sl2; break;
                        case 66: str = tl2 + "^" + l_str; break;
                        case 67: str = to_string(lcp3) + "^" + js_slice(tl3, 0, 3) + s2; break;
                        case 68: str = tl3 + "^" + sl3; break;
                        case 69: str = to_string(h - lcp3) + "^" + js_slice(tl3, 0, 3) + "^" + sl3; break;
                        case 70: str = js_slice(tl1, 0, 2) + "," + js_slice(tl2, 0, 2) + "^" + sl1; break;
                        case 71: str = to_string(myMask) + "^" + js_slice(tl1, 0, 3); break;
                    }
                    C_hashes[pos] = fnv_hash(to_string(id) + "_" + str);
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
                if (need_nm && (int)t_prev.size() >= h && h >= 2) {
                    auto it = nm_map.find(t_prev.substr(0, h));
                    if (it != nm_map.end()) amb = getMatchBit(it->second, g0, l, cIdx);
                }
                int psm = prevSibMask ? getMatchBit(prevSibMask, g0, l, cIdx) : 2;

                for (int pos : dyn_pos) {
                    int id = cfg.ctx_ids[pos];
                    string str;
                    switch (id) {
                        case 51: str = matchMask >= 0 ? ("M0" + to_string(mb) + "_" + to_string(min(matchLen, 9))) : "M0N"; break;
                        case 52: str = matchMask >= 0 ? ("M1" + to_string(mb) + "_" + matchPref + "_" + to_string(min(matchLen, 6))) : "M1N"; break;
                        case 53: {
                            if (matchMask >= 0) {
                                auto itP = nm_map.find(matchPref);
                                int piw = itP != nm_map.end() ? ((itP->second >> 26) & 1) : 2;
                                str = "M2" + to_string(mb) + "_" + to_string(piw) + "_" + to_string(min(matchLen, 9));
                            } else str = "M2N";
                            break;
                        }
                        case 54: str = matchMask >= 0 ? ("M3" + to_string(mb) + "_" + to_string(min(matchLen, 9)) + "_" + to_string(min(getRemCnt(matchMask, l), 4))) : "M3N"; break;
                        case 55: str = matchMask >= 0 ? ("M4" + to_string(mb) + "_" + to_string(min(matchLen, 9)) + "_" + s2) : "M4N"; break;
                        case 56: str = sMatchMask >= 0 ? ("S0" + to_string(smb) + "_" + to_string(somb) + "_" + to_string(min(sMatchLen, 10))) : "S0N"; break;
                        case 57: str = sMatchMask >= 0 ? ("S1" + to_string(smb) + "_" + to_string(min(sMatchLen, 10)) + "_" + to_string(min(getRemCnt(sMatchMask, l), 4))) : "S1N"; break;
                        case 58: str = sMatchMask >= 0 ? ("S2" + to_string(smb) + "_" + to_string(min(sMatchLen, 10)) + "_" + to_string(l)) : "S2N"; break;
                        case 59: str = "V0" + to_string(mb2) + "_" + to_string(min(matchLen2, 7)); break;
                        case 60: str = "V1" + to_string(smb2) + "_" + to_string(min(sMatchLen, 8)); break;
                        case 61: str = "V2" + to_string(amb) + "_" + to_string(min(h - lcp1, 5)); break;
                        case 62: str = "V3" + to_string(psm) + "_" + s2; break;
                    }
                    C_hashes[pos] = fnv_hash(str);
                }

                string u1 = g0s + to_string(min(h, 9));
                string u2 = g0s + to_string(min((int)p_str.size(), 6));
                const string& t2 = (need_lcp2 && out_words.size() >= 2) ? out_words[out_words.size() - 2] : t_prev;

                for (int si = 0; si < n_sel; si++) {
                    int sid = cfg.sel_ids[si];
                    switch (sid) {
                        case 0: sel_strs[si] = g; break;
                        case 1: sel_strs[si] = u1; break;
                        case 2: sel_strs[si] = u2; break;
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
                        case 17: sel_strs[si] = g0s + "D" + to_string(min(h - lcp1, 6)) + (lcp1 < (int)t_prev.size() ? string(1, t_prev[lcp1]) : ""); break;
                        case 18: sel_strs[si] = g + "D" + to_string(min(h - lcp1, 4)) + js_slice(s, lcp1, lcp1 + 2); break;
                        case 19: sel_strs[si] = g0s + "K" + to_string(myMask & 31) + to_string(min(k, 4)); break;
                        case 20: sel_strs[si] = g0s + "Q" + to_string(ancMask & 31) + to_string(min((int)p_str.size(), 4)); break;
                        case 21: sel_strs[si] = g0s + "E" + to_string(min(h - lcp2, 6)) + (lcp2 < (int)t2.size() ? string(1, t2[lcp2]) : ""); break;
                        case 22: sel_strs[si] = g0s + "P" + toPhon(s3); break;
                    }
                }

                string mbKey = g0s + (matchMask >= 0 ? ("M" + to_string(mb)) : "N") + (sMatchMask >= 0 ? to_string(smb) : "");
                return eval_v(g, C_hashes, sel_strs, true_bit, u1, u2, mbKey);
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
                if (need_nm) nm_map[s] = myMask;
                if (need_sm) {
                    int maxL = min(h, 12);
                    for (int L = maxL; L >= 3; L--) {
                        string sub = s.substr(h - L);
                        auto it = sm_map.find(sub);
                        if (it != sm_map.end()) sm2_map[sub] = it->second;
                        sm_map[sub] = myMask;
                        sor_map[sub] |= myMask;
                    }
                }
            }
            return myMask;
        };

        dfs(0, "", {0, 0}, 0, 0, 0, 0);
        return total_bits / log2(144.0);
    }
};

// Run a batch of Configs across P threads
vector<double> eval_batch(const WordlistData& wd, const vector<Config>& cfgs, int P = 5) {
    int N = (int)cfgs.size();
    vector<double> res(N, 0.0);
    atomic<int> next_idx(0);
    int n_threads = min(P, N);
    vector<thread> threads;
    for (int t = 0; t < n_threads; t++) {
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

vector<int> parse_ints(const string& s) {
    vector<int> res;
    stringstream ss(s);
    string item;
    while (getline(ss, item, ',')) if (!item.empty()) res.push_back(stoi(item));
    return res;
}

int main(int argc, char** argv) {
    WordlistData wd("/Users/senokay/Works/git/golfhorse/wordlist.asc/wordlist.asc");
    string mode = argc > 1 ? argv[1] : "loo";
    int P = argc > 2 ? stoi(argv[2]) : 5;

    if (mode == "loo") {
        Config base;
        for (int i = 0; i < 72; i++) base.ctx_ids.push_back(i);
        for (int i = 0; i < 23; i++) base.sel_ids.push_back(i);
        base.lr_floor = 1.0f / 20000.0f;
        base.lr_step = 82.0f;
        base.lr_base = 2000.0f;
        base.w_init = -0.0012f;

        auto t0 = chrono::steady_clock::now();
        double base_v = eval_batch(wd, {base}, 1)[0];
        printf("FULL (72 ctx, 23 sel): ideal144 = %.2f\n", base_v);
        fflush(stdout);

        // LOO for all 72 contexts + all 23 selectors
        vector<Config> jobs;
        vector<string> labels;
        for (int i = 0; i < 72; i++) {
            Config c = base;
            c.ctx_ids.erase(c.ctx_ids.begin() + i);
            jobs.push_back(c);
            labels.push_back(string("CTX ") + to_string(i) + " " + CTX_NAMES[i]);
        }
        for (int i = 0; i < 23; i++) {
            Config c = base;
            c.sel_ids.erase(c.sel_ids.begin() + i);
            jobs.push_back(c);
            labels.push_back(string("SEL ") + to_string(i) + " " + SEL_NAMES[i]);
        }

        auto vals = eval_batch(wd, jobs, P);
        double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
        printf("LOO done in %.1f s (base=%.2f)\n", sec, base_v);

        vector<pair<double, string>> ctx_imp, sel_imp;
        for (int i = 0; i < 72; i++) ctx_imp.push_back({vals[i] - base_v, labels[i]});
        for (int i = 0; i < 23; i++) sel_imp.push_back({vals[72 + i] - base_v, labels[72 + i]});
        sort(ctx_imp.begin(), ctx_imp.end());
        sort(sel_imp.begin(), sel_imp.end());

        printf("\n=== CONTEXTS (removing causes delta; negative = removing HELPS!) ===\n");
        for (auto& pr : ctx_imp) printf("  %+7.2f  %s\n", pr.first, pr.second.c_str());

        printf("\n=== SELECTORS (removing causes delta; negative = removing HELPS!) ===\n");
        for (auto& pr : sel_imp) printf("  %+7.2f  %s\n", pr.first, pr.second.c_str());
        fflush(stdout);
    } else if (mode == "eval_set") {
        // Usage: prune eval_set <P> <ctx_csv> <sel_csv> [b0] [b] [lr_floor_inv] [lr_step] [lr_base] [w_init] [apm_mode]
        Config c;
        c.ctx_ids = parse_ints(argv[3]);
        c.sel_ids = parse_ints(argv[4]);
        if (argc > 5) c.b0 = argv[5];
        if (argc > 6) c.b = argv[6];
        if (argc > 7) c.lr_floor = 1.0f / stof(argv[7]);
        if (argc > 8) c.lr_step = stof(argv[8]);
        if (argc > 9) c.lr_base = stof(argv[9]);
        if (argc > 10) c.w_init = stof(argv[10]);
        if (argc > 11) c.apm_mode = stoi(argv[11]);
        auto t0 = chrono::steady_clock::now();
        double v = eval_batch(wd, {c}, 1)[0];
        double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
        printf("ideal144=%.2f sec=%.2f nctx=%zu nsel=%zu\n", v, sec, c.ctx_ids.size(), c.sel_ids.size());
    } else if (mode == "opt_b0") {
        // Local search on b0 (insert-move search)
        Config base;
        base.ctx_ids = parse_ints(argv[3]);
        base.sel_ids = parse_ints(argv[4]);
        base.b0 = argv[5];
        base.b = argv[6];
        base.lr_floor = 1.0f / stof(argv[7]);
        base.lr_step = stof(argv[8]);
        base.lr_base = stof(argv[9]);
        base.w_init = stof(argv[10]);
        if (argc > 11) base.apm_mode = stoi(argv[11]);

        double best_v = eval_batch(wd, {base}, 1)[0];
        printf("opt_b0 start: %s -> %.2f\n", base.b0.c_str(), best_v);
        fflush(stdout);

        for (int round = 0; round < 3; round++) {
            bool improved = false;
            // Try adjacent swaps and distance-2/3/5/8 swaps & moves for each letter
            for (int i = 0; i < 26; i++) {
                vector<Config> cands;
                vector<string> b0s;
                for (int j = 0; j < 26; j++) {
                    if (j == i || j == i + 1) continue;
                    // Move char at i to position j
                    string s = base.b0;
                    char ch = s[i];
                    s.erase(s.begin() + i);
                    s.insert(s.begin() + (j > i ? j - 1 : j), ch);
                    if (s == base.b0) continue;
                    Config c = base;
                    c.b0 = s;
                    cands.push_back(c);
                    b0s.push_back(s);
                }
                auto vals = eval_batch(wd, cands, P);
                int bi = -1; double bv = best_v;
                for (size_t k = 0; k < vals.size(); k++) {
                    if (vals[k] < bv - 0.5) { bv = vals[k]; bi = (int)k; }
                }
                if (bi >= 0) {
                    printf("  r%d move '%c' (%d): %s -> %.2f (%+.2f)\n", round, base.b0[i], i, b0s[bi].c_str(), bv, bv - best_v);
                    fflush(stdout);
                    base.b0 = b0s[bi];
                    best_v = bv;
                    improved = true;
                }
            }
            if (!improved) break;
        }
        printf("opt_b0 final: %s -> %.2f\n", base.b0.c_str(), best_v);
    } else if (mode == "opt_b") {
        // Local search on child alphabet order b (swaps + short moves)
        Config base;
        base.ctx_ids = parse_ints(argv[3]);
        base.sel_ids = parse_ints(argv[4]);
        base.b0 = argv[5];
        base.b = argv[6];
        base.lr_floor = 1.0f / stof(argv[7]);
        base.lr_step = stof(argv[8]);
        base.lr_base = stof(argv[9]);
        base.w_init = stof(argv[10]);
        if (argc > 11) base.apm_mode = stoi(argv[11]);

        double best_v = eval_batch(wd, {base}, 1)[0];
        printf("opt_b start: %s -> %.2f\n", base.b.c_str(), best_v);
        fflush(stdout);

        for (int round = 0; round < 3; round++) {
            // Try all adjacent & distance-2 swaps in one parallel batch!
            vector<Config> cands;
            vector<string> bs;
            for (int d = 1; d <= 3; d++) {
                for (int i = 0; i + d < 26; i++) {
                    string s = base.b;
                    swap(s[i], s[i + d]);
                    Config c = base; c.b = s;
                    cands.push_back(c); bs.push_back(s);
                }
            }
            auto vals = eval_batch(wd, cands, P);
            int bi = -1; double bv = best_v;
            for (size_t k = 0; k < vals.size(); k++) {
                if (vals[k] < bv - 0.5) { bv = vals[k]; bi = (int)k; }
            }
            if (bi >= 0) {
                printf("  r%d swap: %s -> %.2f (%+.2f)\n", round, bs[bi].c_str(), bv, bv - best_v);
                fflush(stdout);
                base.b = bs[bi]; best_v = bv;
            } else break;
        }
        printf("opt_b final: %s -> %.2f\n", base.b.c_str(), best_v);
    } else if (mode == "tune") {
        // Coordinate descent on hyperparameters
        Config base;
        base.ctx_ids = parse_ints(argv[3]);
        base.sel_ids = parse_ints(argv[4]);
        base.b0 = argv[5];
        base.b = argv[6];
        base.lr_floor = 1.0f / stof(argv[7]);
        base.lr_step = stof(argv[8]);
        base.lr_base = stof(argv[9]);
        base.w_init = stof(argv[10]);
        if (argc > 11) base.apm_mode = stoi(argv[11]);

        double best_v = eval_batch(wd, {base}, 1)[0];
        printf("tune start: %.2f\n", best_v); fflush(stdout);

        auto try_param = [&](const string& pname, vector<Config> cands, vector<string> vals_s) {
            auto vs = eval_batch(wd, cands, P);
            int bi = -1; double bv = best_v;
            for (size_t i = 0; i < vs.size(); i++) {
                printf("  %s=%s -> %.2f (%+.2f)\n", pname.c_str(), vals_s[i].c_str(), vs[i], vs[i] - best_v);
                if (vs[i] < bv - 0.2) { bv = vs[i]; bi = (int)i; }
            }
            fflush(stdout);
            if (bi >= 0) {
                base = cands[bi];
                best_v = bv;
                printf("  ACCEPT %s=%s -> %.2f\n", pname.c_str(), vals_s[bi].c_str(), best_v);
                fflush(stdout);
                return true;
            }
            return false;
        };

        for (int pass = 0; pass < 2; pass++) {
            bool any = false;
            // lr_floor
            { vector<Config> cs; vector<string> ss;
              for (float inv : {8000.f, 10000.f, 12000.f, 14000.f, 16000.f, 20000.f, 25000.f}) {
                  Config c = base; c.lr_floor = 1.0f / inv; cs.push_back(c); ss.push_back(to_string((int)inv));
              } any |= try_param("lr_floor_inv", cs, ss); }
            // lr_step
            { vector<Config> cs; vector<string> ss;
              for (float v : {35.f, 45.f, 55.f, 65.f, 80.f, 100.f}) {
                  Config c = base; c.lr_step = v; cs.push_back(c); ss.push_back(to_string((int)v));
              } any |= try_param("lr_step", cs, ss); }
            // lr_base
            { vector<Config> cs; vector<string> ss;
              for (float v : {800.f, 1100.f, 1400.f, 1800.f, 2200.f, 2800.f}) {
                  Config c = base; c.lr_base = v; cs.push_back(c); ss.push_back(to_string((int)v));
              } any |= try_param("lr_base", cs, ss); }
            // w_init
            { vector<Config> cs; vector<string> ss;
              for (float v : {-0.0008f, -0.0012f, -0.0016f, -0.0020f, -0.0025f, -0.0030f}) {
                  Config c = base; c.w_init = v; cs.push_back(c); ss.push_back(to_string(v));
              } any |= try_param("w_init", cs, ss); }
            // hist_scale
            { vector<Config> cs; vector<string> ss;
              for (float v : {0.35f, 0.45f, 0.50f, 0.55f, 0.65f}) {
                  Config c = base; c.hist_scale = v; cs.push_back(c); ss.push_back(to_string(v));
              } any |= try_param("hist_scale", cs, ss); }
            // cnt_off
            { vector<Config> cs; vector<string> ss;
              for (float v : {0.10f, 0.13f, 0.15f, 0.18f, 0.22f}) {
                  Config c = base; c.cnt_off = v; cs.push_back(c); ss.push_back(to_string(v));
              } any |= try_param("cnt_off", cs, ss); }
            // bias_val
            { vector<Config> cs; vector<string> ss;
              for (float v : {-3.f, -4.f, -5.f, -6.f, -7.f}) {
                  Config c = base; c.bias_val = v; cs.push_back(c); ss.push_back(to_string(v));
              } any |= try_param("bias_val", cs, ss); }
            if (!any) break;
        }
        printf("tune final: %.2f | lr_floor=1/%.0f lr_step=%.0f lr_base=%.0f w_init=%.4f hs=%.2f off=%.2f bias=%.1f\n",
               best_v, 1.0f/base.lr_floor, base.lr_step, base.lr_base, base.w_init, base.hist_scale, base.cnt_off, base.bias_val);
    }
    return 0;
}
