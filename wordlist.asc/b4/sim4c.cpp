// b4/sim4c.cpp — Wave 3A: Deep-dive & stacking of the 4 mega-winners (m_unmlen/dOr, vc+s1, childSibOr y, morph)
// Compile: /opt/homebrew/opt/llvm/bin/clang++ -O3 -mcpu=native -std=c++20 -pthread b4/sim4c.cpp -o b4/sim4c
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
    int suf_start_h = 1;
    int suf_3state = 1;
    int suf_unmlen_cap = 3; // min(h - a, cap), 0 = off
    int suf_sel_alen = 5;
    int l_min_len = 1;
    int e_3state = 0; // 0: sibOr only, 1: q(prevSib)+q(sibOr)
    int y_3state = 0; // 0: childSibOr only, 1: q(lastChild)+q(childSibOr)
    int vc_preserve_len = 0; // 0: raw int (wave2b), 1: leading 1-bit preserving length
    int morph_mask_bits = 127; // bitmask of which morph bits to include: 1=y1,2=e1,4=y2,8=e2,16=dbl1,32=dbl2,64=se,128=ss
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

        unordered_map<string, uint32_t> l_map, m_map, mor_map;
        l_map.reserve(300000); m_map.reserve(1000000); mor_map.reserve(1000000);

        bool need_morph = false;
        for (int id : cfg.ctx_ids) if (id >= 100 && id <= 109) need_morph = true;
        for (int id : cfg.sel_ids) if (id >= 100 && id <= 109) need_morph = true;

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
                          const vector<string>& sel_strs, bool true_bit, const string& u0_str) {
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

        auto vc_bits = [&](const string& xp, int len) -> int {
            int n = (int)xp.size();
            int st = max(0, n - len);
            int m = cfg.vc_preserve_len ? 1 : 0;
            for (int i = st; i < n; i++) m = (m << 1) | (xp[i] == '0' ? 1 : 0);
            return m;
        };

        function<uint32_t(int, const string&, vector<int>, uint32_t, uint32_t, uint32_t, uint32_t, const string&)> dfs =
        [&](int nid, const string& s, vector<int> w_anc, uint32_t pMask, uint32_t gMask, uint32_t eMask, uint32_t prevSibMask, const string& xPhon) -> uint32_t {
            int h = (int)s.size();
            int U = -1, k = 0, r_idx = -1;
            bool has_u = false;
            vector<uint32_t> C_hashes(n_ctx, 0);
            uint32_t myMask = 0;
            uint32_t childSibOr = 0, lastChildMask = 0;

            uint32_t fMask = 0;
            string M_pref;
            int fLen = 0;
            for (int o = 1; o <= h - cfg.l_min_len; o++) {
                auto it = l_map.find(s.substr(o));
                if (it != l_map.end() && it->second) {
                    fMask = it->second; M_pref = s.substr(0, o); fLen = h - o;
                    break;
                }
            }

            uint32_t dMask = 0, dOr = 0;
            int aLen = 0;
            int a_start = cfg.suf_start_h ? h : (h - 1);
            for (int a = a_start; a >= cfg.suf_min_len; a--) {
                string sub = s.substr(h - a);
                auto it = m_map.find(sub);
                if (it != m_map.end() && it->second) {
                    dMask = it->second; aLen = a;
                    if (cfg.suf_3state) dOr = mor_map[sub];
                    break;
                }
            }

            uint32_t m_y1 = 0, m_e1 = 0, m_y2 = 0, m_e2 = 0;
            int morph_static = 0;
            if (need_morph) {
                if (h >= 2) {
                    if (cfg.morph_mask_bits & 1) { auto it = l_map.find(s.substr(0, h - 1) + 'y'); if (it != l_map.end()) m_y1 = it->second; }
                    if (cfg.morph_mask_bits & 2) { auto it = l_map.find(s.substr(0, h - 1) + 'e'); if (it != l_map.end()) m_e1 = it->second; }
                }
                if (h >= 3) {
                    if (cfg.morph_mask_bits & 4) { auto it = l_map.find(s.substr(0, h - 2) + 'y'); if (it != l_map.end()) m_y2 = it->second; }
                    if (cfg.morph_mask_bits & 8) { auto it = l_map.find(s.substr(0, h - 2) + 'e'); if (it != l_map.end()) m_e2 = it->second; }
                }
                int dbl1 = ((cfg.morph_mask_bits & 16) && h >= 2 && s[h - 1] == s[h - 2] && (pMask & 1)) ? 1 : 0;
                int dbl2 = ((cfg.morph_mask_bits & 32) && h >= 3 && s[h - 2] == s[h - 3] && (gMask & 1)) ? 1 : 0;
                morph_static = ((m_y1 & 1) ? 1 : 0) | ((m_e1 & 1) ? 2 : 0) | ((m_y2 & 1) ? 4 : 0) |
                               ((m_e2 & 1) ? 8 : 0) | (dbl1 << 4) | (dbl2 << 5);
            }

            int lcp1 = 0, lcp2 = 0, lcp3 = 0;
            string u_a, u_b0, u_b1;
            auto compute_static = [&]() {
                if (has_u) return;
                has_u = true;
                int on = (int)out_words.size();
                { int lim = min(h, (int)t_prev.size()); int i = 0; while (i < lim && s[i] == t_prev[i]) i++; lcp1 = i; }
                const string& z_a = (on >= 2) ? out_words[on - 2] : t_prev;
                const string& z_d = (on >= 3) ? out_words[on - 3] : t_prev;
                { int lim = min(h, (int)z_a.size()); int i = 0; while (i < lim && s[i] == z_a[i]) i++; lcp2 = i; }
                { int lim = min(h, (int)z_d.size()); int i = 0; while (i < lim && s[i] == z_d[i]) i++; lcp3 = i; }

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
                    for (int idx = st; idx < on; idx++) { if (idx > st) r.push_back(','); r += js_slice(out_words[idx], h, h + 3); }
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
                            for (size_t qi = 0; qi < sub.size(); qi++) { if (qi) r.push_back(','); r.push_back(sub[qi] == '0' ? '1' : '0'); }
                            str = r + "^" + U_str; break;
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
                        case 29: { string ws; for (size_t wi = 0; wi < w_anc.size(); wi++) { if (wi) ws.push_back(','); ws += to_string(w_anc[wi]); } str = ws + s1; break; }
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
                        // Wave 3 static contexts!
                        case 131: str = to_string(childSibOr) + "," + s2; break;
                        case 132: str = to_string(childSibOr) + "," + U_str; break;
                        case 135: str = to_string(pMask & 63) + "," + to_string(myMask & 63) + "," + s1; break;
                        case 221: str = to_string(vc_bits(xPhon, 8)) + s1; break;
                        case 230: str = to_string(vc_bits(xPhon, 10)) + s1; break;
                        case 231: str = to_string(vc_bits(xPhon, 8)) + s2; break;
                        case 232: str = to_string(vc_bits(xPhon, 10)) + s2; break;
                        case 233: str = to_string(vc_bits(xPhon, 6)) + s2; break;
                        case 234: str = js_slice(xPhon, -6) + s2; break;
                        case 235: str = to_string(vc_bits(xPhon, 8)) + s1 + "^" + U_str; break;
                        case 236: str = to_string(vc_bits(xPhon, 6)) + i_str; break;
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
                int somb = cfg.suf_3state ? getMatchBitV12(dOr, Fch, U, cIdx) : smb;
                int d_code = cfg.suf_3state ? (dMask ? (smb + somb) : 3) : smb;
                int srem = getRemV12(dMask, U);
                int sor = getMatchBitV12(eMask, Fch, U, cIdx);
                if (cfg.e_3state) sor = eMask ? (getMatchBitV12(prevSibMask, Fch, U, cIdx) + sor) : 3;
                int orem = getRemV12(eMask, U);
                int yor = getMatchBitV12(childSibOr, Fch, U, cIdx);
                if (cfg.y_3state) yor = childSibOr ? (getMatchBitV12(lastChildMask, Fch, U, cIdx) + yor) : 3;
                int yrem = getRemV12(childSibOr, U);

                uint32_t m_se = 0, m_ss = 0;
                int mbits = morph_static;
                if (need_morph) {
                    if (cfg.morph_mask_bits & 64) { auto it = l_map.find(s + 'e'); if (it != l_map.end()) m_se = it->second; }
                    if (cfg.morph_mask_bits & 128) { auto it = l_map.find(s + 's'); if (it != l_map.end()) m_ss = it->second; }
                    mbits |= ((m_se & 1) ? 64 : 0) | ((m_ss & 1) ? 128 : 0);
                }

                for (int pos : dyn_pos) {
                    int id = cfg.ctx_ids[pos];
                    string str;
                    switch (id) {
                        case 57:
                            if (!dMask) str = "0";
                            else if (cfg.suf_unmlen_cap > 0)
                                str = to_string(d_code) + "," + to_string(srem) + "," + to_string(min(aLen, 10)) + "," + to_string(min(h - aLen, cfg.suf_unmlen_cap));
                            else
                                str = to_string(d_code) + "," + to_string(srem) + "," + to_string(min(aLen, 10));
                            break;
                        case 76: str = to_string(sor) + "," + to_string(orem); break;
                        case 72: str = fMask ? (to_string(mb) + "," + M_pref + "," + to_string(mrem)) : "0"; break;
                        case 73: str = fMask ? (to_string(mb) + "," + M_pref + "," + s1) : "0"; break;
                        case 81: str = fMask ? (to_string(mb) + "," + M_pref + "," + to_string(mrem) + "," + to_string(min(fLen, 6))) : "0"; break;
                        case 84: str = fMask ? (to_string(mb) + "," + M_pref + "," + to_string(fMask & 63)) : "0"; break;
                        // Wave 3 dynamic contexts
                        case 99: str = to_string(yor) + "," + to_string(yrem); break;
                        case 102: str = to_string(m_y1 & 63) + "," + to_string(m_e1 & 63) + "," + s1; break;
                        case 104: str = to_string(mbits) + "," + i_str; break;
                        case 200: str = dMask ? (to_string(d_code) + "," + to_string(min(h - aLen, 4)) + "," + s1) : "0"; break;
                        case 202: str = dMask ? (to_string(d_code) + "," + s.substr(0, h - aLen) + "," + to_string(srem)) : "0"; break;
                        case 203: str = dMask ? (to_string(d_code) + "," + to_string(min(h - aLen, 3)) + "," + to_string(dMask & 63)) : "0"; break;
                    }
                    C_hashes[pos] = fnv_hash(to_string(50 + pos) + "^" + str);
                }

                string u0 = Fs + to_string(min(h, 9));
                for (int si = 0; si < n_sel; si++) {
                    int sid = cfg.sel_ids[si];
                    switch (sid) {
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
                        case 37:
                            if (!dMask) sel_strs[si] = Fs + "0";
                            else if (cfg.suf_unmlen_cap > 0)
                                sel_strs[si] = Fs + to_string(d_code) + "," + to_string(srem) + "," + to_string(min(aLen, cfg.suf_sel_alen)) + "," + to_string(min(h - aLen, cfg.suf_unmlen_cap));
                            else
                                sel_strs[si] = Fs + to_string(d_code) + "," + to_string(srem) + "," + to_string(min(aLen, cfg.suf_sel_alen));
                            break;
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
                        // Wave 3 new selectors!
                        case 102: sel_strs[si] = Fs + to_string(mbits) + "," + s1; break;
                        case 101: sel_strs[si] = g + to_string(mbits); break;
                        case 116: sel_strs[si] = g + to_string(childSibOr & 63); break;
                        case 119: sel_strs[si] = g + to_string(yor) + "," + to_string(yrem); break;
                        case 122: sel_strs[si] = Fs + to_string(childSibOr & 63) + "," + to_string(U); break;
                        case 208: sel_strs[si] = g + to_string(min(h, 6)) + s1; break;
                        case 213: sel_strs[si] = g + to_string(vc_bits(xPhon, 6)); break;
                        case 220: sel_strs[si] = g + to_string(vc_bits(xPhon, 4)) + s1; break;
                        case 230: sel_strs[si] = g + to_string(vc_bits(xPhon, 5)) + s1; break;
                        case 231: sel_strs[si] = g + to_string(vc_bits(xPhon, 6)) + s1; break;
                        case 232: sel_strs[si] = g + to_string(vc_bits(xPhon, 7)) + s1; break;
                        case 233: sel_strs[si] = g + to_string(vc_bits(xPhon, 4)) + s2; break;
                        case 234: sel_strs[si] = g + to_string(vc_bits(xPhon, 5)) + s2; break;
                        case 235: sel_strs[si] = g + js_slice(xPhon, -3) + s1; break;
                        case 236: sel_strs[si] = g + js_slice(xPhon, -4) + s1; break;
                        case 237: sel_strs[si] = Fs + to_string(vc_bits(xPhon, 6)) + s1; break;
                        case 238: sel_strs[si] = Fs + to_string(vc_bits(xPhon, 8)) + s1; break;
                        case 239: sel_strs[si] = g + js_slice(xPhon, -3); break;
                    }
                }
                eval_v(g, C_hashes, sel_strs, true_bit, u0);
            };

            const Node& nd = nodes[nid];
            bool e = false;
            if (!s.empty()) { callV("e0", nd.is_word); e = nd.is_word; }
            if (e) {
                myMask = 1; t_prev = s; w_anc.insert(w_anc.begin(), h); has_u = false; out_words.push_back(s);
            }
            r_idx = (int)out_words.size();

            if (s.empty()) {
                uint32_t sOr = 0, pS = 0;
                for (auto& pr : nd.ch) {
                    string cs(1, pr.first);
                    pS = dfs(pr.second, cs, w_anc, 0, 0, sOr, pS, toPhon(cs));
                    sOr = pS; // matches v12l root loop: u=F(..., u, ...)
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
                lastChildMask = dfs(ch_nid, s + ch_c, w_anc, myMask, pMask, childSibOr, lastChildMask, nx);
                childSibOr |= lastChildMask;
                U = r_ch; has_u = false; k++;
            }

            if (h >= 1) {
                l_map[s] = myMask;
                int maxL = min(h, cfg.suf_max_len);
                for (int L = maxL; L >= cfg.suf_min_len; L--) {
                    string sub = s.substr(h - L);
                    m_map[sub] = myMask;
                    if (cfg.suf_3state) mor_map[sub] |= myMask;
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

Config base_w2() {
    // Wave 1 + m_unmlen3 = 77,388.04 (still 48 ctx / 25 sel!)
    Config c;
    c.name = "w2_base";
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
    string mode = argc > 1 ? argv[1] : "wave3a";
    int threads = argc > 2 ? atoi(argv[2]) : 3;

    if (mode == "wave3a") {
        Config b = base_w2();
        vector<Config> jobs;
        auto add = [&](string nm, function<void(Config&)> fn) { Config c = b; c.name = nm; fn(c); jobs.push_back(c); };
        add("w2_base_u3", [](Config&){});
        // 1. m_unmlen cap & m_minlen2 & extra d ctx
        add("unmlen_cap2", [](Config& c){ c.suf_unmlen_cap = 2; });
        add("unmlen_cap4", [](Config& c){ c.suf_unmlen_cap = 4; });
        add("unmlen_cap5", [](Config& c){ c.suf_unmlen_cap = 5; });
        add("unmlen_cap3_min2", [](Config& c){ c.suf_min_len = 2; });
        add("unmlen_cap4_min2", [](Config& c){ c.suf_unmlen_cap = 4; c.suf_min_len = 2; });
        add("e_3state", [](Config& c){ c.e_3state = 1; });
        // 2. Deep dive on vc+s1 & phonetic+s1 selectors & contexts!
        add("+sel220_vc4s1", [](Config& c){ c.sel_ids.push_back(220); });
        add("+sel220_vc4s1_pl", [](Config& c){ c.vc_preserve_len = 1; c.sel_ids.push_back(220); });
        add("+sel230_vc5s1", [](Config& c){ c.sel_ids.push_back(230); });
        add("+sel230_vc5s1_pl", [](Config& c){ c.vc_preserve_len = 1; c.sel_ids.push_back(230); });
        add("+sel231_vc6s1", [](Config& c){ c.sel_ids.push_back(231); });
        add("+sel231_vc6s1_pl", [](Config& c){ c.vc_preserve_len = 1; c.sel_ids.push_back(231); });
        add("+sel232_vc7s1", [](Config& c){ c.sel_ids.push_back(232); });
        add("+sel233_vc4s2", [](Config& c){ c.sel_ids.push_back(233); });
        add("+sel234_vc5s2", [](Config& c){ c.sel_ids.push_back(234); });
        add("+sel235_x3s1", [](Config& c){ c.sel_ids.push_back(235); });
        add("+sel236_x4s1", [](Config& c){ c.sel_ids.push_back(236); });
        add("+sel237_F_vc6s1", [](Config& c){ c.sel_ids.push_back(237); });
        add("+sel238_F_vc8s1", [](Config& c){ c.sel_ids.push_back(238); });
        add("+sel239_y_x3", [](Config& c){ c.sel_ids.push_back(239); });
        add("+ctx221_vc8s1", [](Config& c){ c.ctx_ids.push_back(221); });
        add("+ctx221_vc8s1_pl", [](Config& c){ c.vc_preserve_len = 1; c.ctx_ids.push_back(221); });
        add("+ctx230_vc10s1", [](Config& c){ c.ctx_ids.push_back(230); });
        add("+ctx231_vc8s2", [](Config& c){ c.ctx_ids.push_back(231); });
        add("+ctx232_vc10s2", [](Config& c){ c.ctx_ids.push_back(232); });
        add("+ctx233_vc6s2", [](Config& c){ c.ctx_ids.push_back(233); });
        add("+ctx234_x6s2", [](Config& c){ c.ctx_ids.push_back(234); });
        add("+ctx235_vc8s1U", [](Config& c){ c.ctx_ids.push_back(235); });
        add("+ctx236_vc6i", [](Config& c){ c.ctx_ids.push_back(236); });
        // 3. childSibOr y + 3state
        add("+y_sel119_ctx99", [](Config& c){ c.sel_ids.push_back(119); c.ctx_ids.push_back(99); });
        add("+y_sel119_3st", [](Config& c){ c.y_3state = 1; c.sel_ids.push_back(119); c.ctx_ids.push_back(99); });
        add("+y_119_116_99", [](Config& c){ c.sel_ids.push_back(119); c.sel_ids.push_back(116); c.ctx_ids.push_back(99); });
        add("+y_119_122_99", [](Config& c){ c.sel_ids.push_back(119); c.sel_ids.push_back(122); c.ctx_ids.push_back(99); });
        // 4. STACKING THE MEGA WINNERS!
        add("STACK_A_vc_y", [](Config& c){
            c.suf_min_len = 2;
            c.ctx_ids.push_back(221); c.ctx_ids.push_back(99);
            c.sel_ids.push_back(220); c.sel_ids.push_back(119);
        });
        add("STACK_B_vc_y_morph", [](Config& c){
            c.suf_min_len = 2;
            c.ctx_ids.push_back(221); c.ctx_ids.push_back(99); c.ctx_ids.push_back(104);
            c.sel_ids.push_back(220); c.sel_ids.push_back(119); c.sel_ids.push_back(102);
        });
        add("STACK_B_morph_no_se", [](Config& c){
            c.suf_min_len = 2;
            c.morph_mask_bits = 63; // y1,e1,y2,e2,dbl1,dbl2 ONLY (no s+'e')
            c.ctx_ids.push_back(221); c.ctx_ids.push_back(99); c.ctx_ids.push_back(104);
            c.sel_ids.push_back(220); c.sel_ids.push_back(119); c.sel_ids.push_back(102);
        });
        add("STACK_B_morph_ye1", [](Config& c){
            c.suf_min_len = 2;
            c.morph_mask_bits = 3; // ONLY y1, e1!
            c.ctx_ids.push_back(221); c.ctx_ids.push_back(99); c.ctx_ids.push_back(104);
            c.sel_ids.push_back(220); c.sel_ids.push_back(119); c.sel_ids.push_back(102);
        });
        add("STACK_B_morph_ye12", [](Config& c){
            c.suf_min_len = 2;
            c.morph_mask_bits = 15; // y1, e1, y2, e2
            c.ctx_ids.push_back(221); c.ctx_ids.push_back(99); c.ctx_ids.push_back(104);
            c.sel_ids.push_back(220); c.sel_ids.push_back(119); c.sel_ids.push_back(102);
        });
        add("STACK_B_morph_all8", [](Config& c){
            c.suf_min_len = 2;
            c.morph_mask_bits = 255; // includes s+'s' too!
            c.ctx_ids.push_back(221); c.ctx_ids.push_back(99); c.ctx_ids.push_back(104);
            c.sel_ids.push_back(220); c.sel_ids.push_back(119); c.sel_ids.push_back(102);
        });
        add("STACK_C_rich", [](Config& c){
            c.suf_min_len = 2;
            c.ctx_ids.push_back(221); c.ctx_ids.push_back(99); c.ctx_ids.push_back(104); c.ctx_ids.push_back(132);
            c.sel_ids.push_back(231); c.sel_ids.push_back(119); c.sel_ids.push_back(116); c.sel_ids.push_back(102); c.sel_ids.push_back(208);
            c.lr_base = 1900.f; c.lr_step = 36.f; c.lr_floor = 1.f/24000.f; c.w_init = -0.0011f;
        });

        auto t0 = chrono::steady_clock::now();
        auto res = eval_batch(wd, jobs, threads);
        printf("wave3a (%zu jobs) done in %.1f s\n", jobs.size(),
               chrono::duration<double>(chrono::steady_clock::now() - t0).count());
        for (size_t i = 0; i < jobs.size(); i++) {
            printf("  %-22s -> %8.2f (%+7.2f vs w2, %+7.2f vs v12l)  wkeys=%zu (d=%+zd)\n",
                   jobs[i].name.c_str(), res[i].ideal144, res[i].ideal144 - res[0].ideal144,
                   res[i].ideal144 - 77566.33,
                   res[i].total_wkeys, (ssize_t)res[i].total_wkeys - (ssize_t)res[0].total_wkeys);
        }
    }
    return 0;
}
