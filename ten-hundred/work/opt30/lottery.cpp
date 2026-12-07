#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <mutex>
#include <queue>
#include <random>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>
using namespace std;

static unordered_set<string> WSET, PSET;
void load_words() {
  ifstream f("ten-hundred/ten-hundred.txt");
  string w;
  while (f >> w) {
    WSET.insert(w);
    for (size_t i = 0; i <= w.size(); i++) PSET.insert(w.substr(0, i));
  }
}

static inline string sl(const string& s, int j) {
  return (int)s.size() <= j ? s : s.substr(s.size() - j);
}

static string to_utf8_cp(const vector<uint32_t>& cps) {
  string out; out.reserve(cps.size() * 2);
  for (uint32_t c : cps) {
    if (c < 0x80) out.push_back((char)c);
    else if (c < 0x800) {
      out.push_back((char)(0xC0 | (c >> 6)));
      out.push_back((char)(0x80 | (c & 0x3F)));
    } else if (c < 0x10000) {
      out.push_back((char)(0xE0 | (c >> 12)));
      out.push_back((char)(0x80 | ((c >> 6) & 0x3F)));
      out.push_back((char)(0x80 | (c & 0x3F)));
    } else {
      out.push_back((char)(0xF0 | (c >> 18)));
      out.push_back((char)(0x80 | ((c >> 12) & 0x3F)));
      out.push_back((char)(0x80 | ((c >> 6) & 0x3F)));
      out.push_back((char)(0x80 | (c & 0x3F)));
    }
  }
  return out;
}

static inline int c3_from_digs(int d0, int d1, int d2) {
  return ((d2 + 1) * 142 + d1 + 1) * 142 + d0 + 1 - 15;
}

static inline bool has_surrogate_pair(const uint8_t* V, int n) {
  for (int i = 0; i + 6 <= n; i++) {
    if (V[i + 2] == 1 && V[i + 5] == 1) {
      int c1 = c3_from_digs(V[i], V[i + 1], 1);
      if (c1 >= 55296 && c1 <= 56319) {
        int c2 = c3_from_digs(V[i + 3], V[i + 4], 1);
        if (c2 >= 56320 && c2 <= 57343) return true;
      }
    }
  }
  return false;
}

// Exact shortest-path UTF-8 DP packer (1B / 2B / 3B / 4B surrogate pairs, avoiding */ and trailing *)
int dp_pack_base142(const uint8_t* V, int n, int max_bytes, vector<uint32_t>& out_cps) {
  if (n > max_bytes && !has_surrogate_pair(V, n)) return max_bytes + 1;

  constexpr int INF = 1000000;
  int dp0[2050], dp1[2050];
  int par0[2050], par1[2050];
  for (int i = 0; i <= n; i++) { dp0[i] = dp1[i] = INF; }
  dp0[0] = 0;

  for (int i = 0; i < n; i++) {
    int c0 = dp0[i], c1 = dp1[i];
    if (c0 > max_bytes && c1 > max_bytes) continue;

    if (V[i] >= 14) {
      int ch = V[i] - 14;
      bool is_star = (ch == '*');
      bool is_slash = (ch == '/');
      if (c0 + 1 <= max_bytes) {
        int& dst = is_star ? dp1[i + 1] : dp0[i + 1];
        int& pdst = is_star ? par1[i + 1] : par0[i + 1];
        if (c0 + 1 < dst) { dst = c0 + 1; pdst = (1 << 1) | 0; }
      }
      if (!is_slash && c1 + 1 <= max_bytes) {
        int& dst = is_star ? dp1[i + 1] : dp0[i + 1];
        int& pdst = is_star ? par1[i + 1] : par0[i + 1];
        if (c1 + 1 < dst) { dst = c1 + 1; pdst = (1 << 1) | 1; }
      }
    }

    int best_prev = (c0 <= c1) ? c0 : c1;
    int prev_st = (c0 <= c1) ? 0 : 1;

    if (i + 2 <= n) {
      int ch = 142 * V[i + 1] + V[i] + 128;
      int cost = (ch <= 2047) ? 2 : 3;
      if (best_prev + cost < dp0[i + 2] && best_prev + cost <= max_bytes) {
        dp0[i + 2] = best_prev + cost;
        par0[i + 2] = (2 << 1) | prev_st;
      }
    }

    if (i + 3 <= n && V[i + 2] <= 2) {
      int ch = c3_from_digs(V[i], V[i + 1], V[i + 2]);
      if (ch >= 2048 && ch <= 65535 && !(ch >= 55296 && ch <= 57343)) {
        if (best_prev + 3 < dp0[i + 3] && best_prev + 3 <= max_bytes) {
          dp0[i + 3] = best_prev + 3;
          par0[i + 3] = (3 << 1) | prev_st;
        }
      }
    }

    if (i + 6 <= n && V[i + 2] == 1 && V[i + 5] == 1) {
      int hi = c3_from_digs(V[i], V[i + 1], 1);
      if (hi >= 55296 && hi <= 56319) {
        int lo = c3_from_digs(V[i + 3], V[i + 4], 1);
        if (lo >= 56320 && lo <= 57343) {
          if (best_prev + 4 < dp0[i + 6] && best_prev + 4 <= max_bytes) {
            dp0[i + 6] = best_prev + 4;
            par0[i + 6] = (6 << 1) | prev_st;
          }
        }
      }
    }
  }

  if (dp0[n] > max_bytes) return max_bytes + 1;

  out_cps.clear();
  int cur = n, st = 0;
  while (cur > 0) {
    int p = (st == 0) ? par0[cur] : par1[cur];
    int step = p >> 1;
    int pst = p & 1;
    int start = cur - step;
    if (step == 1) out_cps.push_back((uint32_t)(V[start] - 14));
    else if (step == 2) out_cps.push_back((uint32_t)(142 * V[start + 1] + V[start] + 128));
    else if (step == 3) out_cps.push_back((uint32_t)c3_from_digs(V[start], V[start + 1], V[start + 2]));
    else {
      uint32_t hi = (uint32_t)c3_from_digs(V[start], V[start + 1], 1);
      uint32_t lo = (uint32_t)c3_from_digs(V[start + 3], V[start + 4], 1);
      out_cps.push_back(0x10000 + ((hi - 0xD800) << 10) + (lo - 0xDC00));
    }
    cur = start; st = pst;
  }
  reverse(out_cps.begin(), out_cps.end());
  return dp0[n];
}

static const string SAFE_T = "EGHIJKLMNOPSTUVWYZadefgknopqruwx_";
static bool is_safe_t_digit[142];
static char digit_to_char[142];

void init_safe_digits() {
  memset(is_safe_t_digit, 0, sizeof(is_safe_t_digit));
  memset(digit_to_char, 0, sizeof(digit_to_char));
  for (char ch : SAFE_T) {
    int d = (int)(unsigned char)ch + 14;
    if (d >= 0 && d < 142) { is_safe_t_digit[d] = true; digit_to_char[d] = ch; }
  }
}

struct Event { uint8_t type; int arg; };
struct Row { int wid[8]; double c0c1[8]; double st[8]; uint8_t bit; };

struct BaseTrace {
  vector<Row> rows;
  vector<uint8_t> bits;
  int nk = 0;
  int wmap[2][4][2][2];
  struct RowMeta { uint8_t ty; uint8_t wid_by_oi_vi[4][2]; };
  vector<RowMeta> meta;
};

BaseTrace build_base_trace(const string& alpha, const string& u0, bool use_aj, int vcut = 5) {
  BaseTrace bt;
  unordered_map<string, pair<double, double>> counts;
  counts.reserve(100000);
  memset(bt.wmap, -1, sizeof(bt.wmap));
  bt.rows.reserve(22000); bt.meta.reserve(22000);
  static const int CANON_J[4] = {6, 1, 3, 2};
  static const string CANON_JS[4] = {"6", "1", "3", "2"};

  auto decide = [&](int D, const string& s, const string& u, double z, int bit) {
    Row row; row.bit = bit;
    BaseTrace::RowMeta rm; rm.ty = (D < 0 ? 1 : 0);
    pair<double, double>* used[8];
    int idx = 0;
    string ds = to_string(D);
    for (int oi = 0; oi < 4; oi++) {
      int j = CANON_J[oi];
      for (int vi = 0; vi < 2; vi++) {
        const string& v = (vi == 0 ? s : u);
        bool v_lt_s = (v < s);
        bool nv = use_aj ? (j >= (int)u.size()) : (j >= (int)v.size());
        string ck = sl(v, j) + CANON_JS[oi] + ds;
        auto it = counts.find(ck);
        pair<double, double>* ptr = (it == counts.end()) ? &(counts[ck] = {z, z / 3.0}) : &it->second;
        used[idx] = ptr;
        double ratio = ptr->first / ptr->second;
        row.c0c1[idx] = ratio;
        row.st[idx] = log(ratio);
        int& wid = bt.wmap[rm.ty][oi][v_lt_s ? 1 : 0][nv ? 1 : 0];
        if (wid < 0) wid = bt.nk++;
        row.wid[idx] = wid;
        rm.wid_by_oi_vi[oi][vi] = (uint8_t)wid;
        idx++;
      }
    }
    for (int i = 0; i < 8; i++) (bit ? used[i]->second : used[i]->first) += z;
    bt.rows.push_back(row);
    bt.meta.push_back(rm);
  };

  struct Node { string s, u; double z; };
  queue<Node> q;
  q.push({"", u0, 8.0});
  while (!q.empty()) {
    auto cur = q.front(); q.pop();
    for (int l = 0; l <= 26; l++) {
      int bl = (l == 0) ? (WSET.count(cur.s) > 0 ? 1 : 0) : (PSET.count(cur.s + alpha[l - 1]) > 0 ? 1 : 0);
      decide(l, cur.s, cur.u, cur.z, bl);
      if (!bl) continue;
      if (l) q.push({cur.s + alpha[l - 1], cur.u + (l > vcut ? "1" : "0"), cur.z * 2.0});
      int hm = 0; for (int k = l; k < 26; k++) if (PSET.count(cur.s + alpha[k])) { hm = 1; break; }
      decide((~l) >> 3, cur.s, cur.u, cur.z, hm);
      if (!hm) break;
    }
  }
  bt.bits.resize(bt.rows.size());
  for (size_t i = 0; i < bt.rows.size(); i++) bt.bits[i] = bt.rows[i].bit;
  return bt;
}

struct PermTrace {
  array<int, 4> orders;
  bool flip;
  bool swap_sa;
  int tail_fixed[16];
  int max_tl;
  string name;
  vector<Event> head_evs;
  int tail_start_row;
  int first_wid;
};

PermTrace build_perm_trace(const BaseTrace& bt, array<int, 4> perm_canon_idx, array<int, 4> orders, bool flip, bool swap_sa, const string& tail_tmpl, const string& name) {
  PermTrace pt;
  pt.orders = orders; pt.flip = flip; pt.swap_sa = swap_sa; pt.name = name;
  pt.max_tl = min(11, (int)tail_tmpl.size());
  for (int k = 0; k < pt.max_tl; k++) {
    pt.tail_fixed[k] = (tail_tmpl[k] == 't') ? -1 : ((int)(unsigned char)tail_tmpl[k] + 14);
  }
  bool wseen[64] = {};
  int seen_cnt = 0;
  vector<Event> evs; evs.reserve(2000);
  pt.first_wid = -1;
  auto push_rn = [&]() {
    if (!evs.empty() && evs.back().type == 0) evs.back().arg++;
    else evs.push_back({0, 1});
  };
  int nr = bt.meta.size();
  int last_row = 0;
  for (int r = 0; r < nr; r++) {
    const auto& rm = bt.meta[r];
    for (int p = 0; p < 4; p++) {
      int coi = perm_canon_idx[p];
      for (int vi_raw = 0; vi_raw < 2; vi_raw++) {
        int vi = swap_sa ? (1 - vi_raw) : vi_raw;
        push_rn();
        int w = rm.wid_by_oi_vi[coi][vi];
        if (!wseen[w]) {
          wseen[w] = true; seen_cnt++;
          if (pt.first_wid < 0) pt.first_wid = w;
          evs.push_back({1, w});
        }
      }
    }
    evs.push_back({2, r});
    last_row = r;
    if (seen_cnt == bt.nk) break;
  }
  pt.head_evs = std::move(evs);
  pt.tail_start_row = last_row + 1;
  return pt;
}

static inline double rl(int b, double z) {
  if (z > 30) return b ? z : 0.0;
  if (z < -30) return b ? 0.0 : -z;
  return b ? log1p(exp(z)) : log1p(exp(-z));
}

pair<vector<int>, double> fit_q8_2opt(const BaseTrace& bt, const vector<vector<pair<int, double>>>& wr) {
  double lv[8]; for (int m = 0; m < 8; m++) lv[m] = m / 7.0 - 0.5;
  int K = bt.nk, N = bt.rows.size();
  vector<double> w(K, 0.0), g(K), H(K * K);
  for (int it = 0; it < 12; it++) {
    fill(g.begin(), g.end(), 0.0); fill(H.begin(), H.end(), 0.0);
    for (int r = 0; r < N; r++) {
      const auto& row = bt.rows[r];
      double z = 0; for (int i = 0; i < 8; i++) z += w[row.wid[i]] * row.st[i];
      double s = 1.0 / (1.0 + exp(-z));
      double diff = row.bit ? s : s - 1.0;
      double wt = s * (1.0 - s);
      for (int i = 0; i < 8; i++) {
        int wi = row.wid[i]; double wsi = wt * row.st[i];
        g[wi] += diff * row.st[i];
        for (int j = 0; j < 8; j++) H[wi * K + row.wid[j]] += wsi * row.st[j];
      }
    }
    for (int i = 0; i < K; i++) H[i * K + i] += 1e-4;
    vector<double> A = H, rhs(K); for (int i = 0; i < K; i++) rhs[i] = -g[i];
    for (int i = 0; i < K; i++) {
      double piv = A[i * K + i];
      for (int j = i + 1; j < K; j++) {
        double f = A[j * K + i] / piv;
        for (int k = i; k < K; k++) A[j * K + k] -= f * A[i * K + k];
        rhs[j] -= f * rhs[i];
      }
    }
    vector<double> dw(K);
    for (int i = K - 1; i >= 0; i--) {
      double s = rhs[i]; for (int j = i + 1; j < K; j++) s -= A[i * K + j] * dw[j];
      dw[i] = s / A[i * K + i];
    }
    double mx = 0; for (int i = 0; i < K; i++) { w[i] += dw[i]; mx = max(mx, fabs(dw[i])); }
    if (mx < 1e-5) break;
  }

  vector<int> q_init(K);
  for (int i = 0; i < K; i++) {
    int bi = 0; double bdd = 1e9;
    for (int m = 0; m < 8; m++) if (fabs(w[i] - lv[m]) < bdd) { bdd = fabs(w[i] - lv[m]); bi = m; }
    q_init[i] = bi;
  }

  auto run_2opt = [&](vector<int> qi) -> pair<vector<int>, double> {
    vector<double> curz(N, 0.0);
    for (int k = 0; k < K; k++) for (auto& rx : wr[k]) curz[rx.first] += lv[qi[k]] * rx.second;
    double cur_loss = 0; for (int r = 0; r < N; r++) cur_loss += rl(bt.rows[r].bit, curz[r]);
    vector<double> tmpz = curz;
    for (int pass = 0; pass < 12; pass++) {
      bool chg = false;
      for (int k = 0; k < K; k++) {
        int bm = qi[k]; double bd = 0;
        for (int m = 0; m < 8; m++) {
          if (m == qi[k]) continue; double dw = lv[m] - lv[qi[k]], df = 0;
          for (auto& rx : wr[k]) df += rl(bt.rows[rx.first].bit, curz[rx.first] + dw * rx.second) - rl(bt.rows[rx.first].bit, curz[rx.first]);
          if (df < bd - 1e-10) { bd = df; bm = m; }
        }
        if (bm != qi[k]) {
          double dw = lv[bm] - lv[qi[k]];
          for (auto& rx : wr[k]) { curz[rx.first] += dw * rx.second; tmpz[rx.first] = curz[rx.first]; }
          qi[k] = bm; cur_loss += bd; chg = true;
        }
      }
      for (int k1 = 0; k1 < K; k1++) for (int k2 = k1 + 1; k2 < K; k2++) {
        int b1 = qi[k1], b2 = qi[k2]; double bd = 0;
        for (int d1 : {-1, 1}) {
          int m1 = qi[k1] + d1; if (m1 < 0 || m1 > 7) continue;
          double dw1 = lv[m1] - lv[qi[k1]];
          double base1 = 0;
          for (auto& rx : wr[k1]) {
            tmpz[rx.first] = curz[rx.first] + dw1 * rx.second;
            base1 += rl(bt.rows[rx.first].bit, tmpz[rx.first]) - rl(bt.rows[rx.first].bit, curz[rx.first]);
          }
          for (int d2 : {-1, 1}) {
            int m2 = qi[k2] + d2; if (m2 < 0 || m2 > 7) continue;
            double dw2 = lv[m2] - lv[qi[k2]], df2 = base1;
            for (auto& rx : wr[k2]) df2 += rl(bt.rows[rx.first].bit, tmpz[rx.first] + dw2 * rx.second) - rl(bt.rows[rx.first].bit, tmpz[rx.first]);
            if (df2 < bd - 1e-9) { bd = df2; b1 = m1; b2 = m2; }
          }
          for (auto& rx : wr[k1]) tmpz[rx.first] = curz[rx.first];
        }
        if (b1 != qi[k1] || b2 != qi[k2]) {
          double dw1 = lv[b1] - lv[qi[k1]], dw2 = lv[b2] - lv[qi[k2]];
          for (auto& rx : wr[k1]) { curz[rx.first] += dw1 * rx.second; tmpz[rx.first] = curz[rx.first]; }
          for (auto& rx : wr[k2]) { curz[rx.first] += dw2 * rx.second; tmpz[rx.first] = curz[rx.first]; }
          qi[k1] = b1; qi[k2] = b2; cur_loss += bd; chg = true;
        }
      }
      if (!chg) break;
    }
    return {qi, cur_loss / log(142.0)};
  };

  auto [bq, bc] = run_2opt(q_init);
  mt19937 rng(999);
  for (int rs = 0; rs < 6; rs++) {
    vector<int> q0 = bq;
    for (int i = 0; i < K; i++) if (rng() % 3 == 0) q0[i] = max(0, min(7, q0[i] + ((rng() & 1) ? 1 : -1)));
    auto [q2, c2] = run_2opt(q0);
    if (c2 < bc - 1e-6) { bc = c2; bq = q2; }
  }
  return {bq, bc};
}

struct EncRes {
  bool ok = false;
  int payload_bytes = 999999;
  int Dcnt = 0, tl = 0, pfx_len = 0;
  uint32_t Rfin = 0;
  char chT = 't';
  string payload_utf8;
};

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

bool find_packable_tail_dp(
    const uint8_t* intLo, const uint8_t* intHi, int D, int tl,
    const int* fixed, int max_bytes, vector<uint32_t>& out_cps, char& out_chT, int& out_bytes
) {
  int pfx = D - tl;
  auto cmp_arr = [&](const uint8_t* a, const uint8_t* b, int n) -> int {
    for (int i = 0; i < n; i++) if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
    return 0;
  };
  int c0 = cmp_arr(intLo, intHi, pfx);
  if (c0 > 0) return false;

  auto has_tail = [&](bool tLo, bool tHi, char& chT) -> bool {
    char foundT = 0;
    function<bool(int, bool, bool)> dfs = [&](int k, bool lo_b, bool hi_b) -> bool {
      if (k == tl) return !hi_b;
      int pos = pfx + k;
      int lo = lo_b ? intLo[pos] : 0;
      int hi = hi_b ? intHi[pos] : 141;
      if (lo > hi) return false;
      if (fixed[k] >= 0) {
        int d = fixed[k];
        if (d < lo || d > hi) return false;
        return dfs(k + 1, lo_b && (d == lo), hi_b && (d == hi));
      } else {
        for (int d = lo; d <= hi; d++) {
          if (!is_safe_t_digit[d]) continue;
          foundT = digit_to_char[d];
          if (dfs(k + 1, lo_b && (d == lo), hi_b && (d == hi))) return true;
        }
        return false;
      }
    };
    if (!dfs(0, tLo, tHi)) return false;
    chT = foundT ? foundT : 't';
    return true;
  };

  uint8_t cur_pfx[2048];
  memcpy(cur_pfx, intLo, pfx);
  for (int step = 0; step < 32; step++) {
    int cmp = cmp_arr(cur_pfx, intHi, pfx);
    if (cmp > 0) break;
    bool tLo = (step == 0);
    bool tHi = (cmp == 0);
    char chT = 't';
    if (has_tail(tLo, tHi, chT)) {
      int blen = dp_pack_base142(cur_pfx, pfx, max_bytes, out_cps);
      if (blen <= max_bytes) {
        out_chT = chT;
        out_bytes = blen;
        return true;
      }
    }
    if (cmp == 0) break;
    int carry = 1;
    for (int i = pfx - 1; i >= 0 && carry; i--) {
      int s = cur_pfx[i] + carry;
      cur_pfx[i] = (uint8_t)(s % 142);
      carry = s / 142;
    }
    if (carry > 0) break;
  }
  return false;
}

EncRes range_encode_perm(
    const BaseTrace& bt, const PermTrace& pt, const vector<int>& q_canon,
    const vector<double>& inv_tp1, const vector<double>& tp1,
    int TH, int max_payload_bytes, bool exact_div = false
) {
  EncRes res;
  int q0_enc = pt.flip ? q_canon[pt.first_wid] : (7 - q_canon[pt.first_wid]);
  if (q0_enc != 0) return res;

  constexpr int B = 142;
  uint8_t dg[2048];
  int D = 0;
  uint32_t R = 8;
  uint64_t L_hi = 0;

  const Event* evp = pt.head_evs.data();
  int nev = pt.head_evs.size();
  const uint8_t* bits = bt.bits.data();
  const double* itp1 = inv_tp1.data();
  const double* tp1p = tp1.data();

  for (int ei = 0; ei < nev; ei++) {
    uint8_t ty = evp[ei].type;
    if (ty == 0) {
      if ((int)R < TH) {
        int cnt = evp[ei].arg;
        do {
          uint64_t nR = (uint64_t)R * B;
          if (nR >= (1ULL << 31)) return res;
          R = (uint32_t)nR;
          dg[D++] = 0;
        } while (--cnt > 0 && (int)R < TH);
      }
    } else if (ty == 2) {
      int ridx = evp[ei].arg;
      uint32_t y = exact_div ? (uint32_t)(R / tp1p[ridx]) : (uint32_t)(R * itp1[ridx]);
      if (y < 1 || y >= R) return res;
      if (bits[ridx]) R = y;
      else { R -= y; add_carry(dg, D, y, L_hi); }
    } else {
      R >>= 3; if (R < 1) return res;
      int qv = pt.flip ? q_canon[evp[ei].arg] : (7 - q_canon[evp[ei].arg]);
      uint64_t add = (uint64_t)qv * R;
      if (add) add_carry(dg, D, add, L_hi);
    }
  }
  int tail_r = pt.tail_start_row;
  int nr = bt.rows.size();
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
  if (D - pt.max_tl > max_payload_bytes + 4) return res;

  uint8_t dg_end[2048];
  memcpy(dg_end, dg, D);
  uint64_t end_hi = L_hi;
  add_carry(dg_end, D, R, end_hi);
  if (end_hi > 0) return res;

  int min_tl = max(0, D - (max_payload_bytes + 2));
  vector<uint32_t> cps; cps.reserve(D);
  for (int tl = pt.max_tl; tl >= min_tl; tl--) {
    char chT = 't';
    int blen = 0;
    if (!find_packable_tail_dp(dg, dg_end, D, tl, pt.tail_fixed, max_payload_bytes, cps, chT, blen)) continue;
    if (!exact_div) return range_encode_perm(bt, pt, q_canon, inv_tp1, tp1, TH, max_payload_bytes, true);
    string utf8 = to_utf8_cp(cps);
    res.ok = true;
    res.payload_bytes = (int)utf8.size();
    res.Dcnt = D; res.tl = tl; res.pfx_len = D - tl; res.Rfin = R;
    res.chT = chT;
    res.payload_utf8 = std::move(utf8);
    return res;
  }
  return res;
}

string make_prog_ri8(const string& alpha, array<int,4> orders, bool flip, bool swap_sa, bool use_aj, char chT, int th, string u0, const string& payload) {
  string rest;
  for (int i = 1; i < 4; i++) {
    if (i > 1) rest += ",";
    if (orders[i] == 1) { rest.push_back(chT); rest += "=1"; }
    else rest += to_string(orders[i]);
  }
  string wexpr = flip ? "(X-(X%=R>>=3))/R/7-.5" : ".5-(X-(X%=R>>=3))/R/7";
  string th_s;
  if (th == 10000000) th_s = "1e7";
  else if (th % 1000000 == 0) th_s = to_string(th / 1000000) + "e6";
  else if (th % 100000 == 0) th_s = to_string(th / 100000) + "e5";
  else th_s = to_string(th / 10000) + "e4";
  string nv_s = use_aj ? "!A[j]" : "!v[j]";
  string sa_s = swap_sa ? "[A,$]" : "[$,A]";
  return "F=D=>[" + to_string(orders[0]) + ",/*" + payload + "*/" + rest + "].flatMap(j=>" + sa_s + ".map(v=>(c=F[c=v.slice(-j)+j+D]=F[c]||[z,z/3],R<" + th_s
    + "&&(R*=B=142,h=h/B|0||(F+0).charCodeAt(i++)+15,X=X*B+--h%B)," + string(1, chT)
    + "*=(c[0]/c[1])**(F[m=[D<0,j,v<$," + nv_s + "]]=F[m]||" + wexpr + "),c))).map(c=>c[+b]+=z,R=(b=X<(y=R/++"
    + string(1, chT) + "|0))?y:(X-=y,R-y))|b;for([$,A,z]of Q=[[X=h=\"\",\"" + u0
    + "\",R=i=8]])for(l=-1;F(++l)?F(~l>>3,l?Q.push([$+\"_" + alpha + "\"[l],A+ +(l>5),z*2]):console.log($)):1;);";
}

int main() {
  load_words();
  init_safe_digits();

  vector<string> alphas;
  ifstream fa("ten-hundred/work/opt30/top_alphas.txt");
  string al; double sc;
  while (fa >> al >> sc) alphas.push_back(al);
  if (alphas.empty()) {
    alphas = {
      "oeaiusrylhtnpgwcmkbdjvqfzx",
      "oeaiusrylhtnpwgcmkbdjvqfzx",
      "oeaiusrylhtnpgwcmkbdqvjfzx",
      "oeaiusrylhtnpgwcmbkdjvqfzx",
      "oeaiusrylhtpngwcmkbdjvqfzx",
      "oeaiusrylhtnpgwmckbdjvqfzx",
      "oeaiusrylhtnpgwcmkbdjvqfxz",
      "oeaiusrylhtpnwgcmkbdjvqfzx",
      "oeaiusrylhtnpgwckmbdjvqfzx",
      "oeaiusrylhtpngwcmkbdqvjfzx",
      "oeaiusrylhtpngwcmbkdjvqfzx",
      "oeaiusrylhtpngwmckbdjvqfzx",
      "oeaiusrylhtpngwcmkbdjvqfxz",
      "oeaiusrylhntpgwcmkbdjvqfzx",
      "oeiausrylhtnpgwcmkbdjvqfzx",
    };
  }
  int n_alpha = min(30, (int)alphas.size());

  vector<int> ths = {
    20000,30000,40000,50000,60000,70000,80000,90000,
    100000,200000,300000,400000,500000,600000,700000,800000,900000,
    1000000,2000000,3000000,4000000,5000000,6000000,7000000,8000000,9000000,10000000
  };

  struct ModelCfg { bool use_aj; string u0; };
  vector<ModelCfg> mcfgs = {
    {true,  "1"},
    {false, "1"},
    {true,  "3"},
  };

  struct Job { int ai; int mi; };
  vector<Job> jobs;
  for (int ai = 0; ai < n_alpha; ai++)
    for (int mi = 0; mi < (int)mcfgs.size(); mi++)
      jobs.push_back({ai, mi});

  atomic<int> global_best_payload(1447); // hunt <= 1446 (1861, 1860, ...)
  atomic<uint64_t> total_tested(0);
  mutex best_mtx;
  auto t_start = chrono::steady_clock::now();

  printf("BFS opt30 2-opt + Correlated Perturbations + 1B/2B/3B/4B-Surrogate DP (%zu jobs, %zu ths)\n", jobs.size(), ths.size());
  fflush(stdout);

  int nthr = max(1u, thread::hardware_concurrency());
  atomic<size_t> jidx(0);
  vector<thread> pool;
  for (int tid = 0; tid < nthr; tid++) {
    pool.emplace_back([&]() {
      vector<uint32_t> stamp(25000, 0);
      uint32_t cur_stamp = 0;
      vector<int> dirty; dirty.reserve(25000);

      while (true) {
        size_t ji = jidx.fetch_add(1);
        if (ji >= jobs.size()) break;
        const string& alpha = alphas[jobs[ji].ai];
        const ModelCfg& mc = mcfgs[jobs[ji].mi];

        auto bt = build_base_trace(alpha, mc.u0, mc.use_aj);
        int K = bt.nk, N = bt.rows.size();
        vector<vector<pair<int, double>>> wr(K);
        for (int r = 0; r < N; r++) {
          map<int, double> agg;
          for (int i = 0; i < 8; i++) agg[bt.rows[r].wid[i]] += bt.rows[r].st[i];
          for (auto& kv : agg) wr[kv.first].push_back({r, kv.second});
        }
        auto [qbase, bc] = fit_q8_2opt(bt, wr);
        if (bc > 1436.30) continue;

        vector<PermTrace> pts;
        for (bool sw : {false, true}) {
          pts.push_back(build_perm_trace(bt, {0,1,2,3}, {6,1,3,2}, true,  sw, "*/t=1,3,2].", "[6,t=1,3,2]"));
          pts.push_back(build_perm_trace(bt, {0,1,3,2}, {6,1,2,3}, true,  sw, "*/t=1,2,3].", "[6,t=1,2,3]"));
          pts.push_back(build_perm_trace(bt, {0,2,1,3}, {6,3,1,2}, true,  sw, "*/3,t=1,2].", "[6,3,t=1,2]"));
          pts.push_back(build_perm_trace(bt, {0,3,1,2}, {6,2,1,3}, true,  sw, "*/2,t=1,3].", "[6,2,t=1,3]"));
          if (!mc.use_aj) {
            pts.push_back(build_perm_trace(bt, {2,1,3,0}, {3,1,2,6}, false, sw, "*/t=1,2,6].", "[3,t=1,2,6]"));
            pts.push_back(build_perm_trace(bt, {2,1,0,3}, {3,1,6,2}, false, sw, "*/t=1,6,2].", "[3,t=1,6,2]"));
            pts.push_back(build_perm_trace(bt, {2,3,1,0}, {3,2,1,6}, false, sw, "*/2,t=1,6].", "[3,2,t=1,6]"));
            pts.push_back(build_perm_trace(bt, {2,0,1,3}, {3,6,1,2}, false, sw, "*/6,t=1,2].", "[3,6,t=1,2]"));
          }
        }

        double lv[8]; for (int m = 0; m < 8; m++) lv[m] = m / 7.0 - 0.5;
        double inv = 1.0 / log(142.0);
        vector<double> z0(N, 0.0);
        for (int k = 0; k < K; k++) for (auto& rx : wr[k]) z0[rx.first] += lv[qbase[k]] * rx.second;

        double dc_budget = max(0.30, 1436.35 - bc);
        struct Pert { double dc; vector<pair<int,int>> ch; };
        vector<Pert> perts, cheap1, cheap2;
        perts.push_back({0.0, {}});

        for (int k = 0; k < K; k++) {
          for (int m = 0; m < 8; m++) {
            if (m == qbase[k]) continue;
            double dw = lv[m] - lv[qbase[k]], df = 0;
            for (auto& rx : wr[k]) df += rl(bt.rows[rx.first].bit, z0[rx.first] + dw * rx.second) - rl(bt.rows[rx.first].bit, z0[rx.first]);
            double dc = df * inv;
            if (dc <= dc_budget) { perts.push_back({dc, {{k, m}}}); cheap1.push_back({dc, {{k, m}}}); }
          }
        }
        vector<double> tmpz = z0;
        for (int k1 = 0; k1 < K; k1++) for (int d1 : {-1, 1}) {
          int m1 = qbase[k1] + d1; if (m1 < 0 || m1 > 7) continue;
          double dw1 = lv[m1] - lv[qbase[k1]], base1 = 0;
          for (auto& rx : wr[k1]) {
            tmpz[rx.first] = z0[rx.first] + dw1 * rx.second;
            base1 += rl(bt.rows[rx.first].bit, tmpz[rx.first]) - rl(bt.rows[rx.first].bit, z0[rx.first]);
          }
          for (int k2 = k1 + 1; k2 < K; k2++) for (int d2 : {-1, 1}) {
            int m2 = qbase[k2] + d2; if (m2 < 0 || m2 > 7) continue;
            double dw2 = lv[m2] - lv[qbase[k2]], df2 = base1;
            for (auto& rx : wr[k2]) df2 += rl(bt.rows[rx.first].bit, tmpz[rx.first] + dw2 * rx.second) - rl(bt.rows[rx.first].bit, tmpz[rx.first]);
            double dc = df2 * inv;
            if (dc <= dc_budget) { perts.push_back({dc, {{k1, m1}, {k2, m2}}}); cheap2.push_back({dc, {{k1, m1}, {k2, m2}}}); }
          }
          for (auto& rx : wr[k1]) tmpz[rx.first] = z0[rx.first];
        }
        sort(cheap1.begin(), cheap1.end(), [](const Pert& a, const Pert& b){ return a.dc < b.dc; });
        sort(cheap2.begin(), cheap2.end(), [](const Pert& a, const Pert& b){ return a.dc < b.dc; });
        for (size_t i = 0; i < cheap2.size() && perts.size() < 2000; i++) {
          int a = cheap2[i].ch[0].first, b = cheap2[i].ch[1].first;
          for (size_t j = 0; j < cheap1.size() && perts.size() < 2000; j++) {
            int c = cheap1[j].ch[0].first;
            if (c == a || c == b) continue;
            if (cheap2[i].dc + cheap1[j].dc <= dc_budget + 0.08)
              perts.push_back({cheap2[i].dc + cheap1[j].dc, {cheap2[i].ch[0], cheap2[i].ch[1], cheap1[j].ch[0]}});
          }
        }
        for (size_t i = 0; i < min((size_t)40, cheap2.size()) && perts.size() < 2000; i++) {
          int a = cheap2[i].ch[0].first, b = cheap2[i].ch[1].first;
          for (size_t j = i + 1; j < min((size_t)40, cheap2.size()) && perts.size() < 2000; j++) {
            int c = cheap2[j].ch[0].first, d = cheap2[j].ch[1].first;
            if (c == a || c == b || d == a || d == b) continue;
            if (cheap2[i].dc + cheap2[j].dc <= dc_budget + 0.08)
              perts.push_back({cheap2[i].dc + cheap2[j].dc, {cheap2[i].ch[0], cheap2[i].ch[1], cheap2[j].ch[0], cheap2[j].ch[1]}});
          }
        }
        sort(perts.begin(), perts.end(), [](const Pert& a, const Pert& b){ return a.dc < b.dc; });
        if (perts.size() > 750) perts.resize(750);

        vector<double> tp1_base(N), inv_tp1_base(N);
        for (int r = 0; r < N; r++) {
          const auto& row = bt.rows[r];
          double t = 1.0;
          for (int i = 0; i < 8; i++) t *= pow(row.c0c1[i], lv[qbase[row.wid[i]]]);
          tp1_base[r] = 1.0 + t;
          inv_tp1_base[r] = 1.0 / tp1_base[r];
        }
        vector<double> tp1 = tp1_base, inv_tp1 = inv_tp1_base;
        vector<double> zcur = z0;
        vector<int> qcur = qbase;

        for (auto& pt_ch : perts) {
          cur_stamp++;
          dirty.clear();
          for (auto& [k, m] : pt_ch.ch) {
            qcur[k] = m;
            double dw = lv[m] - lv[qbase[k]];
            for (auto& rx : wr[k]) {
              int r = rx.first;
              zcur[r] += dw * rx.second;
              if (stamp[r] != cur_stamp) { stamp[r] = cur_stamp; dirty.push_back(r); }
            }
          }
          for (int r : dirty) {
            double t = exp(zcur[r]);
            tp1[r] = 1.0 + t;
            inv_tp1[r] = 1.0 / tp1[r];
          }
          int cur_max = global_best_payload.load(memory_order_relaxed) - 1;
          for (auto& perm : pts) {
            int q0_enc = perm.flip ? qcur[perm.first_wid] : (7 - qcur[perm.first_wid]);
            if (q0_enc != 0) continue;
            for (int TH : ths) {
              auto er = range_encode_perm(bt, perm, qcur, inv_tp1, tp1, TH, cur_max, false);
              total_tested.fetch_add(1, memory_order_relaxed);
              if (er.ok && er.payload_bytes <= cur_max) {
                vector<double> tp1_ex(N), inv_ex(N);
                for (int r = 0; r < N; r++) {
                  const auto& row = bt.rows[r];
                  double t = 1.0;
                  for (int i = 0; i < 8; i++) t *= pow(row.c0c1[i], lv[qcur[row.wid[i]]]);
                  tp1_ex[r] = 1.0 + t; inv_ex[r] = 1.0 / tp1_ex[r];
                }
                er = range_encode_perm(bt, perm, qcur, inv_ex, tp1_ex, TH, cur_max, true);
                if (er.ok && er.payload_bytes <= cur_max) {
                  lock_guard<mutex> lk(best_mtx);
                  if (er.payload_bytes < global_best_payload.load()) {
                    global_best_payload.store(er.payload_bytes);
                    cur_max = er.payload_bytes - 1;
                    string prog = make_prog_ri8(alpha, perm.orders, perm.flip, perm.swap_sa, mc.use_aj, er.chT, TH, mc.u0, er.payload_utf8);
                    int tot = (int)prog.size();
                    char fn[128]; snprintf(fn, 128, "ten-hundred/work/opt30/best_%d.js", tot);
                    ofstream fout(fn, ios::binary); fout << prog; fout.close();
                    double el = chrono::duration<double>(chrono::steady_clock::now() - t_start).count();
                    printf("  >>> NEW BEST! total=%d (code=%d + payload=%d [pfx=%d, diff=%+d], D=%d, tl=%d, Rfin=%u, th=%d, bc+dc=%.3f, t=%c, %s u%s %s %s, ord=%s) [%.1fs, %llu tests]\n",
                           tot, tot - er.payload_bytes, er.payload_bytes, er.pfx_len, er.payload_bytes - er.pfx_len,
                           er.Dcnt, er.tl, er.Rfin, TH, bc + pt_ch.dc, er.chT,
                           mc.use_aj ? "!A" : "!v", mc.u0.c_str(), perm.swap_sa ? "[A,$]" : "[$,A]", perm.name.c_str(), alpha.c_str(),
                           el, (unsigned long long)total_tested.load());
                    fflush(stdout);
                  }
                }
              }
            }
          }
          for (int r : dirty) { zcur[r] = z0[r]; tp1[r] = tp1_base[r]; inv_tp1[r] = inv_tp1_base[r]; }
          for (auto& [k, m] : pt_ch.ch) qcur[k] = qbase[k];
        }
      }
    });
  }
  for (auto& th : pool) th.join();
  double el = chrono::duration<double>(chrono::steady_clock::now() - t_start).count();
  printf("DONE: %llu encodings tested in %.1fs (%.0f/sec), best total=%d\n",
         (unsigned long long)total_tested.load(), el, total_tested.load() / max(0.01, el),
         415 + global_best_payload.load());
  return 0;
}
