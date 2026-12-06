// b4/sim4b.cpp — Wave 2B (built on Wave 1 winners: m_start_h + m_3state_or + l_minlen1) + combo/LOO/orders/tune
// Compile: /opt/homebrew/opt/llvm/bin/clang++ -O3 -mcpu=native -std=c++20 -pthread b4/sim4b.cpp -o b4/sim4b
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
    float hist_scale = 0.5f;
    float cnt_off = 0.18f;
    float hist_off = -1.0f;
    float bias_val = -5.0f;
    int suf_max_len = 9;
    int suf_min_len = 3;
    int suf_start_h = 1; // Wave 1 winner!
    int suf_3state = 1;  // Wave 1 winner!
    int suf_srem_mode = 0; // 0: d, 1: dOr, 2: d + dOr*8
    int suf_w0_mode = 0; // 0: normal, 1: tag with w0>0, 2: try w0-tag fallback untagged
    int suf_eqh_mode = 0; // 0: off, 1: add (a==h) to ctx57 & sel37, 2: add min(h-a,3) to ctx57 & sel37
    int suf_cnt_mode = 0; // 0: off, 1: add cnt bucket (0=1,1=2,2=3-5,3=6+) to ctx57 & sel37
    int f_3state = 0; // 0: off, 1: fOr of len>=3 matches
    int l_min_len = 1; // Wave 1 winner!
    int u8_cap = 2; // v12l: min(h-w0, 2)+s1
    int hist_mask = 63;

    vector<int> ctx_ids;
    vector<int> sel_ids;
};

struct EvalResult {
    double ideal144 = 0.0;
    size_t total_wkeys = 0;
    vector<size_t> per_sel_keys;
};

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
    vector<uint8_t> o_arr;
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
        fill(n_arr.begin(), n_arr.end(), 0.5f);
        memset(o_arr.data(), 0, M);
        memset(c_arr.data(), 0, M);
        memset(H_arr.data(), 0, M);

        unordered_map<string, uint32_t> l_map, m_map, mor_map, mw_map, mwor_map;
        unordered_map<string, uint16_t> mcnt_map;
        l_map.reserve(300000); m_map.reserve(1000000); mor_map.reserve(1000000);
        if (cfg.suf_w0_mode == 2) { mw_map.reserve(1000000); mwor_map.reserve(1000000); }
        if (cfg.suf_cnt_mode > 0) mcnt_map.reserve(1000000);

        int n_ctx = (int)cfg.ctx_ids.size();
        int q_len = n_ctx * 2 + 1;
        int stride = q_len + 1;
        int n_sel = (int)cfg.sel_ids.size();

        vector<int> static_pos, dyn_pos;
        for (int i = 0; i < n_ctx; i++) {
            int id = cfg.ctx_ids[i];
            if ((id >= 50 && id <= 62) || (id >= 72 && id <= 129) || (id >= 200 && id <= 219)) dyn_pos.push_back(i);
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

        vector<string> out_words; out_words.reserve(110000);
        string t_prev = "";
        double total_bits = 0.0;
        vector<uint32_t> x_slots(n_ctx * 2);
        vector<float> q_vals(q_len);
        vector<float*> ws_ptrs(n_sel);

        auto eval_v = [&](const string& g, const vector<uint32_t>& C_hashes,
                          const vector<string>& sel_strs, bool true_bit, const string& u0_str, const string& u1_str) {
            uint8_t g0 = (uint8_t)g[0];
            uint8_t g1 = (uint8_t)g[1];
            uint32_t seen_b = 0;
            for (int u = n_ctx - 1; u >= 0; u--) {
                uint32_t s_h = ((C_hashes[u] ^ g1) * 16777619u ^ g0) * 16777619u;
                uint32_t idx = s_h >> 4;
                uint8_t tag = (uint8_t)(s_h & 15);
                if (c_arr[idx] != tag) {
                    c_arr[idx] = tag; n_arr[idx] = 0.5f; o_arr[idx] = 0; H_arr[idx] = 0;
                }
                int j = u * 2 + 1;
                x_slots[j] = idx;
                q_vals[j] = logf(1.0f / n_arr[idx] - 1.0f);
                uint32_t h_idx = (((uint32_t)u + (uint32_t)(H_arr[idx] & cfg.hist_mask) * 99u) ^ g0) * 16777619u >> 4;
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
                if (sid == 14) { tmp = u0_str + to_string(seen_b); sp = &tmp; }
                else if (sid == 200) { tmp = g + to_string(seen_b); sp = &tmp; }
                else if (sid == 201) { tmp = u1_str + to_string(seen_b); sp = &tmp; }
                else if (sid == 202) { tmp = g + to_string(popcnt32(seen_b)); sp = &tmp; }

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
            double pb = true_bit ? (double)p_mix : (double)(1.0f - p_mix);
            total_bits -= log2(pb);
            float bf = true_bit ? 1.0f : 0.0f;

            for (int si = 0; si < n_sel; si++) {
                float* wv = ws_ptrs[si];
                float cnt = wv[q_len];
                cnt = (cnt < 1.0f) ? cfg.lr_base : (cnt + cfg.lr_step);
                wv[q_len] = cnt;
                float e = (bf - p_mix) * (cfg.lr_floor + 1.0f / cnt);
                for (int j = 0; j < q_len; j++) wv[j] += e * q_vals[j];
            }

            int b_int = true_bit ? 1 : 0;
            for (int u = 0; u < n_ctx * 2; u++) {
                uint32_t l = x_slots[u];
                H_arr[l] = (uint8_t)((H_arr[l] * 2 + 1 + b_int) & 255);
                if (o_arr[l] < 255) o_arr[l]++;
                float off = (cfg.hist_off >= 0.0f && (u % 2 == 0)) ? cfg.hist_off : cfg.cnt_off;
                n_arr[l] += (bf - n_arr[l]) / ((float)o_arr[l] + off);
            }
        };

        auto vc_bits = [](const string& xp, int len) -> int {
            int n = (int)xp.size();
            int st = max(0, n - len);
            int m = 0;
            for (int i = st; i < n; i++) m = (m << 1) | (xp[i] == '0' ? 1 : 0);
            return m;
        };

        function<uint32_t(int, const string&, vector<int>, uint32_t, uint32_t, uint32_t, uint32_t, const string&)> dfs =
        [&](int nid, const string& s, vector<int> w_anc, uint32_t pMask, uint32_t gMask, uint32_t eMask, uint32_t uncleOr, const string& xPhon) -> uint32_t {
            int h = (int)s.size();
            int U = -1, k = 0, r_idx = -1;
            bool has_u = false;
            vector<uint32_t> C_hashes(n_ctx, 0);
            uint32_t myMask = 0;
            uint32_t childSibOr = 0;

            uint32_t fMask = 0, fOr = 0;
            string M_pref;
            int fLen = 0;
            for (int o = 1; o <= h - cfg.l_min_len; o++) {
                auto it = l_map.find(s.substr(o));
                if (it != l_map.end() && it->second) {
                    if (!fMask) {
                        fMask = it->second; M_pref = s.substr(0, o); fLen = h - o;
                        if (!cfg.f_3state) break;
                    }
                    if (h - o >= 3) fOr |= it->second;
                }
            }
            if (!fOr) fOr = fMask;

            uint32_t dMask = 0, dOr = 0;
            int aLen = 0, dCnt = 0;
            int a_start = cfg.suf_start_h ? h : (h - 1);
            char wtag = (w_anc[0] > 0) ? '1' : '0';
            for (int a = a_start; a >= cfg.suf_min_len; a--) {
                string sub = s.substr(h - a);
                if (cfg.suf_w0_mode == 1) {
                    string ksub; ksub.push_back(wtag); ksub += sub;
                    auto it = m_map.find(ksub);
                    if (it != m_map.end() && it->second) {
                        dMask = it->second; aLen = a;
                        if (cfg.suf_3state) dOr = mor_map[ksub];
                        if (cfg.suf_cnt_mode) dCnt = mcnt_map[ksub];
                        break;
                    }
                } else if (cfg.suf_w0_mode == 2) {
                    string ksub; ksub.push_back(wtag); ksub += sub;
                    auto it = mw_map.find(ksub);
                    if (it != mw_map.end() && it->second) {
                        dMask = it->second; aLen = a;
                        if (cfg.suf_3state) dOr = mwor_map[ksub];
                        break;
                    }
                    auto it2 = m_map.find(sub);
                    if (it2 != m_map.end() && it2->second) {
                        dMask = it2->second; aLen = a;
                        if (cfg.suf_3state) dOr = mor_map[sub];
                        break;
                    }
                } else {
                    auto it = m_map.find(sub);
                    if (it != m_map.end() && it->second) {
                        dMask = it->second; aLen = a;
                        if (cfg.suf_3state) dOr = mor_map[sub];
                        if (cfg.suf_cnt_mode) dCnt = mcnt_map[sub];
                        break;
                    }
                }
            }

            int lcp1 = 0, lcp2 = 0, lcp3 = 0;
            string u_a, u_b0, u_b1, u_b2, z_a_h2;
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
                z_a_h2 = js_slice(z_a, h, h + 2) + s1;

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
                        // NEW Wave 2B static contexts (220+)
                        case 220: str = to_string(vc_bits(xPhon, 10)); break;
                        case 221: str = to_string(vc_bits(xPhon, 8)) + s1; break;
                        case 222: str = to_string(vc_bits(xPhon, 6)) + "," + h_str; break;
                        case 223: str = to_string(w_anc.size()) + "," + s2; break;
                        case 224: str = to_string(lcp2) + "," + js_slice(z_a, lcp2, lcp2 + 3) + s2; break;
                        case 225: str = js_slice(z_a, lcp2 - 1, lcp2 + 3) + "," + s2; break;
                        case 226: str = js_char(z_a, h) + js_slice(s, -4) + "^" + U_str; break;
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
                int fb_or = cfg.f_3state ? getMatchBitV12(fOr, Fch, U, cIdx) : mb;
                int f_code = cfg.f_3state ? (fMask ? (mb + fb_or) : 3) : mb;
                int mrem = getRemV12(fMask, U);
                int smb = getMatchBitV12(dMask, Fch, U, cIdx);
                int somb = cfg.suf_3state ? getMatchBitV12(dOr, Fch, U, cIdx) : smb;
                int d_code = cfg.suf_3state ? (dMask ? (smb + somb) : 3) : smb;
                int srem_d = getRemV12(dMask, U);
                int srem_o = getRemV12(dOr, U);
                int srem = (cfg.suf_srem_mode == 1) ? srem_o : ((cfg.suf_srem_mode == 2) ? (srem_d + srem_o * 8) : srem_d);
                int sor = getMatchBitV12(eMask, Fch, U, cIdx);
                int orem = getRemV12(eMask, U);

                int d_extra = 0;
                if (cfg.suf_eqh_mode == 1) d_extra = (aLen == h) ? 1 : 0;
                else if (cfg.suf_eqh_mode == 2) d_extra = min(h - aLen, 3);
                else if (cfg.suf_cnt_mode == 1) d_extra = (dCnt <= 1 ? 0 : dCnt == 2 ? 1 : dCnt <= 5 ? 2 : 3);

                for (int pos : dyn_pos) {
                    int id = cfg.ctx_ids[pos];
                    string str;
                    switch (id) {
                        case 57:
                            if (!dMask) str = "0";
                            else if (cfg.suf_eqh_mode || cfg.suf_cnt_mode)
                                str = to_string(d_code) + "," + to_string(srem) + "," + to_string(min(aLen, 10)) + "," + to_string(d_extra);
                            else
                                str = to_string(d_code) + "," + to_string(srem) + "," + to_string(min(aLen, 10));
                            break;
                        case 76: str = to_string(sor) + "," + to_string(orem); break;
                        case 72: str = fMask ? (to_string(f_code) + "," + M_pref + "," + to_string(mrem)) : "0"; break;
                        case 73: str = fMask ? (to_string(f_code) + "," + M_pref + "," + s1) : "0"; break;
                        case 81: str = fMask ? (to_string(f_code) + "," + M_pref + "," + to_string(mrem) + "," + to_string(min(fLen, 6))) : "0"; break;
                        case 84: str = fMask ? (to_string(f_code) + "," + M_pref + "," + to_string(fMask & 63)) : "0"; break;
                        // New dynamic contexts
                        case 200: str = dMask ? (to_string(d_code) + "," + to_string(aLen == h ? 1 : 0) + "," + s2) : "0"; break;
                        case 201: str = to_string(f_code) + "," + to_string(mrem) + "," + to_string(d_code) + "," + to_string(srem); break;
                    }
                    C_hashes[pos] = fnv_hash(to_string(50 + pos) + "^" + str);
                }

                string u0 = Fs + to_string(min(h, 9));
                string u1 = Fs + to_string(min(h - w0, 6));

                for (int si = 0; si < n_sel; si++) {
                    int sid = cfg.sel_ids[si];
                    switch (sid) {
                        case 1: sel_strs[si] = u0; break;
                        case 2: sel_strs[si] = u1; break;
                        case 6: sel_strs[si] = Fs + s2 + to_string(U); break;
                        case 12: sel_strs[si] = Fs + js_slice(s, -5); break;
                        case 19: sel_strs[si] = Fs + to_string(myMask & 127) + "," + to_string(min(k, 4)); break;
                        case 22: sel_strs[si] = Fs + js_slice(xPhon, -3); break;
                        case 26: sel_strs[si] = Fs + to_string(pMask & 63) + "," + to_string(min(h, 6)); break;
                        case 51: sel_strs[si] = Fs + to_string(gMask & 63) + "," + to_string(min(h, 6)); break;
                        case 28: sel_strs[si] = fMask ? (Fs + to_string(f_code) + js_slice(M_pref, 0, 2)) : (Fs + "0"); break;
                        case 36: sel_strs[si] = fMask ? (Fs + to_string(f_code) + "," + to_string(mrem) + "," + to_string(min(fLen, 5))) : (Fs + "0"); break;
                        case 37:
                            if (!dMask) sel_strs[si] = Fs + "0";
                            else if (cfg.suf_eqh_mode || cfg.suf_cnt_mode)
                                sel_strs[si] = Fs + to_string(d_code) + "," + to_string(srem) + "," + to_string(min(aLen, 5)) + "," + to_string(d_extra);
                            else
                                sel_strs[si] = Fs + to_string(d_code) + "," + to_string(srem) + "," + to_string(min(aLen, 5));
                            break;
                        case 3: sel_strs[si] = g + s2; break;
                        case 4: sel_strs[si] = g + js_slice(i_str, 0, 3) + to_string(U); break;
                        case 5: sel_strs[si] = g + s3; break;
                        case 8: sel_strs[si] = g + to_string(min(h - w0, cfg.u8_cap)) + s1; break;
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
                        // Wave 2B new selectors (200+)
                        case 200: sel_strs[si] = g; break; // filled in eval_v with seen_b
                        case 201: sel_strs[si] = u1; break; // filled in eval_v with seen_b
                        case 202: sel_strs[si] = g; break; // filled in eval_v with popcnt(seen_b)
                        case 203: sel_strs[si] = g + to_string(min(h, 9)); break;
                        case 204: sel_strs[si] = g + to_string(min(h - w0, 6)); break;
                        case 205: sel_strs[si] = g + to_string(U); break;
                        case 206: sel_strs[si] = g + js_char(t_prev, h); break;
                        case 207: sel_strs[si] = g + to_string(min(h - lcp1, 6)); break;
                        case 208: sel_strs[si] = g + to_string(min(h, 6)) + s1; break;
                        case 209: sel_strs[si] = Fs + to_string(vc_bits(xPhon, 6)); break;
                        case 210: sel_strs[si] = Fs + to_string(vc_bits(xPhon, 8)); break;
                        case 211: sel_strs[si] = g + to_string(vc_bits(xPhon, 4)); break;
                        case 212: sel_strs[si] = g + to_string(vc_bits(xPhon, 5)); break;
                        case 213: sel_strs[si] = g + to_string(vc_bits(xPhon, 6)); break;
                        case 214: sel_strs[si] = g + z_a_h2; break;
                        case 215: sel_strs[si] = g + js_char(t_prev, lcp1) + js_char(s, lcp1); break;
                        case 216: sel_strs[si] = Fs + to_string(min((int)w_anc.size(), 5)) + "," + to_string(min(h - w0, 5)); break;
                        case 217: sel_strs[si] = g + to_string(gMask & 63); break;
                        case 218: sel_strs[si] = Fs + to_string(eMask & 63) + "," + to_string(min(h, 6)); break;
                        case 219: sel_strs[si] = g + to_string((r_idx >= 0 && r_idx < (int)out_words.size()) ? 1 : 0); break;
                        case 220: sel_strs[si] = g + to_string(vc_bits(xPhon, 4)) + s1; break;
                        case 221: sel_strs[si] = g + u_b2; break; // LCP2 div
                    }
                }
                eval_v(g, C_hashes, sel_strs, true_bit, u0, u1);
            };

            const Node& nd = nodes[nid];
            bool e = false;
            if (!s.empty()) { callV("e0", nd.is_word); e = nd.is_word; }
            if (e) {
                myMask = 1; t_prev = s; w_anc.insert(w_anc.begin(), h); has_u = false; out_words.push_back(s);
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
                U = r_ch; has_u = false; k++;
            }

            if (h >= 1) {
                l_map[s] = myMask;
                int maxL = min(h, cfg.suf_max_len);
                for (int L = maxL; L >= cfg.suf_min_len; L--) {
                    string sub = s.substr(h - L);
                    if (cfg.suf_w0_mode == 1) {
                        string ksub; ksub.push_back(wtag); ksub += sub;
                        m_map[ksub] = myMask;
                        if (cfg.suf_3state) mor_map[ksub] |= myMask;
                        if (cfg.suf_cnt_mode) mcnt_map[ksub]++;
                    } else if (cfg.suf_w0_mode == 2) {
                        string ksub; ksub.push_back(wtag); ksub += sub;
                        mw_map[ksub] = myMask;
                        m_map[sub] = myMask;
                        if (cfg.suf_3state) { mwor_map[ksub] |= myMask; mor_map[sub] |= myMask; }
                    } else {
                        m_map[sub] = myMask;
                        if (cfg.suf_3state) mor_map[sub] |= myMask;
                        if (cfg.suf_cnt_mode) mcnt_map[sub]++;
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

Config base_w1() {
    Config c;
    c.name = "w1_base";
    c.ctx_ids = {
        0,1,2,3,4,5,6,
        7,8,9,10,12,14,15,16,17,18,19,20,21,
        22,23,24,25,27,29,30,31,32,34,
        39,40,44,45,35,
        41,43,46,47,64,69,70,
        57,76,72,73,81,84
    };
    c.sel_ids = {
        1,2,6,12,19,22,26,51,28,36,37,
        3,4,5,8,9,10,11,13,18,53,24,32,49,14
    };
    return c;
}

int main(int argc, char** argv) {
    WordlistData wd("/Users/senokay/Works/git/golfhorse/wordlist.asc/wordlist.asc");
    string mode = argc > 1 ? argv[1] : "wave2b";
    int threads = argc > 2 ? atoi(argv[2]) : 3;

    if (mode == "wave2b") {
        Config b = base_w1();
        vector<Config> jobs;
        auto add = [&](string nm, function<void(Config&)> fn) { Config c = b; c.name = nm; fn(c); jobs.push_back(c); };
        add("w1_base", [](Config&){});
        // m / f refinements
        add("m_minlen2", [](Config& c){ c.suf_min_len = 2; });
        add("m_maxlen12", [](Config& c){ c.suf_max_len = 12; });
        add("m_srem_dOr", [](Config& c){ c.suf_srem_mode = 1; });
        add("m_srem_both", [](Config& c){ c.suf_srem_mode = 2; });
        add("m_w0_tag", [](Config& c){ c.suf_w0_mode = 1; });
        add("m_w0_fallback", [](Config& c){ c.suf_w0_mode = 2; });
        add("m_eqh_flag", [](Config& c){ c.suf_eqh_mode = 1; });
        add("m_unmlen3", [](Config& c){ c.suf_eqh_mode = 2; });
        add("m_cnt_bkt", [](Config& c){ c.suf_cnt_mode = 1; });
        add("f_3state_or", [](Config& c){ c.f_3state = 1; });
        // U8 cap
        add("u8_cap3", [](Config& c){ c.u8_cap = 3; });
        add("u8_cap4", [](Config& c){ c.u8_cap = 4; });
        add("u8_cap5", [](Config& c){ c.u8_cap = 5; });
        // hist_off & bias
        add("hist_off_4", [](Config& c){ c.hist_off = 4.0f; });
        add("hist_off_8", [](Config& c){ c.hist_off = 8.0f; });
        add("bias_-4", [](Config& c){ c.bias_val = -4.0f; });
        add("bias_-6", [](Config& c){ c.bias_val = -6.0f; });
        // New dense selectors!
        add("+sel200_y_seen", [](Config& c){ c.sel_ids.push_back(200); });
        add("+sel201_U1_seen", [](Config& c){ c.sel_ids.push_back(201); });
        add("+sel202_y_seenpop", [](Config& c){ c.sel_ids.push_back(202); });
        add("+sel203_y_h9", [](Config& c){ c.sel_ids.push_back(203); });
        add("+sel204_y_hw6", [](Config& c){ c.sel_ids.push_back(204); });
        add("+sel205_y_U", [](Config& c){ c.sel_ids.push_back(205); });
        add("+sel206_y_th", [](Config& c){ c.sel_ids.push_back(206); });
        add("+sel207_y_lcp1d", [](Config& c){ c.sel_ids.push_back(207); });
        add("+sel208_y_h6s1", [](Config& c){ c.sel_ids.push_back(208); });
        add("+sel209_F_vc6", [](Config& c){ c.sel_ids.push_back(209); });
        add("+sel210_F_vc8", [](Config& c){ c.sel_ids.push_back(210); });
        add("+sel211_y_vc4", [](Config& c){ c.sel_ids.push_back(211); });
        add("+sel212_y_vc5", [](Config& c){ c.sel_ids.push_back(212); });
        add("+sel213_y_vc6", [](Config& c){ c.sel_ids.push_back(213); });
        add("+sel214_y_z2h2s1", [](Config& c){ c.sel_ids.push_back(214); });
        add("+sel215_y_lcp1pr", [](Config& c){ c.sel_ids.push_back(215); });
        add("+sel216_F_wlen", [](Config& c){ c.sel_ids.push_back(216); });
        add("+sel217_y_g63", [](Config& c){ c.sel_ids.push_back(217); });
        add("+sel218_F_e63h", [](Config& c){ c.sel_ids.push_back(218); });
        add("+sel219_y_hasfam", [](Config& c){ c.sel_ids.push_back(219); });
        add("+sel220_y_vc4s1", [](Config& c){ c.sel_ids.push_back(220); });
        // New contexts
        add("+ctx200_d_eqh_s2", [](Config& c){ c.ctx_ids.push_back(200); });
        add("+ctx201_f_d_joint", [](Config& c){ c.ctx_ids.push_back(201); });
        add("+ctx220_vc10_noU", [](Config& c){ c.ctx_ids.push_back(220); });
        add("+ctx221_vc8_s1", [](Config& c){ c.ctx_ids.push_back(221); });
        add("+ctx222_vc6_h", [](Config& c){ c.ctx_ids.push_back(222); });
        add("+ctx223_wlen_s2", [](Config& c){ c.ctx_ids.push_back(223); });
        add("+ctx224_lcp2_t3s2", [](Config& c){ c.ctx_ids.push_back(224); });
        add("+ctx225_lcp2_tm13", [](Config& c){ c.ctx_ids.push_back(225); });
        add("+ctx226_z2h_s4U", [](Config& c){ c.ctx_ids.push_back(226); });

        auto t0 = chrono::steady_clock::now();
        auto res = eval_batch(wd, jobs, threads);
        printf("wave2b (%zu jobs) done in %.1f s\n", jobs.size(),
               chrono::duration<double>(chrono::steady_clock::now() - t0).count());
        for (size_t i = 0; i < jobs.size(); i++) {
            printf("  %-20s -> %8.2f (%+7.2f)  wkeys=%zu (d=%+zd)\n",
                   jobs[i].name.c_str(), res[i].ideal144, res[i].ideal144 - res[0].ideal144,
                   res[i].total_wkeys, (ssize_t)res[i].total_wkeys - (ssize_t)res[0].total_wkeys);
        }
    }
    return 0;
}
