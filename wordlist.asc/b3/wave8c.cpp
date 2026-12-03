// Stage 1: Combine Wave 7 winners, test replacements & pruning, then run LOO + b0/b/tune
// Compile: /opt/homebrew/opt/llvm/bin/clang++ -O3 -mcpu=native -std=c++20 -pthread opt1.cpp -o opt1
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
    string b = "seiarlntoudygmcpbhfvwkzxjq";
    string b0 = "stacflghwvebkmyrpdinoujqzx";
    float w_init = -0.0014f;
    float lr_floor = 1.0f / 18000.0f;
    float lr_step = 70.0f;
    float lr_base = 1800.0f;
    float hist_scale = 0.5f;
    float cnt_off = 0.18f;
    float bias_val = -5.0f;
    int vc_mode = 0;
    int mask_mode = 3; // incE 63/127/63/63
    int suf_max_len = 9;
    int o_cap = 255;
    int hist_key_g = 0; // 0=g0, 1=full g
    int hist_mask = 255;
    float hist_off = -1.0f; // <0 means same as cnt_off
    int seen_mode = 0; // 0=14(7h+7p), 1=prim7, 2=prim9, 3=cnt2_5
    float lr_pow = 1.0f;
    int sibor_replaces_e = 0;
    vector<int> ctx_ids;
    vector<int> sel_ids;
};

static string ctx_name(int id) {
    static unordered_map<int, string> M = {
        {0,"s-1"},{1,"s-2"},{2,"s-3"},{3,"s-4"},{4,"s-5"},{5,"s-6"},{6,"s-7"},
        {7,"p^l"},{8,"sw0m1^l"},{9,"sw1^l"},{10,"hs1^l"},{12,"w0h^l"},{14,"ths4^l"},{15,"t2s1^l"},
        {16,"vc10^l"},{17,"fam^l"},{18,"pk^l"},{19,"s3k^l"},{20,"s1k^l"},{21,"fam2^l"},
        {22,"p"},{23,"s2h"},{24,"z3h3s2"},{25,"s5l"},{26,"z2h12p"},{27,"ph"},{28,"z3h21"},{29,"ws1"},
        {30,"lcp1_t3s2"},{31,"lcp1_tlsl"},{32,"lcp1_dt3sl"},{34,"lcp1_sltc"},{35,"lcp1_tm13s2"},
        {39,"parM_s2"},{40,"myM_s2"},{41,"myM_l"},{42,"ancM_ds1"},{43,"parM_p"},{44,"gpM_s2"},{45,"psibM_s2"},
        {46,"ph8"},{47,"ph5s1"},
        {52,"M1_mbpref"},{54,"M3_mbrem"},{56,"S0_smbor"},{57,"S1_smbrem"},{62,"V3_psm"},
        {64,"lcp2_tlsl"},{68,"lcp3_tlsl"},{69,"lcp3_dt3sl"},{70,"lcp12_jt"},
        {72,"M1b_pref_rem"},{73,"M1c_pref_s1"},{75,"S1c_smb_rem_s1"},{76,"V3b_psm_rem"},
        {81,"M1d_pref_ml_rem"},{84,"M1e_pref_m5"}
    };
    return M.count(id) ? M[id] : ("c" + to_string(id));
}
static string sel_name(int id) {
    static unordered_map<int, string> M = {
        {0,"U0_g"},{1,"U1_g0h"},{2,"U2_g0p"},{3,"U3_gs2"},{4,"U4_gp3l"},{5,"U5_gs3"},{6,"U6_g0s2l"},
        {8,"U8_gds1"},{9,"U9_gz3h"},{10,"U10_gs4"},{11,"U11_gt2s1"},{12,"U12_g0s5"},{13,"U13_gp3"},{14,"U14_seen"},
        {15,"S15_M"},{16,"S16_S"},{18,"S18_D1f"},{19,"S19_myM"},{20,"S20_ancM"},{22,"S22_phon3"},
        {24,"S24_gphon2"},{26,"S26_parM"},{28,"S28_mpref"},{32,"S32_gmyM"},{36,"S36_MR"},{37,"S37_SR"}
    };
    return M.count(id) ? M[id] : ("s" + to_string(id));
}

struct WorkerMem {
    vector<Node> nodes;
    vector<float> n_arr;
    vector<uint8_t> o_arr;
    vector<uint8_t> c_arr;
    vector<uint8_t> H_arr;
    WorkerMem(const WordlistData& wd) : nodes(wd.base_nodes) {
        uint32_t M = 1u << 28;
        n_arr.resize(M); o_arr.resize(M); c_arr.resize(M); H_arr.resize(M);
    }

    double eval(const Config& cfg) {
        int rank[128], rank0[128];
        for (int i = 0; i < 26; i++) { rank[(int)cfg.b[i]] = i; rank0[(int)cfg.b0[i]] = i; }
        sort(nodes[0].ch.begin(), nodes[0].ch.end(), [&](auto& a, auto& bb) { return rank0[(int)a.first] < rank0[(int)bb.first]; });
        for (size_t i = 1; i < nodes.size(); i++)
            if (nodes[i].ch.size() > 1)
                sort(nodes[i].ch.begin(), nodes[i].ch.end(), [&](auto& a, auto& bb) { return rank[(int)a.first] < rank[(int)bb.first]; });

        uint32_t M = 1u << 28;
        fill(n_arr.begin(), n_arr.end(), 0.5f);
        memset(o_arr.data(), 0, M);
        memset(c_arr.data(), 0, M);
        memset(H_arr.data(), 0, M);

        unordered_map<string, uint32_t> nm_map, sm_map, sor_map;
        nm_map.reserve(300000); sm_map.reserve(900000); sor_map.reserve(900000);

        int n_ctx = (int)cfg.ctx_ids.size();
        int q_len = n_ctx * 2 + 1;
        int stride = q_len + 1;
        int n_sel = (int)cfg.sel_ids.size();

        vector<int> static_pos, dyn_pos;
        for (int i = 0; i < n_ctx; i++) {
            int id = cfg.ctx_ids[i];
            if ((id >= 51 && id <= 62) || (id >= 72 && id <= 99)) dyn_pos.push_back(i);
            else static_pos.push_back(i);
        }

        bool need_sor = false, need_lcp2 = false, need_lcp3 = false;
        for (int id : cfg.ctx_ids) {
            if (id == 56) need_sor = true;
            if (id == 64 || id == 70) need_lcp2 = true;
            if (id == 68 || id == 69) need_lcp3 = true;
        }
        for (int id : cfg.sel_ids) if (id == 16) need_sor = true;

        unordered_map<uint64_t, uint32_t> w_idx_map;
        vector<float> w_pool;
        w_idx_map.reserve(1500000);
        w_pool.reserve((size_t)1400000 * stride);

        auto key64 = [](const char* s, int len, int sel_idx) -> uint64_t {
            uint32_t h1 = fnv_hash(s, len, (uint32_t)(sel_idx * 2654435761u + 1));
            uint32_t h2 = fnv_hash(s, len, (uint32_t)(sel_idx * 2246822519u + 0x9e3779b9u));
            return ((uint64_t)h1 << 32) | h2;
        };

        auto getMatchBit = [](uint32_t mask, char g0, int l, int cIdx) -> int {
            if (g0 == 'E') return (mask >> 26) & 1;
            if (g0 == 'M') return ((mask & ((1u << 26) - 1)) >> (l + 1)) ? 1 : 0;
            return (mask >> cIdx) & 1;
        };
        auto getRemCnt = [](uint32_t mask, int l) -> int {
            return popcnt32((mask & ((1u << 26) - 1)) >> (l + 1));
        };

        vector<string> out_words; out_words.reserve(110000);
        string t_prev = "";
        double total_bits = 0.0;
        vector<uint32_t> x_slots(n_ctx * 2);
        vector<float> q_vals(q_len);
        vector<float*> ws_ptrs(n_sel);

        auto eval_v = [&](const string& g, const vector<uint32_t>& C_hashes,
                          const vector<string>& sel_strs, bool true_bit, const string& u1_str) {
            int qi = 0;
            string g0_str(1, g[0]);
            for (int k = 0; k < n_ctx; k++) {
                uint32_t hh = fnv_hash(g, C_hashes[k]);
                uint32_t r = hh >> 4;
                uint8_t tag = (uint8_t)(hh & 15);
                if (c_arr[r] != tag) { c_arr[r] = tag; n_arr[r] = 0.5f; o_arr[r] = 0; H_arr[r] = 0; }
                uint32_t j2 = fnv_hash(cfg.hist_key_g ? g : g0_str, (uint32_t)(k + (H_arr[r] & cfg.hist_mask) * 99)) >> 4;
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
                    if (cfg.seen_mode == 0) {
                        int lim = min(14, n_ctx * 2);
                        for (int j = 0; j < lim; j++) { if (j) tmp.push_back(','); tmp += (o_arr[x_slots[j]] == 0 ? "true" : "false"); }
                    } else if (cfg.seen_mode == 1) {
                        uint32_t msk = 0;
                        for (int j = 0; j < 7; j++) msk = (msk << 1) | (o_arr[x_slots[j * 2 + 1]] == 0 ? 1 : 0);
                        tmp += "_" + to_string(msk);
                    } else if (cfg.seen_mode == 2) {
                        uint32_t msk = 0;
                        for (int j = 0; j < 9; j++) msk = (msk << 1) | (o_arr[x_slots[j * 2 + 1]] == 0 ? 1 : 0);
                        tmp += "_" + to_string(msk);
                    } else if (cfg.seen_mode == 3) {
                        uint32_t msk = 0;
                        for (int j = 0; j < 5; j++) {
                            int oc = o_arr[x_slots[j * 2 + 1]];
                            int b3 = (oc > 0) + (oc > 3);
                            msk = msk * 3 + b3;
                        }
                        tmp += "_" + to_string(msk);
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
                } else wv = &w_pool[it->second];
                ws_ptrs[si] = wv;
                for (int j = 0; j < q_len; j++) logit += wv[j] * q_vals[j];
            }

            float p = 0.99999f / (1.0f + expf(-logit));
            double pb = true_bit ? (double)p : (double)(1.0f - p);
            total_bits -= log2(pb);
            float bf = true_bit ? 1.0f : 0.0f;

            for (int si = 0; si < n_sel; si++) {
                float* wv = ws_ptrs[si];
                float cnt = wv[q_len];
                float denom;
                if (cfg.lr_pow == 1.0f) {
                    cnt = (cnt != 0.0f) ? (cnt + cfg.lr_step) : cfg.lr_base;
                    wv[q_len] = cnt;
                    denom = cnt;
                } else {
                    cnt += 1.0f;
                    wv[q_len] = cnt;
                    denom = cfg.lr_base + cfg.lr_step * powf(cnt - 1.0f, cfg.lr_pow);
                }
                float e = (bf - p) * (cfg.lr_floor + 1.0f / denom);
                for (int j = 0; j < q_len; j++) wv[j] += e * q_vals[j];
            }

            int b_int = true_bit ? 1 : 0;
            for (int i = 0; i < n_ctx * 2; i++) {
                uint32_t j = x_slots[i];
                H_arr[j] = (uint8_t)((H_arr[j] * 2 + 1 + b_int) & 255);
                if (o_arr[j] < cfg.o_cap) o_arr[j]++;
                float off = (cfg.hist_off >= 0.0f && (i % 2 == 0)) ? cfg.hist_off : cfg.cnt_off;
                n_arr[j] += (bf - n_arr[j]) / ((float)o_arr[j] + off);
            }
        };

        function<uint32_t(int, const string&, vector<int>, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)> dfs =
        [&](int nid, const string& s, vector<int> w_anc, uint32_t parentMask, uint32_t ancMask, uint32_t gpMask, uint32_t prevSibMask, uint32_t uncleMask, uint32_t sibOrMask) -> uint32_t {
            int h = (int)s.size();
            int l = -1, k = 0, r_idx = -1;
            bool has_u = false;
            vector<uint32_t> C_hashes(n_ctx, 0);
            uint32_t myMask = 0;

            int matchMask = -1, matchLen = 0;
            int matchMask2 = -1, matchLen2 = 0;
            int sMatchMask = -1, sMatchOr = -1, sMatchLen = 0;
            string matchPref, matchPref2;
            for (int kk = 1; kk <= h - 2; kk++) {
                auto it = nm_map.find(s.substr(kk));
                if (it != nm_map.end()) {
                    if (matchMask < 0) {
                        matchMask = (int)it->second; matchLen = h - kk; matchPref = s.substr(0, kk);
                    } else {
                        matchMask2 = (int)it->second; matchLen2 = h - kk; matchPref2 = s.substr(0, kk);
                        break;
                    }
                }
            }
            int waMask = -1;
            if (w_anc[0] > 0 && h - w_anc[0] >= 2) {
                auto it = nm_map.find(s.substr(w_anc[0]));
                if (it != nm_map.end()) waMask = (int)it->second;
            }
            for (int L = h - 1; L >= 3; L--) {
                string sub = s.substr(h - L);
                auto it = sm_map.find(sub);
                if (it != sm_map.end()) {
                    sMatchMask = (int)it->second;
                    sMatchOr = need_sor ? (int)sor_map[sub] : 0;
                    sMatchLen = L;
                    break;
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
                string tl1 = js_slice(t_prev, lcp1), sl1 = js_slice(s, lcp1);
                const string& t2 = (need_lcp2 && out_words.size() >= 2) ? out_words[out_words.size() - 2] : t_prev;
                const string& t3 = (need_lcp3 && out_words.size() >= 3) ? out_words[out_words.size() - 3] : t_prev;
                string tl2 = need_lcp2 ? js_slice(t2, lcp2) : "", sl2 = need_lcp2 ? js_slice(s, lcp2) : "";
                string tl3 = need_lcp3 ? js_slice(t3, lcp3) : "", sl3 = need_lcp3 ? js_slice(s, lcp3) : "";
                string s1 = js_slice(s, -1), s2 = js_slice(s, -2), s3 = js_slice(s, -3);
                string ph8 = toPhon(js_slice(s, -8));

                auto fam_str = [&](int len_lim) -> string {
                    int on = (int)out_words.size(); int s3_start = max(0, on - 3); int s3_len = on - s3_start;
                    int off = (r_idx < 0) ? 9 : ((r_idx - on) ? (r_idx - on) : 9);
                    int sub_start = off < 0 ? max(0, s3_len + off) : min(s3_len, off);
                    string res;
                    for (int idx = sub_start; idx < s3_len; idx++) {
                        if (idx > sub_start) res.push_back(',');
                        const string& ow = out_words[s3_start + idx];
                        res += len_lim < 0 ? js_slice(ow, h) : js_slice(ow, h, h + len_lim);
                    }
                    return res;
                };
                auto z_slice_map = [&](int nlast, int a, int b_end) -> string {
                    int on = (int)out_words.size(); int st = max(0, on - nlast);
                    string res;
                    for (int idx = st; idx < on; idx++) { if (idx > st) res.push_back(','); res += js_slice(out_words[idx], a, b_end); }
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
                        case 12: str = to_string(w0) + "," + h_str + "^" + l_str; break;
                        case 14: str = js_char(t_prev, h) + js_slice(s, -4) + "^" + l_str; break;
                        case 15: str = js_slice(t_prev, -2) + s1 + "^" + l_str; break;
                        case 16: {
                            string sub = js_slice(s, -10);
                            if (cfg.vc_mode == 1) str = toPhon(sub) + "^" + l_str;
                            else { for (char& ch : sub) ch = (ch=='a'||ch=='e'||ch=='i'||ch=='o'||ch=='u') ? '0' : '1'; str = sub + "^" + l_str; }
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
                        case 29: { string ws; for (size_t wi = 0; wi < w_anc.size(); wi++) { if (wi) ws.push_back(','); ws += to_string(w_anc[wi]); } str = ws + s1; break; }
                        case 30: str = to_string(lcp1) + "^" + js_slice(tl1, 0, 3) + s2; break;
                        case 31: str = tl1 + "^" + sl1; break;
                        case 32: str = to_string(h - lcp1) + "^" + js_slice(tl1, 0, 3) + "^" + sl1; break;
                        case 34: str = sl1 + "^" + js_char(t_prev, lcp1); break;
                        case 35: str = js_slice(t_prev, lcp1 - 1, lcp1 + 3) + "^" + s2; break;
                        case 39: str = to_string(parentMask) + "^" + s2; break;
                        case 40: str = to_string(myMask) + "^" + s2; break;
                        case 41: str = to_string(myMask) + "^" + l_str; break;
                        case 42: str = to_string(ancMask) + "^" + to_string(h - w0) + s1; break;
                        case 43: str = to_string(parentMask) + "^" + p_str; break;
                        case 44: str = to_string(gpMask) + "^" + s2; break;
                        case 45: str = to_string(prevSibMask) + "^" + s2; break;
                        case 46: str = ph8; break;
                        case 47: str = js_slice(ph8, -5) + s1; break;
                        case 64: str = tl2 + "^" + sl2; break;
                        case 68: str = tl3 + "^" + sl3; break;
                        case 69: str = to_string(h - lcp3) + "^" + js_slice(tl3, 0, 3) + "^" + sl3; break;
                        case 70: str = js_slice(tl1, 0, 2) + "," + js_slice(tl2, 0, 2) + "^" + sl1; break;
                    }
                    C_hashes[pos] = fnv_hash(to_string(id) + "_" + str);
                }
            };

            vector<string> sel_strs(n_sel);
            auto callV = [&](const string& g, bool true_bit, int cIdx = -1) {
                compute_static();
                int w0 = w_anc[0];
                string p_str = js_slice(s, w0);
                string s1 = js_slice(s, -1), s2 = js_slice(s, -2), s3 = js_slice(s, -3);
                char g0 = g[0];
                string g0s(1, g0);

                int mb = matchMask >= 0 ? getMatchBit(matchMask, g0, l, cIdx) : 2;
                int mb2 = matchMask2 >= 0 ? getMatchBit(matchMask2, g0, l, cIdx) : 2;
                int wamb = waMask >= 0 ? getMatchBit(waMask, g0, l, cIdx) : 2;
                int smb = sMatchMask >= 0 ? getMatchBit(sMatchMask, g0, l, cIdx) : 2;
                int somb = (need_sor && sMatchMask >= 0) ? getMatchBit(sMatchOr, g0, l, cIdx) : 2;
                int psm = prevSibMask ? getMatchBit(prevSibMask, g0, l, cIdx) : 2;
                int unc = uncleMask ? getMatchBit(uncleMask, g0, l, cIdx) : 2;
                int sor = sibOrMask ? getMatchBit(sibOrMask, g0, l, cIdx) : 2;
                int mrem = matchMask >= 0 ? min(getRemCnt(matchMask, l), 4) : 0;
                int mrem2 = matchMask2 >= 0 ? min(getRemCnt(matchMask2, l), 4) : 0;
                int warem = waMask >= 0 ? min(getRemCnt(waMask, l), 4) : 0;
                int srem = sMatchMask >= 0 ? min(getRemCnt(sMatchMask, l), 4) : 0;
                int prem = prevSibMask ? min(getRemCnt(prevSibMask, l), 4) : 5;
                int urem = uncleMask ? min(getRemCnt(uncleMask, l), 4) : 5;
                int orem = sibOrMask ? min(getRemCnt(sibOrMask, l), 4) : 5;

                for (int pos : dyn_pos) {
                    int id = cfg.ctx_ids[pos];
                    string str;
                    switch (id) {
                        case 52: str = matchMask >= 0 ? ("M1" + to_string(mb) + "_" + matchPref + "_" + to_string(min(matchLen, 6))) : "M1N"; break;
                        case 54: str = matchMask >= 0 ? ("M3" + to_string(mb) + "_" + to_string(min(matchLen, 9)) + "_" + to_string(mrem)) : "M3N"; break;
                        case 56: str = sMatchMask >= 0 ? ("S0" + to_string(smb) + "_" + to_string(somb) + "_" + to_string(min(sMatchLen, 10))) : "S0N"; break;
                        case 57: str = sMatchMask >= 0 ? ("S1" + to_string(smb) + "_" + to_string(min(sMatchLen, 10)) + "_" + to_string(srem)) : "S1N"; break;
                        case 62: str = "V3" + to_string(psm) + "_" + s2; break;
                        case 72: str = matchMask >= 0 ? ("M1b" + to_string(mb) + "_" + matchPref + "_" + to_string(mrem)) : "M1bN"; break;
                        case 73: str = matchMask >= 0 ? ("M1c" + to_string(mb) + "_" + matchPref + "_" + s1) : "M1cN"; break;
                        case 75: str = sMatchMask >= 0 ? ("S1c" + to_string(smb) + "_" + to_string(min(sMatchLen, 8)) + "_" + to_string(srem) + "_" + s1) : "S1cN"; break;
                        case 76: str = "V3b" + to_string(psm) + "_" + to_string(prevSibMask ? min(getRemCnt(prevSibMask, l), 4) : 5); break;
                        case 81: str = matchMask >= 0 ? ("N1" + to_string(mb) + "_" + matchPref + "_" + to_string(min(matchLen, 6)) + "_" + to_string(mrem)) : "N1N"; break;
                        case 84: {
                            uint32_t fm = cfg.mask_mode >= 1 && cfg.mask_mode <= 3 ? ((matchMask << 1) | ((matchMask >> 26) & 1)) : (uint32_t)matchMask;
                            uint32_t mm = (cfg.mask_mode == 2 || cfg.mask_mode == 3 || cfg.mask_mode == 4) ? 63u : 31u;
                            str = matchMask >= 0 ? ("N4" + to_string(mb) + "_" + matchPref + "_" + to_string(fm & mm)) : "N4N";
                            break;
                        }
                        case 88: str = matchMask2 >= 0 ? ("F2_" + to_string(mb2) + "_" + matchPref2 + "_" + to_string(mrem2)) : "F2N"; break;
                        case 89: str = waMask >= 0 ? ("WA_" + to_string(wamb) + "_" + to_string(min(h - w0, 8)) + "_" + to_string(warem)) : "WAN"; break;
                        case 90: str = "UNC_" + to_string(unc) + "_" + to_string(urem); break;
                        case 91: str = "UNCS2_" + to_string(uncleMask) + "_" + s2; break;
                        case 92: str = "SOR_" + to_string(sor) + "_" + to_string(orem); break;
                        case 93: str = "SORS2_" + to_string(sibOrMask) + "_" + s2; break;
                        case 94: str = "FDJ_" + to_string(mb) + "_" + to_string(smb) + "_" + to_string(mrem) + "_" + to_string(srem); break;
                        case 95: str = "SORK_" + to_string(sor) + "_" + to_string(orem) + "_" + to_string(min(k, 4)); break;
                        case 96: {
                            uint32_t dm = ((uint32_t)sMatchMask << 1) | (((uint32_t)sMatchMask >> 26) & 1);
                            str = sMatchMask >= 0 ? ("DM6_" + to_string(smb) + "_" + to_string(min(sMatchLen, 9)) + "_" + to_string(dm & 63)) : "DM6N";
                            break;
                        }
                        case 97: {
                            uint32_t em = (prevSibMask << 1) | ((prevSibMask >> 26) & 1);
                            str = "EM6_" + to_string(psm) + "_" + to_string(em & 63);
                            break;
                        }
                        case 98: {
                            uint32_t sm = (sibOrMask << 1) | ((sibOrMask >> 26) & 1);
                            str = "SM6_" + to_string(sor) + "_" + to_string(sm & 63);
                            break;
                        }
                    }
                    C_hashes[pos] = fnv_hash(str);
                }

                string u1 = g0s + to_string(min(h, 9));
                string u2 = g0s + to_string(min((int)p_str.size(), 6));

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
                        case 8: sel_strs[si] = g + to_string(min(h - w0, 2)) + s1; break;
                        case 9: {
                            int on = (int)out_words.size(); int st = max(0, on - 3);
                            string res = g;
                            for (int idx = st; idx < on; idx++) { if (idx > st) res.push_back(','); if (h < (int)out_words[idx].size()) res.push_back(out_words[idx][h]); }
                            sel_strs[si] = res; break;
                        }
                        case 10: sel_strs[si] = g + js_slice(s, -4); break;
                        case 11: sel_strs[si] = g + js_slice(t_prev, h, h + 2) + s1; break;
                        case 12: sel_strs[si] = g0s + js_slice(s, -5); break;
                        case 13: sel_strs[si] = g + js_slice(p_str, -3); break;
                        case 14: sel_strs[si] = u1; break;
                        case 15: sel_strs[si] = matchMask >= 0 ? (g0s + "M" + to_string(mb) + to_string(min(matchLen, 7))) : (g0s + "MN"); break;
                        case 16: sel_strs[si] = sMatchMask >= 0 ? (g0s + "S" + to_string(smb) + to_string(somb) + to_string(min(sMatchLen, 8))) : (g0s + "SN"); break;
                        case 18: sel_strs[si] = g + "D" + to_string(min(h - lcp1, 4)) + js_slice(s, lcp1, lcp1 + 2); break;
                        case 19: {
                            uint32_t nm = (cfg.mask_mode >= 1 && cfg.mask_mode <= 3) ? ((myMask << 1) | ((myMask >> 26) & 1)) : myMask;
                            uint32_t mm = (cfg.mask_mode == 3 || cfg.mask_mode == 4 || cfg.mask_mode == 5) ? 127u : 63u;
                            sel_strs[si] = g0s + "K" + to_string(nm & mm) + to_string(min(k, 4)); break;
                        }
                        case 20: sel_strs[si] = g0s + "Q" + to_string(ancMask & 31) + to_string(min((int)p_str.size(), 4)); break;
                        case 22: sel_strs[si] = g0s + "P" + toPhon(s3); break;
                        case 24: sel_strs[si] = g + "F" + toPhon(s2); break;
                        case 26: {
                            uint32_t pm = (cfg.mask_mode >= 1 && cfg.mask_mode <= 3) ? ((parentMask << 1) | ((parentMask >> 26) & 1)) : parentMask;
                            uint32_t mm = (cfg.mask_mode >= 2) ? 63u : 31u;
                            sel_strs[si] = g0s + "R" + to_string(pm & mm) + to_string(min(h, 6)); break;
                        }
                        case 28: sel_strs[si] = matchMask >= 0 ? (g0s + "X" + to_string(mb) + js_slice(matchPref, 0, 2)) : (g0s + "XN"); break;
                        case 32: {
                            uint32_t nm = (cfg.mask_mode >= 1 && cfg.mask_mode <= 3) ? ((myMask << 1) | ((myMask >> 26) & 1)) : myMask;
                            uint32_t mm = (cfg.mask_mode == 2 || cfg.mask_mode == 3 || cfg.mask_mode == 4) ? 63u : 31u;
                            sel_strs[si] = g + "K" + to_string(nm & mm); break;
                        }
                        case 36: sel_strs[si] = matchMask >= 0 ? (g0s + "MR" + to_string(mb) + to_string(mrem) + to_string(min(matchLen, 5))) : (g0s + "MRN"); break;
                        case 37: sel_strs[si] = sMatchMask >= 0 ? (g0s + "SR" + to_string(smb) + to_string(srem) + to_string(min(sMatchLen, 5))) : (g0s + "SRN"); break;
                        case 40: sel_strs[si] = g0s + "FD" + to_string(mb) + to_string(smb) + to_string(mrem) + to_string(srem); break;
                        case 41: sel_strs[si] = g0s + "EP" + to_string(psm) + to_string(prem) + to_string(min(h, 6)); break;
                        case 42: sel_strs[si] = g + "D2" + to_string(min(h - lcp2, 4)) + js_slice(s, lcp2, lcp2 + 2); break;
                        case 43: sel_strs[si] = g0s + "F2" + to_string(mb) + to_string(mb2) + to_string(mrem) + to_string(mrem2); break;
                        case 44: sel_strs[si] = g0s + "WA" + to_string(wamb) + to_string(warem) + to_string(min(h - w0, 5)); break;
                        case 45: sel_strs[si] = g0s + "KL" + to_string(min(k, 5)) + "_" + to_string(l); break;
                        case 46: sel_strs[si] = g0s + "WL" + to_string(min(w0, 7)) + "_" + to_string(min(h - w0, 5)) + "_" + to_string(mb); break;
                        case 47: sel_strs[si] = g0s + "SO" + to_string(sor) + to_string(orem) + to_string(min(k, 4)); break;
                        case 48: {
                            uint32_t sm = (sibOrMask << 1) | ((sibOrMask >> 26) & 1);
                            sel_strs[si] = g0s + "SOM" + to_string(sm & 63) + "_" + to_string(min(k, 4)); break;
                        }
                        case 49: sel_strs[si] = g + "SOG" + to_string(sor) + to_string(orem); break;
                        case 50: sel_strs[si] = g0s + "SOH" + to_string(sor) + to_string(orem) + to_string(min(h, 6)); break;
                        case 51: {
                            uint32_t gm = (gpMask << 1) | ((gpMask >> 26) & 1);
                            sel_strs[si] = g0s + "GPM" + to_string(gm & 63) + "_" + to_string(min(h, 6)); break;
                        }
                        case 52: {
                            uint32_t em = (prevSibMask << 1) | ((prevSibMask >> 26) & 1);
                            sel_strs[si] = g0s + "EM" + to_string(em & 63) + "_" + to_string(min(k, 4)); break;
                        }
                        case 53: sel_strs[si] = g + "D3" + to_string(min(h - lcp3, 4)) + js_slice(s, lcp3, lcp3 + 2); break;
                        case 54: {
                            uint32_t fm = matchMask >= 0 ? (((uint32_t)matchMask << 1) | (((uint32_t)matchMask >> 26) & 1)) : 0;
                            sel_strs[si] = matchMask >= 0 ? (g0s + "FM" + to_string(mb) + "_" + to_string(fm & 63)) : (g0s + "FMN"); break;
                        }
                        case 55: {
                            uint32_t dm = sMatchMask >= 0 ? (((uint32_t)sMatchMask << 1) | (((uint32_t)sMatchMask >> 26) & 1)) : 0;
                            sel_strs[si] = sMatchMask >= 0 ? (g0s + "DM" + to_string(smb) + "_" + to_string(dm & 63)) : (g0s + "DMN"); break;
                        }
                        case 56: {
                            uint32_t sm = (sibOrMask << 1) | ((sibOrMask >> 26) & 1);
                            sel_strs[si] = g + "SOK" + to_string(sm & 63); break;
                        }
                        case 57: sel_strs[si] = matchMask >= 0 ? (g + "MRG" + to_string(mb) + to_string(mrem)) : (g + "MRGN"); break;
                        case 58: sel_strs[si] = sMatchMask >= 0 ? (g + "SRG" + to_string(smb) + to_string(srem)) : (g + "SRGN"); break;
                        case 59: {
                            uint32_t pm = (parentMask << 1) | ((parentMask >> 26) & 1);
                            sel_strs[si] = g + "PMG" + to_string(pm & 63); break;
                        }
                        case 60: {
                            uint32_t gm = (gpMask << 1) | ((gpMask >> 26) & 1);
                            sel_strs[si] = g + "GMG" + to_string(gm & 63); break;
                        }
                        case 61: {
                            uint32_t fm = matchMask >= 0 ? (((uint32_t)matchMask << 1) | (((uint32_t)matchMask >> 26) & 1)) : 0;
                            sel_strs[si] = matchMask >= 0 ? (g + "FMG" + to_string(fm & 63)) : (g + "FMGN"); break;
                        }
                        case 62: {
                            uint32_t dm = sMatchMask >= 0 ? (((uint32_t)sMatchMask << 1) | (((uint32_t)sMatchMask >> 26) & 1)) : 0;
                            sel_strs[si] = sMatchMask >= 0 ? (g + "DMG" + to_string(dm & 63)) : (g + "DMGN"); break;
                        }
                        case 63: sel_strs[si] = g + "KLG" + to_string(min(k, 4)) + "_" + to_string(l); break;
                        case 64: sel_strs[si] = g + "W0G" + to_string(min(w0, 7)); break;
                    }
                }
                eval_v(g, C_hashes, sel_strs, true_bit, u1);
            };

            const Node& nd = nodes[nid];
            bool e = false;
            if (!s.empty()) { callV("E", nd.is_word); e = nd.is_word; }
            if (e) { myMask |= (1u << 26); t_prev = s; w_anc.insert(w_anc.begin(), h); has_u = false; out_words.push_back(s); }
            r_idx = (int)out_words.size();

            if (s.empty()) {
                uint32_t psm = 0, sOr = 0;
                for (auto& pr : nd.ch) {
                    psm = dfs(pr.second, string(1, pr.first), w_anc, 0, 0, 0, psm, 0, sOr);
                    sOr |= psm;
                }
                return 0;
            }

            uint32_t nextAncMask = e ? myMask : ancMask;
            uint32_t childPrevMask = 0, childSibOr = 0;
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
                childPrevMask = dfs(ch_nid, s + ch_c, w_anc, myMask, nextAncMask, parentMask, cfg.sibor_replaces_e ? childSibOr : childPrevMask, prevSibMask, childSibOr);
                childSibOr |= childPrevMask;
                l = r_ch; has_u = false; k++;
            }

            if (h >= 1) {
                nm_map[s] = myMask;
                int maxL = min(h, cfg.suf_max_len);
                for (int L = maxL; L >= 3; L--) {
                    string sub = s.substr(h - L);
                    sm_map[sub] = myMask;
                    if (need_sor) sor_map[sub] |= myMask;
                }
            }
            return myMask;
        };

        dfs(0, "", {0, 0}, 0, 0, 0, 0, 0, 0);
        return total_bits / log2(144.0);
    }
};

vector<double> eval_batch(const WordlistData& wd, const vector<Config>& cfgs, int P = 5) {
    int N = (int)cfgs.size();
    vector<double> res(N, 0.0);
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

int main(int argc, char** argv) {
    WordlistData wd("/Users/senokay/Works/git/golfhorse/wordlist.asc/wordlist.asc");
    string mode = argc > 1 ? argv[1] : "check";

    Config full;
    full.ctx_ids = {
        0,1,2,3,4,5,6,
        7,8,9,10,12,14,15,16,17,18,19,20,21,
        22,23,24,25,26,27,28,29,
        30,31,32,34,35,
        39,40,41,42,43,44,45,
        46,47,
        52,54,56,57,62,
        64,68,69,70,
        72,73,75,76,
        81,84
    }; // 57 ctx
    full.sel_ids = {0,1,2,3,4,5,6,8,9,10,11,12,13,14,15,16,18,19,20,22,24,26,28,32,36,37}; // 26 sel

    if (mode == "check") {
        vector<Config> jobs;
        { auto c = full; c.name = "full57_s26_18k"; jobs.push_back(c); }
        { auto c = full; c.name = "full57_s26_21k"; c.lr_floor = 1.0f/21000; c.lr_step = 85; c.lr_base = 2100; c.w_init = -0.0012f; jobs.push_back(c); }
        { auto c = full; c.name = "full57_s26_24k"; c.lr_floor = 1.0f/24000; c.lr_step = 98; c.lr_base = 2400; c.w_init = -0.0010f; jobs.push_back(c); }
        // Test replacing S15 with S36 and S16 with S37 (drop 15, 16 -> 24 sel, NO sufOr!)
        { auto c = full; c.name = "rep_s15_s16";
          c.sel_ids.erase(remove(c.sel_ids.begin(), c.sel_ids.end(), 15), c.sel_ids.end());
          c.sel_ids.erase(remove(c.sel_ids.begin(), c.sel_ids.end(), 16), c.sel_ids.end());
          c.ctx_ids.erase(remove(c.ctx_ids.begin(), c.ctx_ids.end(), 56), c.ctx_ids.end());
          jobs.push_back(c); }
        // Test lean 46-ctx / 22-sel candidate
        { auto c = full; c.name = "lean46_s22";
          vector<int> dropC = {7,18,26,31,32,42,56,64,68,75,52};
          for (int d : dropC) c.ctx_ids.erase(remove(c.ctx_ids.begin(), c.ctx_ids.end(), d), c.ctx_ids.end());
          vector<int> dropS = {4,15,16,20};
          for (int d : dropS) c.sel_ids.erase(remove(c.sel_ids.begin(), c.sel_ids.end(), d), c.sel_ids.end());
          c.lr_floor = 1.0f/15000; c.lr_step = 58; c.lr_base = 1500; c.w_init = -0.0016f;
          jobs.push_back(c); }

        auto t0 = chrono::steady_clock::now();
        auto vals = eval_batch(wd, jobs, 5);
        printf("check done in %.1f s\n", chrono::duration<double>(chrono::steady_clock::now() - t0).count());
        for (size_t i = 0; i < jobs.size(); i++)
            printf("  %-18s ideal144=%8.2f (nctx=%zu nsel=%zu)\n", jobs[i].name.c_str(), vals[i], jobs[i].ctx_ids.size(), jobs[i].sel_ids.size());
    } else if (mode == "loo") {
        // LOO on rep_s15_s16 (56 ctx, 24 sel, no sufOr)
        full.ctx_ids.erase(remove(full.ctx_ids.begin(), full.ctx_ids.end(), 56), full.ctx_ids.end());
        full.sel_ids.erase(remove(full.sel_ids.begin(), full.sel_ids.end(), 15), full.sel_ids.end());
        full.sel_ids.erase(remove(full.sel_ids.begin(), full.sel_ids.end(), 16), full.sel_ids.end());
        full.lr_floor = 1.0f/18000; full.lr_step = 70; full.lr_base = 1800; full.w_init = -0.0014f;
        double bv = eval_batch(wd, {full}, 1)[0];
        printf("REP56_S24 = %.2f\n", bv); fflush(stdout);
        vector<Config> jobs;
        vector<string> labs;
        for (size_t i = 0; i < full.ctx_ids.size(); i++) {
            Config c = full; c.ctx_ids.erase(c.ctx_ids.begin() + i);
            jobs.push_back(c); labs.push_back("CTX " + to_string(full.ctx_ids[i]) + " " + ctx_name(full.ctx_ids[i]));
        }
        for (size_t i = 0; i < full.sel_ids.size(); i++) {
            Config c = full; c.sel_ids.erase(c.sel_ids.begin() + i);
            jobs.push_back(c); labs.push_back("SEL " + to_string(full.sel_ids[i]) + " " + sel_name(full.sel_ids[i]));
        }
        auto vals = eval_batch(wd, jobs, 5);
        vector<pair<double, string>> ci, si;
        for (size_t i = 0; i < full.ctx_ids.size(); i++) ci.push_back({vals[i] - bv, labs[i]});
        for (size_t i = 0; i < full.sel_ids.size(); i++) si.push_back({vals[full.ctx_ids.size() + i] - bv, labs[full.ctx_ids.size() + i]});
        sort(ci.begin(), ci.end()); sort(si.begin(), si.end());
        printf("\n=== CTX LOO ===\n");
        for (auto& pr : ci) printf("  %+7.2f  %s\n", pr.first, pr.second.c_str());
        printf("\n=== SEL LOO ===\n");
        for (auto& pr : si) printf("  %+7.2f  %s\n", pr.first, pr.second.c_str());
    } else if (mode == "prune_check") {
        // Base50_S23: drop ctx 52,56,68,75,54,26,42 and sel 0,15,16
        auto mk = [&](vector<int> dropC, vector<int> dropS, string nm) {
            Config c = full; c.name = nm;
            for (int d : dropC) c.ctx_ids.erase(remove(c.ctx_ids.begin(), c.ctx_ids.end(), d), c.ctx_ids.end());
            for (int d : dropS) c.sel_ids.erase(remove(c.sel_ids.begin(), c.sel_ids.end(), d), c.sel_ids.end());
            c.lr_floor = 1.0f/16000; c.lr_step = 62; c.lr_base = 1600; c.w_init = -0.0016f;
            return c;
        };
        vector<int> dC0 = {52,56,68,75,54,26,42};
        vector<int> dS0 = {0,15,16};
        vector<Config> jobs = {
            mk(dC0, dS0, "p50_s23"),
            mk({52,56,68,75,54,26,42,28}, dS0, "drop_z3h21"),
            mk({52,56,68,75,54,26,42,69}, dS0, "drop_lcp3"),
            mk(dC0, {0,15,16,20}, "drop_ancM"),
            mk({52,56,68,75,54,26,42,44}, dS0, "drop_gpM"),
            mk({52,56,68,75,54,26,42,28,69}, {0,15,16,20}, "lean48_s22_noAncLcp3"),
            mk({52,56,68,75,54,26,42,62}, dS0, "drop_V3psm"),
            mk({52,56,68,75,54,26,42,73}, dS0, "drop_M1c"),
            mk({52,56,68,75,54,26,42,81}, dS0, "drop_M1d"),
            mk(dC0, {0,15,16,28}, "drop_S28mpref")
        };
        auto t0 = chrono::steady_clock::now();
        auto vals = eval_batch(wd, jobs, 5);
        printf("prune_check (%zu jobs) done in %.1f s\n", jobs.size(), chrono::duration<double>(chrono::steady_clock::now() - t0).count());
        for (size_t i = 0; i < jobs.size(); i++)
            printf("  %-22s ideal144=%8.2f (vs p50=%+7.2f) nctx=%zu nsel=%zu\n",
                   jobs[i].name.c_str(), vals[i], vals[i] - vals[0], jobs[i].ctx_ids.size(), jobs[i].sel_ids.size());
    } else if (mode == "opt_orders") {
        // Fast smart local search on b0 and b!
        Config cur;
        auto parse = [](const string& s) { vector<int> r; stringstream ss(s); string it; while (getline(ss, it, ',')) if (!it.empty()) r.push_back(stoi(it)); return r; };
        cur.ctx_ids = parse(argv[2]);
        cur.sel_ids = parse(argv[3]);
        cur.b0 = argv[4];
        cur.b = argv[5];
        cur.lr_floor = 1.0f / stof(argv[6]);
        cur.lr_step = stof(argv[7]);
        cur.lr_base = stof(argv[8]);
        cur.w_init = stof(argv[9]);
        cur.cnt_off = 0.18f;

        double best_v = eval_batch(wd, {cur}, 1)[0];
        printf("START b0=%s b=%s -> %.2f\n", cur.b0.c_str(), cur.b.c_str(), best_v); fflush(stdout);

        // 1. Optimize b (child alphabet order): dist 1..4 swaps + disjoint combine (4 rounds)
        for (int round = 0; round < 4; round++) {
            vector<Config> cands; vector<pair<int,int>> pairs;
            for (int d : {1, 2, 3, 4}) {
                for (int i = 0; i + d < 26; i++) {
                    string s = cur.b; swap(s[i], s[i + d]);
                    Config c = cur; c.b = s; cands.push_back(c); pairs.push_back({i, i + d});
                }
            }
            auto vals = eval_batch(wd, cands, 5);
            vector<pair<double, int>> ord;
            for (size_t k = 0; k < vals.size(); k++) if (vals[k] < best_v - 0.8) ord.push_back({vals[k], (int)k});
            sort(ord.begin(), ord.end());
            if (ord.empty()) break;
            vector<Config> comb; vector<string> comb_s;
            string s_acc = cur.b; bool used[26] = {};
            int applied = 0;
            for (auto& pr : ord) {
                auto [u, v] = pairs[pr.second];
                if (used[u] || used[v]) continue;
                used[u] = used[v] = true;
                swap(s_acc[u], s_acc[v]);
                applied++;
                if (applied >= 2 && applied <= 5) {
                    Config c = cur; c.b = s_acc; comb.push_back(c); comb_s.push_back(s_acc);
                }
            }
            double bv = ord[0].first;
            string bs = cur.b; swap(bs[pairs[ord[0].second].first], bs[pairs[ord[0].second].second]);
            if (!comb.empty()) {
                auto cvals = eval_batch(wd, comb, 5);
                for (size_t k = 0; k < cvals.size(); k++) {
                    if (cvals[k] < bv) { bv = cvals[k]; bs = comb_s[k]; }
                }
            }
            printf("  b r%d: %s -> %.2f (%+.2f) [%zu improving]\n", round, bs.c_str(), bv, bv - best_v, ord.size());
            fflush(stdout);
            cur.b = bs; best_v = bv;
        }
        printf("BEST b=%s -> %.2f\n", cur.b.c_str(), best_v); fflush(stdout);

        // 2. Optimize b0: dist 1,2,3,5,8 swaps (2 rounds)
        for (int round = 0; round < 2; round++) {
            vector<Config> cands; vector<pair<int,int>> pairs;
            for (int d : {1, 2, 3, 5, 8}) {
                for (int i = 0; i + d < 26; i++) {
                    string s = cur.b0; swap(s[i], s[i + d]);
                    Config c = cur; c.b0 = s; cands.push_back(c); pairs.push_back({i, i + d});
                }
            }
            auto vals = eval_batch(wd, cands, 5);
            vector<pair<double, int>> ord;
            for (size_t k = 0; k < vals.size(); k++) if (vals[k] < best_v - 0.8) ord.push_back({vals[k], (int)k});
            sort(ord.begin(), ord.end());
            if (ord.empty()) break;
            vector<Config> comb; vector<string> comb_s;
            string s_acc = cur.b0; bool used[26] = {};
            int applied = 0;
            for (auto& pr : ord) {
                auto [u, v] = pairs[pr.second];
                if (used[u] || used[v]) continue;
                used[u] = used[v] = true;
                swap(s_acc[u], s_acc[v]);
                applied++;
                if (applied >= 2 && applied <= 5) {
                    Config c = cur; c.b0 = s_acc; comb.push_back(c); comb_s.push_back(s_acc);
                }
            }
            double bv = ord[0].first;
            string bs = cur.b0; swap(bs[pairs[ord[0].second].first], bs[pairs[ord[0].second].second]);
            if (!comb.empty()) {
                auto cvals = eval_batch(wd, comb, 5);
                for (size_t k = 0; k < cvals.size(); k++) {
                    if (cvals[k] < bv) { bv = cvals[k]; bs = comb_s[k]; }
                }
            }
            printf("  b0 r%d: %s -> %.2f (%+.2f) [%zu improving]\n", round, bs.c_str(), bv, bv - best_v, ord.size());
            fflush(stdout);
            cur.b0 = bs; best_v = bv;
        }
        printf("FINAL b0=%s b=%s -> %.2f\n", cur.b0.c_str(), cur.b.c_str(), best_v); fflush(stdout);
    } else if (mode == "tune") {
        Config cur;
        auto parse = [](const string& s) { vector<int> r; stringstream ss(s); string it; while (getline(ss, it, ',')) if (!it.empty()) r.push_back(stoi(it)); return r; };
        cur.ctx_ids = parse(argv[2]);
        cur.sel_ids = parse(argv[3]);
        cur.b0 = argv[4];
        cur.b = argv[5];
        cur.lr_floor = 1.0f / stof(argv[6]);
        cur.lr_step = stof(argv[7]);
        cur.lr_base = stof(argv[8]);
        cur.w_init = stof(argv[9]);
        double best_v = eval_batch(wd, {cur}, 1)[0];
        printf("tune start: %.2f\n", best_v); fflush(stdout);

        auto try_p = [&](const string& pn, vector<Config> cs, vector<string> ss) {
            auto vs = eval_batch(wd, cs, 5);
            int bi = -1; double bv = best_v;
            for (size_t i = 0; i < vs.size(); i++) {
                printf("  %s=%s -> %.2f (%+.2f)\n", pn.c_str(), ss[i].c_str(), vs[i], vs[i] - best_v);
                if (vs[i] < bv - 0.2) { bv = vs[i]; bi = (int)i; }
            }
            fflush(stdout);
            if (bi >= 0) { cur = cs[bi]; best_v = bv; printf("  ACCEPT %s=%s -> %.2f\n", pn.c_str(), ss[bi].c_str(), best_v); fflush(stdout); return true; }
            return false;
        };

        for (int pass = 0; pass < 1; pass++) {
            bool any = false;
            cur.cnt_off = 0.18f;
            { vector<Config> cs; vector<string> ss; for (float v : {10.f,16.f,22.f,28.f,34.f,40.f,45.f}) { auto c = cur; c.lr_step = v; cs.push_back(c); ss.push_back(to_string((int)v)); } any |= try_p("lr_step", cs, ss); }
            { vector<Config> cs; vector<string> ss; for (float v : {900.f,1100.f,1250.f,1400.f,1600.f}) { auto c = cur; c.lr_base = v; cs.push_back(c); ss.push_back(to_string((int)v)); } any |= try_p("lr_base", cs, ss); }
            { vector<Config> cs; vector<string> ss; for (float inv : {12e3f,14e3f,16e3f,18e3f,22e3f,30e3f,50e3f}) { auto c = cur; c.lr_floor = 1/inv; cs.push_back(c); ss.push_back(to_string((int)inv)); } any |= try_p("lr_inv", cs, ss); }
            { vector<Config> cs; vector<string> ss; for (float v : {-0.0014f,-0.0016f,-0.0018f,-0.0020f}) { auto c = cur; c.w_init = v; cs.push_back(c); ss.push_back(to_string(v)); } any |= try_p("w_init", cs, ss); }
            { vector<Config> cs; vector<string> ss; for (float v : {0.16f,0.18f,0.20f,0.22f}) { auto c = cur; c.cnt_off = v; cs.push_back(c); ss.push_back(to_string(v)); } any |= try_p("cnt_off", cs, ss); }
            if (!any) break;
        }
        printf("TUNE FINAL: %.2f | lr=1/%.0f step=%.0f base=%.0f w=%.4f hs=%.2f off=%.2f bias=%.1f\n",
               best_v, 1/cur.lr_floor, cur.lr_step, cur.lr_base, cur.w_init, cur.hist_scale, cur.cnt_off, cur.bias_val);
    } else if (mode == "micro") {
        Config base;
        auto parse = [](const string& s) { vector<int> r; stringstream ss(s); string it; while (getline(ss, it, ',')) if (!it.empty()) r.push_back(stoi(it)); return r; };
        base.ctx_ids = parse(argv[2]);
        base.sel_ids = parse(argv[3]);
        base.b0 = argv[4];
        base.b = argv[5];
        base.lr_floor = 1.0f / stof(argv[6]);
        base.lr_step = stof(argv[7]);
        base.lr_base = stof(argv[8]);
        base.w_init = stof(argv[9]);
        base.cnt_off = stof(argv[10]);

        vector<Config> cs;
        auto add = [&](string nm, auto fn) { Config c = base; c.name = nm; fn(c); cs.push_back(c); };
        add("base", [](Config&){});
        add("vc_phon10", [](Config& c){ c.vc_mode = 1; });
        add("vc_drop", [](Config& c){ c.ctx_ids.erase(remove(c.ctx_ids.begin(), c.ctx_ids.end(), 16), c.ctx_ids.end()); });
        add("vc_phon10_drop_ph8", [](Config& c){ c.vc_mode = 1; c.ctx_ids.erase(remove(c.ctx_ids.begin(), c.ctx_ids.end(), 46), c.ctx_ids.end()); });
        add("mask_incE_31_63_31_31", [](Config& c){ c.mask_mode = 1; });
        add("mask_incE_63_63_63_63", [](Config& c){ c.mask_mode = 2; });
        add("mask_incE_63_127_63_63", [](Config& c){ c.mask_mode = 3; });
        add("mask_orig_63_127_63_63", [](Config& c){ c.mask_mode = 4; });
        add("mask_orig_31_127_63_31", [](Config& c){ c.mask_mode = 5; });
        add("suf_len_8", [](Config& c){ c.suf_max_len = 8; });
        add("suf_len_9", [](Config& c){ c.suf_max_len = 9; });
        add("suf_len_10", [](Config& c){ c.suf_max_len = 10; });
        add("suf_len_15", [](Config& c){ c.suf_max_len = 15; });
        auto vs = eval_batch(wd, cs, 5);
        for (size_t i = 0; i < cs.size(); i++) {
            printf("%-26s -> %.2f (%+.2f)\n", cs[i].name.c_str(), vs[i], vs[i] - vs[0]);
        }
    } else if (mode == "wave8") {
        Config base;
        base.ctx_ids = {0,1,2,3,4,5,6,7,8,9,10,12,14,15,16,17,18,19,20,21,22,23,24,25,27,29,30,31,32,34,35,39,40,41,43,44,45,46,47,57,64,69,70,72,73,76,81,84};
        base.sel_ids = {1,2,3,4,5,6,8,9,10,11,12,13,14,18,19,22,24,26,28,32,36,37};
        base.b0 = "actlfsgwhbkjvpmdyeirzoqnux";
        base.b = "seyirlnouagtdmcphbwfvqjxzk";
        base.lr_floor = 1.0f / 18000.0f;
        base.lr_step = 28.0f;
        base.lr_base = 1400.0f;
        base.w_init = -0.0016f;
        base.cnt_off = 0.18f;
        base.mask_mode = 3;
        base.suf_max_len = 9;
        base.hist_mask = 63;
        base.seen_mode = 1;
        base.sibor_replaces_e = 1;

        vector<Config> cs;
        auto add = [&](string nm, auto fn) { Config c = base; c.name = nm; fn(c); cs.push_back(c); };
        add("s24_49_53_lr1500", [](Config& c){ for (int id : {49, 53}) c.sel_ids.push_back(id); c.lr_base = 1550.f; c.lr_step = 31.f; c.lr_floor = 1.f/20000.f; c.w_init = -0.0014f; });
        add("s25_49_53_51_def", [](Config& c){ for (int id : {49, 53, 51}) c.sel_ids.push_back(id); });
        add("s25_49_53_51_t1", [](Config& c){ for (int id : {49, 53, 51}) c.sel_ids.push_back(id); c.lr_base = 1600.f; c.lr_step = 32.f; c.lr_floor = 1.f/21000.f; c.w_init = -0.0014f; });
        add("s25_49_53_51_t2", [](Config& c){ for (int id : {49, 53, 51}) c.sel_ids.push_back(id); c.lr_base = 1750.f; c.lr_step = 35.f; c.lr_floor = 1.f/23000.f; c.w_init = -0.0013f; });
        add("s26_49_53_51_56_t1", [](Config& c){ for (int id : {49, 53, 51, 56}) c.sel_ids.push_back(id); c.lr_base = 1700.f; c.lr_step = 34.f; c.lr_floor = 1.f/22000.f; c.w_init = -0.0013f; });
        add("s26_49_53_51_56_t2", [](Config& c){ for (int id : {49, 53, 51, 56}) c.sel_ids.push_back(id); c.lr_base = 1850.f; c.lr_step = 37.f; c.lr_floor = 1.f/24000.f; c.w_init = -0.0012f; });
        add("s26_49_53_51_59_t1", [](Config& c){ for (int id : {49, 53, 51, 59}) c.sel_ids.push_back(id); c.lr_base = 1700.f; c.lr_step = 34.f; c.lr_floor = 1.f/22000.f; c.w_init = -0.0013f; });
        add("s26_49_53_51_63_t1", [](Config& c){ for (int id : {49, 53, 51, 63}) c.sel_ids.push_back(id); c.lr_base = 1700.f; c.lr_step = 34.f; c.lr_floor = 1.f/22000.f; c.w_init = -0.0013f; });
        add("s27_49_53_51_56_59_t1", [](Config& c){ for (int id : {49, 53, 51, 56, 59}) c.sel_ids.push_back(id); c.lr_base = 1800.f; c.lr_step = 36.f; c.lr_floor = 1.f/23000.f; c.w_init = -0.0012f; });
        add("s27_49_53_51_56_63_t1", [](Config& c){ for (int id : {49, 53, 51, 56, 63}) c.sel_ids.push_back(id); c.lr_base = 1800.f; c.lr_step = 36.f; c.lr_floor = 1.f/23000.f; c.w_init = -0.0012f; });
        add("s27_49_53_51_56_42_t1", [](Config& c){ for (int id : {49, 53, 51, 56, 42}) c.sel_ids.push_back(id); c.lr_base = 1800.f; c.lr_step = 36.f; c.lr_floor = 1.f/23000.f; c.w_init = -0.0012f; });
        add("s26_49_53_51_45_t1", [](Config& c){ for (int id : {49, 53, 51, 45}) c.sel_ids.push_back(id); c.lr_base = 1700.f; c.lr_step = 34.f; c.lr_floor = 1.f/22000.f; c.w_init = -0.0013f; });

        auto vs = eval_batch(wd, cs, 6);
        for (size_t i = 0; i < cs.size(); i++) {
            printf("%-22s -> %.2f (%+.2f)\n", cs[i].name.c_str(), vs[i], vs[i] - vs[0]);
        }
    } else if (mode == "orders3") {
        Config cur;
        cur.ctx_ids = {0,1,2,3,4,5,6,7,8,9,10,12,14,15,16,17,18,19,20,21,22,23,24,25,27,29,30,31,32,34,35,39,40,41,43,44,45,46,47,57,64,69,70,72,73,76,81,84};
        cur.sel_ids = {1,2,3,4,5,6,8,9,10,11,12,13,14,18,19,22,24,26,28,32,36,37,49,53,51};
        cur.b0 = "actlfsgwhbkjvpmdyeirzoqnux";
        cur.b = "seyirlnouagtdmcphbwfvqjxzk";
        cur.lr_floor = 1.0f / 21000.0f;
        cur.lr_step = 32.0f;
        cur.lr_base = 1600.0f;
        cur.w_init = -0.0014f;
        cur.cnt_off = 0.18f;
        cur.mask_mode = 3;
        cur.suf_max_len = 9;
        cur.hist_mask = 63;
        cur.seen_mode = 1;
        cur.sibor_replaces_e = 1;

        double best_v = eval_batch(wd, {cur}, 1)[0];
        printf("START b0=%s b=%s -> %.2f\n", cur.b0.c_str(), cur.b.c_str(), best_v); fflush(stdout);

        auto run_swaps = [&](bool is_b0, const vector<int>& dists, int max_rounds) {
            for (int round = 0; round < max_rounds; round++) {
                vector<Config> cands; vector<pair<int,int>> pairs;
                const string& orig = is_b0 ? cur.b0 : cur.b;
                for (int d : dists) {
                    for (int i = 0; i + d < 26; i++) {
                        string s = orig; swap(s[i], s[i + d]);
                        Config c = cur; if (is_b0) c.b0 = s; else c.b = s;
                        cands.push_back(c); pairs.push_back({i, i + d});
                    }
                }
                auto vals = eval_batch(wd, cands, 6);
                vector<pair<double, int>> ord;
                for (size_t k = 0; k < vals.size(); k++) if (vals[k] < best_v - 0.8) ord.push_back({vals[k], (int)k});
                sort(ord.begin(), ord.end());
                if (ord.empty()) break;
                vector<Config> comb; vector<string> comb_s;
                string s_acc = orig; bool used[26] = {};
                int applied = 0;
                for (auto& pr : ord) {
                    auto [u, v] = pairs[pr.second];
                    if (used[u] || used[v]) continue;
                    used[u] = used[v] = true;
                    swap(s_acc[u], s_acc[v]);
                    applied++;
                    if (applied >= 2 && applied <= 5) {
                        Config c = cur; if (is_b0) c.b0 = s_acc; else c.b = s_acc;
                        comb.push_back(c); comb_s.push_back(s_acc);
                    }
                }
                double bv = ord[0].first;
                string bs = orig; swap(bs[pairs[ord[0].second].first], bs[pairs[ord[0].second].second]);
                if (!comb.empty()) {
                    auto cvals = eval_batch(wd, comb, 6);
                    for (size_t k = 0; k < cvals.size(); k++) if (cvals[k] < bv) { bv = cvals[k]; bs = comb_s[k]; }
                }
                printf("  %s r%d: %s -> %.2f (%+.2f) [%zu improving]\n", is_b0 ? "b0" : "b", round, bs.c_str(), bv, bv - best_v, ord.size());
                fflush(stdout);
                if (is_b0) cur.b0 = bs; else cur.b = bs;
                best_v = bv;
            }
        };

        run_swaps(false, {1, 2, 3, 4, 5, 6, 7, 8}, 1);
        run_swaps(false, {1, 2, 3, 4}, 1);
        run_swaps(true, {1, 2, 3, 5, 8, 12}, 2);
        printf("ORDERS FINAL b0=%s b=%s -> %.2f\n", cur.b0.c_str(), cur.b.c_str(), best_v); fflush(stdout);

        auto try_p = [&](const string& pn, vector<Config> cs2, vector<string> ss) {
            auto vs2 = eval_batch(wd, cs2, 6);
            int bi = -1; double bv = best_v;
            for (size_t i = 0; i < vs2.size(); i++) {
                printf("  %s=%s -> %.2f (%+.2f)\n", pn.c_str(), ss[i].c_str(), vs2[i], vs2[i] - best_v);
                if (vs2[i] < bv - 0.2) { bv = vs2[i]; bi = (int)i; }
            }
            fflush(stdout);
            if (bi >= 0) { cur = cs2[bi]; best_v = bv; printf("  ACCEPT %s=%s -> %.2f\n", pn.c_str(), ss[bi].c_str(), best_v); fflush(stdout); }
        };
        { vector<Config> cs2; vector<string> ss; for (float v : {26.f,30.f,32.f,35.f,38.f,42.f}) { auto c = cur; c.lr_step = v; cs2.push_back(c); ss.push_back(to_string((int)v)); } try_p("lr_step", cs2, ss); }
        { vector<Config> cs2; vector<string> ss; for (float v : {1300.f,1450.f,1600.f,1750.f,1900.f,2100.f}) { auto c = cur; c.lr_base = v; cs2.push_back(c); ss.push_back(to_string((int)v)); } try_p("lr_base", cs2, ss); }
        { vector<Config> cs2; vector<string> ss; for (float inv : {16e3f,18e3f,20e3f,22e3f,25e3f,30e3f}) { auto c = cur; c.lr_floor = 1/inv; cs2.push_back(c); ss.push_back(to_string((int)inv)); } try_p("lr_inv", cs2, ss); }
        { vector<Config> cs2; vector<string> ss; for (float v : {-0.0011f,-0.0013f,-0.0015f,-0.0017f}) { auto c = cur; c.w_init = v; cs2.push_back(c); ss.push_back(to_string(v)); } try_p("w_init", cs2, ss); }
        { vector<Config> cs2; vector<string> ss; for (float v : {0.16f,0.18f,0.20f,0.22f}) { auto c = cur; c.cnt_off = v; cs2.push_back(c); ss.push_back(to_string(v)); } try_p("cnt_off", cs2, ss); }
        { vector<Config> cs2; vector<string> ss; for (float v : {0.46f,0.48f,0.50f,0.52f,0.54f}) { auto c = cur; c.hist_scale = v; cs2.push_back(c); ss.push_back(to_string(v)); } try_p("hist_scale", cs2, ss); }
        printf("ALL FINAL: %.2f | b0=%s b=%s | lr=1/%.0f step=%.0f base=%.0f w=%.4f hs=%.2f off=%.2f\n",
               best_v, cur.b0.c_str(), cur.b.c_str(), 1/cur.lr_floor, cur.lr_step, cur.lr_base, cur.w_init, cur.hist_scale, cur.cnt_off);
    }
    return 0;
}
