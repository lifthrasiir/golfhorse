// Exact (string-keyed) replica of the pokemon u2 decoder model, for search.
// Mirrors JS: key = s.slice(L-j)+K+j, root L=undefined, u=undefined, j>L skip,
// duplicate cells bumped twice, weights "digs"[k+!K+(K<1)]/div-off.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>
#include <algorithm>
using namespace std;

static vector<string> utf8_chars(const string& s) {
  vector<string> out;
  for (size_t i = 0; i < s.size();) {
    unsigned char c = s[i];
    int len = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : 4;
    out.push_back(s.substr(i, len));
    i += len;
  }
  return out;
}

static vector<vector<string>> WORDS;  // each word as list of utf8 chars
static void load_words() {
  ifstream fin("/Users/senokay/Works/git/golfhorse/pokemon/pokemon.txt");
  string line;
  while (getline(fin, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.empty()) continue;
    WORDS.push_back(utf8_chars(line));
  }
}

// context tokens
enum { C_U = 100, C_NL = 101, C_TL = 102, C_UL = 103, C_UTL = 104, C_T = 105, C_B = 106, C_BU = 107 };  // u-OFF, -L, ~L ; 0..3 orders

struct Model {
  vector<string> alpha;  // 35 symbols, alpha[0] = "_" (word end)
  vector<int> ctx;       // context list in order
  string digs;           // weight digits
  double div = 7, off = .6;
  int vT = 7;            // vowel threshold l<vT
  int uOff = 20;
  double p0 = 2, p1 = 1, i0 = 1, i1 = 2;
  int utype = 0;
  double sse = 1, dec = 1;
  double ik0[3] = {1, 1, 1}, ik1[3] = {2, 2, 2};
  int mShift = 3;        // M key ~l>>mShift
  int oL = 0, oM = 1, oE = 2;  // digit offsets per kind
};

struct TNode { int child[35]; bool word = false; TNode() { memset(child, -1, sizeof child); } };

struct Evaluator {
  Model m;
  vector<TNode> trie;
  unordered_map<string, int> cells;
  vector<double> c0, c1;
  double bits;
  // initial-interval tracking
  double lo, hi;
  int ndec;
  vector<string> path;
  string sufs[4]; string EMPTY; string key;
  double wtab[3][16];
  vector<pair<int, double>> trace;  // optional: (b, t)
  bool keepTrace = false;
  int lastb = 0;
  vector<int> nTrace;
  bool stats = false; double kindBits[3] = {}, depthBits[3][16] = {}, symBits[35] = {}; long kindN[3] = {}, symN[35] = {};

  void build_trie() {
    trie.clear();
    trie.emplace_back();
    unordered_map<string, int> id;
    for (int i = 0; i < 35; i++) id[m.alpha[i]] = i;
    for (auto& w : WORDS) {
      int u = 0;
      for (auto& ch : w) {
        int c = id.at(ch);
        if (trie[u].child[c] < 0) { trie[u].child[c] = trie.size(); trie.emplace_back(); }
        u = trie[u].child[c];
      }
      trie[u].word = true;
    }
  }
  static const string& num(double x) {
    static string tab[200]; static bool init = false; static string nan_s = "NaN";
    if (!init) { for (int i = 0; i < 200; i++) tab[i] = to_string(i - 100); init = true; }
    if (std::isnan(x)) return nan_s;
    if (x != (int)x) { static string tmp; char buf[32]; snprintf(buf, sizeof buf, "%.17g", x); tmp = buf; return tmp; }
    return tab[(int)x + 100];
  }
  int cell(const string& k) {
    auto it = cells.find(k);
    if (it != cells.end()) return it->second;
    int id = c0.size();
    cells.emplace(k, id);
    c0.push_back(m.p0);
    c1.push_back(m.p1);
    return id;
  }
  // L: depth (-1 => undefined), u: (-1 => undefined)
  int dec(int L, int u, int K, int b) {
    int kind = K > 0 ? 0 : K < 0 ? 1 : 2;
    int ids[12], n = 0;
    double t = 1;
    const string& Ks = num(K);
    for (size_t k = 0; k < m.ctx.size(); k++) {
      int c = m.ctx[k];
      double j;
      if (c == C_U) j = u < 0 ? NAN : u - m.uOff;
      else if (c == C_NL) j = L < 0 ? NAN : -L;
      else if (c == C_TL) j = L < 0 ? -1 : ~L;
      else if (c == C_T) {
        int bk = (int)floor(log(t) * m.sse);
        key = "T"; key += Ks; key += to_string(bk);
        int id = cell(key); ids[n++] = id; t *= pow(c0[id] / c1[id], wtab[kind][k]); continue;
      }
      else if (c >= 200 && c < 210) {  // vowel-class-of-K context with order (c-200) suffix
        int q = c - 200; if (L >= 0 && q > L) continue;
        const string& suf = (L >= 0 && q >= 1) ? sufs[q] : EMPTY;
        key.assign(suf); key += "V"; key += (K > 0 ? (K < m.vT ? "a" : "c") : Ks); key += to_string(q);
        int id = cell(key); ids[n++] = id; t *= pow(c0[id] / c1[id], wtab[kind][k]); continue;
      }
      else if (c == C_B) j = lastb - 30;
      else if (c == C_BU) j = (u < 0 ? NAN : u - 20) - 4 * lastb;
      else if (c == C_UL) j = (u < 0 || L < 0) ? NAN : u / 4.0 - L;
      else if (c == C_UTL) j = u < 0 ? NAN : u / 4.0 + (L < 0 ? -1 : ~L);
      else j = c;
      if (L >= 0 && j > L) continue;
      const string& suf = (L >= 0 && j >= 1 && j <= 3 && j <= L) ? sufs[(int)j] : EMPTY;
      key.assign(suf); key += Ks; key += num(j);
      int id = cell(key);
      ids[n++] = id;
      t *= pow(c0[id] / c1[id], wtab[kind][k]);
    }
    double pr1 = 1 / (1 + t);
    double cb = -log2(b ? pr1 : 1 - pr1);
    bits += cb;
    if (stats) { kindBits[kind] += cb; kindN[kind]++; int LL = L < 0 ? 0 : min(L, 15); depthBits[kind][LL] += cb; if (K >= 0 && K < 35) symBits[K] += cb, symN[K]++; }
    if (ndec < 60) {
      double w = hi - lo;
      if (b) hi = lo + w * pr1; else lo = lo + w * pr1;
      ndec++;
    }
    lastb = b;
    if (keepTrace) { trace.push_back({b, 1 + t}); nTrace.push_back(n); }
    for (int q = 0; q < n; q++) { if (b) { c1[ids[q]] += m.ik1[kind]; c0[ids[q]] *= m.dec; } else { c0[ids[q]] += m.ik0[kind]; c1[ids[q]] *= m.dec; } }
    return b;
  }
  void F(int node, int L, int u) {
    string save[4];
    for (int q = 1; q <= 3; q++) {
      save[q] = sufs[q];
      sufs[q].clear();
      int n = path.size();
      for (int z = max(0, n - q); z < n; z++) sufs[q] += path[z];
    }
    for (int l = 0;; l++) {
      int b = l == 0 ? trie[node].word : trie[node].child[l] >= 0;
      if (dec(L, u, l, b)) {
        if (l) {
          path.push_back(m.alpha[l]);
          int v = l < m.vT, nu;
          if (m.utype == 0) nu = ((u < 0 ? 0 : 2 * u) & 2) | v;
          else if (m.utype == 2) nu = v;
          else if (m.utype == 3) nu = ((u < 0 ? 0 : 2 * u) & 6) | v;
          else nu = (u < 0 ? 0 : u) + v;
          F(trie[node].child[l], L < 0 ? 1 : L + 1, nu);
          path.pop_back();
        }
        int more = 0;
        for (int c = l + 1; c < 35; c++) if (trie[node].child[c] >= 0) { more = 1; break; }
        if (!dec(L, u, ~l >> m.mShift, more)) break;
      }
    }
    for (int q = 1; q <= 3; q++) sufs[q] = save[q];
  }
  bool fixedW = false;
  double run() {
    if (!fixedW) for (int k = 0; k < (int)m.ctx.size(); k++) {
      int offs[3] = {m.oL, m.oM, m.oE};
      for (int q = 0; q < 3; q++) wtab[q][k] = (m.digs[k + offs[q]] - '0') / m.div - m.off;
    }
    cells.clear(); c0.clear(); c1.clear();
    cells.reserve(1 << 17);
    bits = 0; lastb = 0; lo = 0; hi = 1; ndec = 0; path.clear(); trace.clear(); nTrace.clear();
    F(0, -1, -1);
    return bits / log2(142.0);
  }
};

static vector<int> parse_ctx(const string& s) {
  // comma separated: u,2,0,1,~,-,3
  vector<int> out; size_t i = 0;
  while (i < s.size()) {
    size_t e = s.find(',', i); if (e == string::npos) e = s.size();
    string t = s.substr(i, e - i);
    if (t == "u") out.push_back(C_U); else if (t == "uL") out.push_back(C_UL); else if (t == "u~") out.push_back(C_UTL); else if (t == "T") out.push_back(C_T); else if (t == "b") out.push_back(C_B); else if (t == "bu") out.push_back(C_BU); else if (t[0] == 'V') out.push_back(200 + stoi(t.substr(1))); else if (t == "-") out.push_back(C_NL); else if (t == "~") out.push_back(C_TL);
    else out.push_back(stoi(t));
    i = e + 1;
  }
  return out;
}
