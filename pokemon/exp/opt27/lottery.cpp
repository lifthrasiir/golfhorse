// Encoding lottery: random near-optimal models x thresholds x orBit x head,
// exact JS-semantics base-142 holed encoding + free-name tail matching.
// args: key=value: alpha= digs= ctx= div= off= secs= seed= margin= target= head=3|2|both
//       tail="*/s,L,u,l=-1,D=K" names="sLulDK" used="RiFsLulDKtjkcBhXby" code=394 maxtl=7
#include "ev27.h"
#include <map>
#include <random>
#include <chrono>
#include <functional>
#include <unordered_set>
unordered_set<string> seen;
map<string, string> A;
string g(const string& k, const string& d) { return A.count(k) ? A[k] : d; }

Evaluator E;
vector<int> nctx;  // contexts per decision
string tailStr, nameSet, freeIds;
int codeLen, target, maxTl;

// collect nctx: recompute by re-running with a hook: count non-skipped contexts
// We replicate the skip rule: L>=0 && j>L. Store via trace order.
struct Dec { int b; double t; int n; };
vector<Dec> trace;

void build_trace() {
  // run evaluator with trace; compute n per decision by replaying skip rule is complex,
  // so the evaluator records it (see ev27.h nTrace)
  E.keepTrace = true;
  E.run();
  trace.resize(E.trace.size());
  for (size_t i = 0; i < E.trace.size(); i++) trace[i] = {E.trace[i].first, E.trace[i].second, E.nTrace[i]};
}

static uint64_t P142[12];

struct Enc { vector<uint8_t> dg; int D; double R; bool ok; };
Enc encode(double th, int orBit, double R0) {
  Enc e; e.dg.reserve(2600); e.ok = false;
  double R = R0;
  for (auto& d : trace) {
    for (int q = 0; q < d.n; q++) if (R < th) {
      R *= 142; e.dg.push_back(0); if (R >= 2147483648.0) return e;
      int k = (int)e.dg.size() - 9;
      if (k >= 3 && e.dg[k] == 13 && e.dg[k - 1] > 73 && e.dg[k + 1] >= 14) return e;  // definite hole
    }
    int y = ((int32_t)(int64_t)(R / d.t)) | orBit;  // JS: R/t|orBit (R<2^31 so trunc ok)
    if (y < 1 || y >= R) return e;
    if (d.b) R = y;
    else {
      int carry = y; int idx = (int)e.dg.size() - 1;
      while (carry > 0 && idx >= 0) { int s = e.dg[idx] + carry; e.dg[idx] = s % 142; carry = s / 142; idx--; }
      if (carry > 0) return e;
      R -= y;
    }
  }
  e.D = e.dg.size(); e.R = R; e.ok = true;
  return e;
}

// check payload digits [st, en) parse & constraints; returns true if valid
bool payload_ok(const vector<uint8_t>& dg, int st, int en) {
  int prevChar = -1;  // char after current (we parse from end)
  int k = en - 1;
  bool last = true;
  while (k >= st) {
    int x = dg[k], c;
    if (x >= 14) { c = x - 14; k--; }
    else {
      if (k - 1 < st) return false;
      c = 1 + dg[k - 1] + 142 * (1 + x) - 15;
      if (c > 2047) return false;
      k -= 2;
    }
    if (last && (c == '*' || c == '/')) return false;
    last = false;
    if (c == '*' && prevChar == '/') return false;
    prevChar = c;
  }
  return true;
}

int main(int argc, char** argv) {
  load_words();
  for (int i = 1; i < argc; i++) { string s = argv[i]; auto e = s.find('='); A[s.substr(0, e)] = s.substr(e + 1); }
  P142[0] = 1; for (int i = 1; i < 12; i++) P142[i] = P142[i - 1] * 142;
  Model base;
  base.alpha = utf8_chars(g("alpha", "_oyiaeulrhntdsbkpfgmcwzxvqjé'.-♂ 2♀"));
  base.ctx = parse_ctx(g("ctx", "u,2,0,1,~,-,3"));
  base.digs = g("digs", "861757989");
  base.div = stod(g("div", "7")); base.off = stod(g("off", ".6"));
  base.utype = stoi(g("ut", "0")); base.mShift = stoi(g("ms", "3")); base.uOff = stoi(g("uoff", "20"));
  int secs = stoi(g("secs", "60")), seed = stoi(g("seed", "1"));
  double margin = stod(g("margin", "0.3"));
  target = stoi(g("target", "2254"));  // payload bytes target (<=)
  string headS = g("head", "both");
  tailStr = g("tail", "*/s,L,u,l=-1,D=K");
  nameSet = g("names", "sLulDK");
  string used = g("used", "RiFsLulDKtjkcBhXby");
  maxTl = stoi(g("maxtl", "7"));
  int pmin = stoi(g("pmin", "8"));
  int nOr = stoi(g("nor", "10"));  // perturb alphabet positions >= pmin
  for (char c : string("$ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_")) if (used.find(c) == string::npos) freeIds += c;
  vector<double> ths;
  for (int e = 3; e <= 7; e++) for (int m = 1; m <= 9; m++) ths.push_back(m * pow(10, e));
  vector<int> heads;
  if (headS == "both" || headS == "3") heads.push_back(3);
  if (headS == "both" || headS == "2" || headS == "all") heads.push_back(2);
  if (headS == "1" || headS == "all") heads.push_back(1);
  if (headS == "all") heads.push_back(3);

  E.m = base; E.build_trie(); E.keepTrace = true;
  double baseIdeal = E.run();
  fprintf(stderr, "base ideal %.4f lo %.6f\n", baseIdeal, E.lo);
  mt19937 rng(seed);
  vector<string> listA; size_t li = 0;
  if (A.count("list")) { ifstream f(A["list"]); string ln; while (getline(f, ln)) if (!ln.empty()) listA.push_back(ln); }
  { int part = stoi(g("part", "0")), parts = stoi(g("parts", "1")); vector<string> v; for (size_t q = 0; q < listA.size(); q++) if ((int)(q % parts) == part) v.push_back(listA[q]); listA = v; }
  auto t0 = chrono::steady_clock::now();
  long nModels = 0, nCfg = 0, nNoHole = 0;
  int bestBytes = 1 << 30;
  bool first = true;
  while (chrono::duration<double>(chrono::steady_clock::now() - t0).count() < secs) {
    Model m = base;
    if (!listA.empty()) { if (li >= listA.size()) break; m.alpha = utf8_chars(listA[li++]); first = false; }
    else if (!first) {
      int nm = 1 + rng() % 3;
      for (int q = 0; q < nm; q++) {
        int mv = rng() % 4;
        if (mv < 3) { int i = pmin + rng() % (35 - pmin), j = pmin + rng() % (35 - pmin); swap(m.alpha[i], m.alpha[j]); }
        else { int k = rng() % m.digs.size(); int d = m.digs[k] + (rng() % 2 ? 1 : -1); if (d >= '0' && d <= '9') m.digs[k] = d; }
      }
    }
    first = false;
    { string key = m.digs; for (auto& c : m.alpha) key += c; if (!seen.insert(key).second) continue; }
    E.m = m; E.build_trie();
    double ideal = E.run();
    if (ideal > baseIdeal + margin) continue;
    nModels++;
    double lo = E.lo;
    trace.resize(E.trace.size());
    for (size_t i = 0; i < E.trace.size(); i++) trace[i] = {E.trace[i].first, E.trace[i].second, E.nTrace[i]};
    for (int head : heads) {
      if (head == 3 && lo >= 1.0 / 3) continue;
      if (head == 2 && !(lo > 56.0 / 284 && lo < 57.0 / 284)) continue;
      if (head == 1 && !(lo > 8718.0 / 20164 && lo < 8719.0 / 20164)) continue;
      if (head != 3) { fprintf(stderr, "window head=%d ideal=%.4f lo=%.8f\n", head, ideal, lo); }
      for (int orBit = 0; orBit < nOr; orBit++) for (double th : ths) {
        Enc e = encode(th, orBit, head);
        nCfg++;
        if (!e.ok) continue;
        int st = head == 2 ? 1 : head == 1 ? 2 : 0;
        if (head == 2 && e.dg[0] != 56) continue;
        if (head == 1 && (e.dg[0] != 61 || e.dg[1] != 56)) continue;
        // quick: holes in prefix up to D-maxTl-2
        int D = e.D;
        // best possible bytes for this config
        if (D - st - maxTl > target) continue;
        // exact tail search: from largest tl down
        for (int tl = maxTl; tl >= 0; tl--) {
          int bytes = D - st - tl;
          if (bytes > target) break;
          uint64_t M = P142[tl];
          uint64_t low = 0;
          for (int k = D - tl; k < D; k++) low = low * 142 + e.dg[k];
          uint64_t R = (uint64_t)e.R;
          // DFS over tail chars
          bool found = false;
          string asg(256, 0); string usedNew;
          vector<pair<uint64_t, uint64_t>> ivs;
          if (low + R <= M) ivs.push_back({low, low + R}); else { ivs.push_back({low, M}); ivs.push_back({0, low + R - M}); }
          string chosen;
          function<void(int, uint64_t)> rec = [&](int i, uint64_t P) {
            if (found) return;
            int r = tl - i;
            uint64_t lo2 = P * P142[r], up2 = (P + 1) * P142[r];
            bool hit = false;
            for (auto& iv : ivs) if (lo2 < iv.second && up2 > iv.first) hit = true;
            if (!hit) return;
            if (i == tl) {
              uint64_t delta = (P + M - low) % M;
              vector<uint8_t> dg2 = e.dg;
              uint64_t carry = delta; int idx = D - 1;
              while (carry > 0 && idx >= 0) { uint64_t s = dg2[idx] + carry; dg2[idx] = s % 142; carry = s / 142; idx--; }
              if (carry > 0) return;
              if (head == 2 && dg2[0] != 56) return;
              if (head == 1 && (dg2[0] != 61 || dg2[1] != 56)) return;
              if (!payload_ok(dg2, st, D - tl)) return;
              found = true;
              chosen.clear();
              for (char nc : nameSet) if (asg[(unsigned char)nc]) { chosen += nc; chosen += asg[(unsigned char)nc]; }
              return;
            }
            char ch = tailStr[i];
            bool isName = nameSet.find(ch) != string::npos;
            if (!isName) { rec(i + 1, P * 142 + (unsigned char)ch + 14); return; }
            if (asg[(unsigned char)ch]) { rec(i + 1, P * 142 + (unsigned char)asg[(unsigned char)ch] + 14); return; }
            string cands = string(1, ch) + freeIds;
            for (char c : cands) {
              if (usedNew.find(c) != string::npos) continue;
              asg[(unsigned char)ch] = c; usedNew += c;
              rec(i + 1, P * 142 + (unsigned char)c + 14);
              usedNew.pop_back(); asg[(unsigned char)ch] = 0;
              if (found) return;
            }
          };
          if (tl > (int)tailStr.size()) continue;
          rec(0, 0);
          if (found) {
            nNoHole++;
            string a; for (auto& c : m.alpha) a += c;
            if (bytes <= bestBytes || bytes <= target) {
              bestBytes = min(bestBytes, bytes);
              printf("HIT bytes=%d ideal=%.4f head=%d th=%g orBit=%d tl=%d names=%s digs=%s alpha=%s\n",
                     bytes, ideal, head, th, orBit, tl, chosen.c_str(), m.digs.c_str(), a.c_str());
              fflush(stdout);
            }
            break;
          }
        }
      }
    }
  }
  fprintf(stderr, "models=%ld cfgs=%ld hits=%ld best=%d\n", nModels, nCfg, nNoHole, bestBytes);
}
