// Beam-search encoder for hash-and-print decoders of the form
//   for(w=e=i=V;e=H(e,`DATA`.charCodeAt(i/2));)w=<line test>?<digit>+w:[console.log(w)]
// The frame (loop alignment, hash, digit extraction, output direction) is set
// on the command line; see usage().  Output: the data string as UTF-8, with
// U+FFFD written as the single invalid byte 0xFF.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <thread>
#include <tuple>
#include <vector>

static const char *HEX[13] = {
    "77ff95a9033c674a35af2d95e4691f64f5a7b922a69b6b3d4cf2ec251d582a68",
    "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
    "800148acb3b3f4434321a3535fecb94ed833ba177707587ed134be05e8b640b0",
    "3884c27ed652f5c3d042eba5b19951d82897e215f1c80a42476f04a7f4f3b886",
    "620a9c0fd74fc416e679a475b6fdabbcb21654d1f027f98de5ec5c5377d9de9f",
    "cf85ce2fb5e61f98ac317603417f062518a270e7368ef1097363673176328406",
    "3f02d2d975740e68ef689134708cc18201c384c52f87163ecc9e14120e1afd51",
    "daa20671027ae772953dae4ea960b0085e6f963224f8444b2ed57991731c54d6",
    "29ba72dc76288baafaeabb04f14815393c9878fce35c4892b3cfd1afe3c72d9a",
    "27d3bcc522f36e27ce550bd4e08270c372d34c6687a5fc674de349b6fccb3fdb",
    "8640e9aa19063144c23ecaf1e2f05a49e656079dc67056de249303f4064234f3",
    "0d8bad5b2b2eabbb4c7af7ef4507bb8a9a4c32c28c1362821897ecae52fd8529",
    "9a4d06cde57b835741ef74c556de2dd2d2ea07e45d027b4e267c1c74c51ac9fb",
};
static uint8_t SEQ[13][64];

// ---- JS semantics -------------------------------------------------------

static double P16[40];

// e.toString(16)[k] as a digit 0..15, or -1 if it is not a hex digit.
// V8 prints the exact binary expansion for radix 16 (its rounding branch
// cannot fire for a power-of-two radix), so this is pure arithmetic.
static inline int digit_at(double e, int k) {
  uint64_t b;
  memcpy(&b, &e, 8);
  if (b >> 63) { if (k == 0) return -1; k--; b &= ~(1ULL << 63); }
  int be = (int)(b >> 52);
  if (be == 0x7ff) return -1;
  if (b == 0) return k == 0 ? 0 : -1;
  if (be == 0) {  // subnormal: fall back to arithmetic
    double ee; memcpy(&ee, &b, 8);
    double t0 = ee * P16[k - 2], t = ee * P16[k - 1];
    if (k < 2 || t0 == std::floor(t0)) return -1;
    return (int)std::fmod(std::floor(t), 16.0);
  }
  uint64_t M = (b & ((1ULL << 52) - 1)) | (1ULL << 52);
  int E = be - 1075;  // e = M * 2^E
  int top = be - 1023;  // floor(log2 e)
  int n = top >= 0 ? top / 4 + 1 : 1;
  int p;  // bit place of the digit's LSB
  if (k < n) p = 4 * (n - 1 - k);
  else {
    if (k == n) return -1;
    p = -4 * (k - n);
    int q1 = p + 4 - E;  // bits of M strictly below the previous digit
    if (q1 <= 0) return -1;
    if (q1 < 64 && (M & ((1ULL << q1) - 1)) == 0) return -1;
  }
  int q = p - E;
  if (q >= 0) return q >= 53 ? 0 : (int)(M >> q & 15);
  if (q <= -4) return 0;
  return (int)(M << -q & 15);
}

// Fast filter for digit_at(e, k): equal to it whenever digit_at(e, k) >= 0
// (otherwise anything).  SCALE[sign|exponent] = 16^s such that the digit is
// floor(|e| * 16^s) & 15, which is exact since scaling by 2^n is exact.
static double SCALE[4096];
static void build_scale(int k) {
  for (int b = 0; b < 4096; b++) {
    int be = b & 0x7ff, kk = b >> 11 ? k - 1 : k;
    int top = be - 1023, n = top >= 0 ? top / 4 + 1 : 1;
    int s = kk - n + (kk < n);
    SCALE[b] = be == 0 || be == 0x7ff || kk < 0 || kk == n ? 0 : std::ldexp(1.0, 4 * s);
  }
}
static inline int digit_fast(double e) {
  uint64_t b;
  memcpy(&b, &e, 8);
  double x = std::fabs(e) * SCALE[b >> 52];
  return x < 9e18 ? (int)((int64_t)x & 15) : 0;
}

static inline int32_t toint32(double x) {
  if (!(x == x) || std::isinf(x)) return 0;
  double t = std::trunc(x);
  double m = std::fmod(t, 4294967296.0);
  if (m < 0) m += 4294967296.0;
  uint32_t u = (uint32_t)m;
  return (int32_t)u;
}

// ---- frame ---------------------------------------------------------------

static int HASH = 0, DIGK = 12, FORM = 0, INITV = 1, FWD = 0, PERIOD = 65;
static int RO = -1, HO = -1, TO = -1;  // read/hash/test offsets of i (override FORM)
static double HK = 9.1;

static inline double hashf(double e, double c, double i) {
  switch (HASH) {
    case 0: return e += e / c;          // e+=e/X
    case 1: return e += c / e;          // e+=X/e
    case 2: return e = e / c + i;       // e=e/X+i
    case 3: return e = c / e + i;       // e=X/e+i
    case 4: return e = ~toint32(e) * HK + c;  // e=~e*K+X  (digit via &15)
    case 5: return e += e / c + i;      // e+=e/X+i
    case 6: return e = e / HK + c;      // e=e/K+X
    case 7: return e += e / (c + HK);
    case 8: return e = (e + c) / HK;
    case 9: return e = std::fmod(e * HK, 1.0) + c;
    case 10: return e /= c / i;         // e/=X/i
    case 11: return e *= i / c;         // e*=i/X
    case 12: return e *= c / i;         // e*=X/i
    case 13: return e = i - e / c;      // e=i-e/X
    case 14: return e = e / c - i;      // e=e/X-i
    case 15: return e = i / e + c;      // e=i/e+X
    case 16: return e = e / c + HK;     // e=e/X+K
    case 17: return e = i - c / e;      // e=i-X/e
    case 18: return e = c / e - i;      // e=X/e-i
    case 30: return e = i + e / c;      // e=i+e/X
    case 31: return e = i + c / e;      // e=i+X/e
    case 32: return e = c - e / i;      // e=X-e/i
    case 33: return e = c + e / i;      // e=X+e/i
    case 34: return e = HK - e / c;     // e=K-e/X
    case 36: return e = HK / e + c;     // e=K/e+X
    case 37: return e = c / e + HK;     // e=X/e+K
    case 38: return e = c / e - HK;     // e=X/e-K
    case 39: return e = HK - c / e;     // e=K-X/e
    case 40: return e = c - e / HK;     // e=X-e/K
    case 44: return e = e / c - HK;     // e=e/X-K
    case 45: return e = i / e - c;      // e=i/e-X
    case 46: return e = c - i / e;      // e=X-i/e
    case 47: return e = HK / e - c;     // e=K/e-X
    case 48: return e = c - HK / e;     // e=X-K/e
    case 49: return e -= c / e;         // e-=X/e
    case 22: return e += i / c;         // e+=i/X
    case 23: return e -= i / c;         // e-=i/X
    case 24: return e *= i / c;         // e*=i/X
    case 25: return e /= c / i;         // e/=X/i
    case 26: return e /= i / c;         // e/=i/X
    case 27: return e *= c / i;         // e*=X/i
    case 28: return e += c / i;         // e+=X/i
    case 29: return e -= c / i;         // e-=X/i
    case 51: return e -= e / c;         // e-=e/X
  }
  return 0;
}
// First-digit filter over class entries [z0, z1) (as doubles in cd): writes
// the indices whose digit_fast (or exact &15 digit) is in `allow` to buf.  Exact
// hashing keeps the result identical to running expand on every entry.
template <int H>
static size_t scan(const double *cd, size_t z0, size_t z1, double e, double i, uint32_t allow, uint32_t *buf) {
  size_t k = 0;
  for (size_t z = z0; z < z1; z++) {
    double c = cd[z], x = H == 13 ? i - e / c : hashf(e, c, i);
    int d = DIGK < 0 ? toint32(x) & 15 : digit_fast(x);
    buf[k] = (uint32_t)z;
    k += allow >> d & 1;
  }
  return k;
}

static inline int digitf(double e) {
  if (DIGK < 0) return toint32(e) & 15;
  return digit_at(e, DIGK);
}

enum { A_DIG, A_PRINT };
struct Act { int type, pos; double i; };
struct Step { std::vector<Act> acts; bool dead; };
static std::vector<Step> STEPS;

static void build_schedule() {
  // simulate the counter i symbolically
  std::vector<std::pair<int, Act>> its;  // (char index, action)
  int i = INITV, pos = (int)std::to_string(INITV).size(), prints = 0;
  if (pos != 1) { fprintf(stderr, "init must be one digit\n"); exit(1); }
  while (prints < 13) {
    int n, test;
    int ro = 0, ho = 0, to = 0;
    if (FORM == 0) to = 1;
    else if (FORM == 1) ro = ho = to = 1;
    if (RO >= 0) ro = RO;
    if (HO >= 0) ho = HO;
    if (TO >= 0) to = TO;
    n = i + ro; test = i + to;
    Act a;
    a.i = i + ho;
    i++;
    if (test % PERIOD) { a.type = A_DIG; a.pos = pos++; if (pos > 64) { fprintf(stderr, "line too long\n"); exit(1); } }
    else { if (pos != 64) { fprintf(stderr, "bad line length %d\n", pos); exit(1); } a.type = A_PRINT; a.pos = 0; pos = 0; prints++; }
    its.push_back({n / 2, a});
  }
  int len = its.back().first + 1;
  STEPS.assign(len, Step());
  for (auto &s : STEPS) s.dead = true;
  for (auto &p : its) { STEPS[p.first].acts.push_back(p.second); STEPS[p.first].dead = false; }
  for (int l = 0; l < 13; l++)
    for (int p = 0; p < 64; p++) {
      char ch = HEX[l][FWD ? p : 63 - p];
      SEQ[l][p] = ch <= '9' ? ch - '0' : ch - 'a' + 10;
    }
}

// ---- characters ----------------------------------------------------------

// CLS[1..3]: BMP chars by UTF-8 byte cost; CLS[4]: high surrogates (the
// whole 4-byte pair is charged here); CLS[0]: the free low surrogate after it.
static std::vector<uint32_t> CLS[5];
static std::vector<double> CLSD[5];  // CLS as doubles
static const uint16_t PEND = 1 << 15;  // mask bit: a low surrogate must follow
static void build_classes() {
  for (uint32_t c = 0; c < 128; c++)
    if (c != 13 && c != 92 && c != 96) CLS[1].push_back(c);
  CLS[1].push_back(0xFFFD);  // a lone 0xFF byte decodes to U+FFFD
  for (uint32_t c = 128; c < 2048; c++) CLS[2].push_back(c);
  for (uint32_t c = 2048; c < 65536; c++)
    if ((c < 0xD800 || c > 0xDFFF) && c != 0xFFFD) CLS[3].push_back(c);
  for (uint32_t c = 0xD800; c < 0xDC00; c++) CLS[4].push_back(c);
  for (uint32_t c = 0xDC00; c < 0xE000; c++) CLS[0].push_back(c);
  for (int k = 0; k < 5; k++)
    for (uint32_t c : CLS[k]) CLSD[k].push_back(c);
}

// ---- beam ----------------------------------------------------------------

struct St {
  double e;
  uint32_t parent, ch;
  uint16_t mask, cost;
  int8_t cur;
};

static int NTHREADS = 8;
static int KEEPMIN = 0;
static double MU = 0, OG = 2;
static size_t BEAM = 1 << 18;

static inline uint64_t mix64(uint64_t x) {
  x ^= x >> 33; x *= 0xff51afd7ed558ccdULL; x ^= x >> 33; x *= 0xc4ceb9fe1a85ec53ULL; x ^= x >> 33;
  return x;
}

// Apply step s with char c to parent p; push resulting children.
static inline void expand(const St &p, uint32_t c, const Step &s, uint32_t pidx, uint16_t cost,
                          std::vector<St> &out) {
  double cd = c;
  // iterative DFS over line choices at pos 0
  struct Fr { size_t a; double e; uint16_t mask; int8_t cur; };
  Fr stack[16];
  int sp = 0;
  uint16_t m0 = (p.mask & ~PEND) | (c >= 0xD800 && c < 0xDC00 ? PEND : 0);
  stack[sp++] = {0, p.e, m0, p.cur};
  while (sp) {
    Fr f = stack[--sp];
    bool ok = true;
    for (; f.a < s.acts.size(); f.a++) {
      const Act &a = s.acts[f.a];
      f.e = hashf(f.e, cd, a.i);
      if (!(f.e == f.e)) { ok = false; break; }
      if (a.type == A_PRINT) { f.cur = -1; continue; }
      // digit_fast agrees with digit_at whenever the latter is a digit
      if (DIGK >= 0 && a.pos && digit_fast(f.e) != SEQ[f.cur][a.pos]) { ok = false; break; }
      int d = digitf(f.e);
      if (d < 0) { ok = false; break; }
      if (a.pos == 0) {
        bool any = false;
        Fr base = f;
        for (int l = 0; l < 13; l++)
          if (!(f.mask >> l & 1) && SEQ[l][0] == d) {
            if (!any) { any = true; f.cur = l; f.mask = base.mask | 1 << l; }
            else { Fr g = base; g.cur = l; g.mask = base.mask | 1 << l; g.a = f.a + 1; stack[sp++] = g; }
          }
        if (!any) { ok = false; break; }
      } else if (SEQ[f.cur][a.pos] != d) { ok = false; break; }
    }
    if (ok) out.push_back({f.e, pidx, c, f.mask, cost, f.cur});
  }
}

int main(int argc, char **argv) {
  uint64_t seed = 1;
  const char *outpath = nullptr;
  int maxlen = 3;
  for (int a = 1; a < argc; a++) {
    std::string k = argv[a];
    auto nx = [&]() { return argv[++a]; };
    if (k == "--hash") HASH = atoi(nx());
    else if (k == "--k") HK = atof(nx());
    else if (k == "--dig") DIGK = atoi(nx());
    else if (k == "--form") FORM = atoi(nx());
    else if (k == "--keepmin") KEEPMIN = 1;
    else if (k == "--mu") MU = atof(nx());
    else if (k == "--og") OG = atof(nx());
    else if (k == "--r") RO = atoi(nx());
    else if (k == "--h") HO = atoi(nx());
    else if (k == "--t") TO = atoi(nx());
    else if (k == "--init") INITV = atoi(nx());
    else if (k == "--fwd") FWD = 1;
    else if (k == "--beam") BEAM = (size_t)atof(nx());
    else if (k == "--threads") NTHREADS = atoi(nx());
    else if (k == "--seed") seed = atoll(nx());
    else if (k == "--out") outpath = nx();
    else if (k == "--maxlen") maxlen = atoi(nx());
    else if (k == "--selftest") {
      for (int j = 0; j < 40; j++) P16[j] = std::ldexp(1.0, 4 * j);
      // read "value k digit" lines from stdin and compare
      double v; int kk, dd; long bad = 0, tot = 0;
      std::vector<std::tuple<double, int, int>> rec;
      while (scanf("%lf %d %d", &v, &kk, &dd) == 3) {
        tot++;
        rec.push_back({v, kk, dd});
        if (digit_at(v, kk) != dd) { if (bad++ < 10) fprintf(stderr, "mismatch %.17g [%d] js=%d c=%d\n", v, kk, dd, digit_at(v, kk)); }
      }
      // digit_fast must agree wherever digit_at yields a digit
      std::vector<std::vector<double>> sc(20);
      for (int j = 0; j < 20; j++) { build_scale(j); sc[j].assign(SCALE, SCALE + 4096); }
      long fbad = 0;
      for (auto &r : rec) {
        std::tie(v, kk, dd) = r;
        if (dd < 0) continue;
        std::copy(sc[kk].begin(), sc[kk].end(), SCALE);
        if (digit_fast(v) != dd && fbad++ < 10) fprintf(stderr, "fast mismatch %.17g [%d] js=%d c=%d\n", v, kk, dd, digit_fast(v));
      }
      bad += fbad;
      printf("selftest %ld/%ld mismatches\n", bad, tot);
      return bad != 0;
    } else { fprintf(stderr, "unknown arg %s\n", k.c_str()); return 1; }
  }
  for (int j = 0; j < 40; j++) P16[j] = std::ldexp(1.0, 4 * j);
  build_schedule();
  build_classes();
  if (DIGK >= 0) build_scale(DIGK);
  const int T = (int)STEPS.size();
  fprintf(stderr, "steps %d beam %zu\n", T, BEAM);

  std::vector<St> cur;
  for (int l = 0; l < 13; l++)
    if (SEQ[l][0] == INITV) cur.push_back({(double)INITV, 0, 0, (uint16_t)(1 << l), 0, (int8_t)l});
  std::vector<std::vector<std::pair<uint32_t, uint32_t>>> hist(T);
  std::mt19937_64 rng(seed);

  for (int t = 0; t < T; t++) {
    const Step &s = STEPS[t];
    std::vector<St> next;
    if (s.dead) {
      for (size_t j = 0; j < cur.size(); j++) { St n = cur[j]; n.parent = j; n.ch = 'a'; n.cost++; next.push_back(n); }
    } else {
      uint16_t minc = 0xffff, maxc = 0;
      for (auto &p : cur) { minc = std::min(minc, p.cost); maxc = std::max(maxc, p.cost); }
      // bylev[pending][level]
      std::vector<std::vector<uint32_t>> bylev[2];
      bylev[0].resize(maxc - minc + 1);
      bylev[1].resize(maxc - minc + 1);
      for (uint32_t j = 0; j < cur.size(); j++) bylev[cur[j].mask & PEND ? 1 : 0][cur[j].cost - minc].push_back(j);
      int ndig = 0, npos0 = 0;
      for (auto &a : s.acts) if (a.type == A_DIG) { ndig++; if (a.pos == 0) npos0++; }
      double pest = std::pow(1.0 / 16, ndig - npos0) * std::pow(0.4, npos0);
      const size_t CAP = MU > 0 ? (size_t)(BEAM * OG) : BEAM;
      for (int L = minc; L <= maxc + maxlen && next.size() < CAP; L++) {
        size_t need = CAP - next.size();
        struct Src { const std::vector<uint32_t> *ps; int cls; };
        std::vector<Src> srcs;
        double est = 0;
        for (int cl = 0; cl <= maxlen && cl <= 4; cl++) {
          int pl = L - cl - minc;
          auto &bl = bylev[cl == 0 ? 1 : 0];
          if (pl < 0 || pl >= (int)bl.size() || bl[pl].empty()) continue;
          if (cl == 4 && t + 1 >= T) continue;  // the pair needs a next char
          srcs.push_back({&bl[pl], cl});
          est += (double)bl[pl].size() * CLS[cl].size() * pest;
        }
        if (srcs.empty()) continue;
        double lo = 0, hi = std::min(1.0, 1.3 * need / std::max(est, 1e-9));
        std::vector<St> lev;
        while (true) {
          // evaluate fraction window [lo,hi) of every (parent, class)
          std::vector<std::vector<St>> outs(NTHREADS);
          std::vector<std::thread> th;
          std::vector<std::pair<int, uint32_t>> work;  // (src, parent idx in src)
          for (int si = 0; si < (int)srcs.size(); si++)
            for (uint32_t q = 0; q < srcs[si].ps->size(); q++) work.push_back({si, q});
          std::atomic<size_t> wi(0);
          for (int tt = 0; tt < NTHREADS; tt++)
            th.emplace_back([&, tt]() {
              auto &o = outs[tt];
              std::vector<uint32_t> buf(65536);
              while (true) {
                size_t b = wi.fetch_add(256);
                if (b >= work.size()) break;
                size_t eidx = std::min(work.size(), b + 256);
                for (size_t w = b; w < eidx; w++) {
                  const Src &sr = srcs[work[w].first];
                  uint32_t pidx = (*sr.ps)[work[w].second];
                  const St &p = cur[pidx];
                  const auto &cls = CLS[sr.cls];
                  size_t n = cls.size();
                  size_t off = mix64(seed * 0x9E3779B97F4A7C15ULL ^ ((uint64_t)t << 40) ^ ((uint64_t)pidx << 2) ^ sr.cls) % n;
                  size_t a0 = (size_t)(lo * n), a1 = hi >= 1 ? n : (size_t)(hi * n);
                  bool prevDollar = t > 0 && p.ch == '$';
                  // digits the first action may produce (all, if it is not a digit)
                  uint32_t allow = 0xffff;
                  if (s.acts[0].type == A_DIG) {
                    if (s.acts[0].pos) allow = 1u << SEQ[p.cur][s.acts[0].pos];
                    else {
                      allow = 0;
                      for (int l = 0; l < 13; l++) if (!(p.mask >> l & 1)) allow |= 1u << SEQ[l][0];
                    }
                  }
                  const double ai = s.acts[0].i;
                  // the window is [off+a0, off+a1) mod n: at most two runs
                  size_t r0 = (off + a0) % n, len = a1 - a0;
                  size_t runs[2][2] = {{r0, std::min(n, r0 + len)}, {0, r0 + len > n ? r0 + len - n : 0}};
                  for (auto &rr : runs) {
                    size_t k = (HASH == 13 ? scan<13> : scan<-1>)(CLSD[sr.cls].data(), rr[0], rr[1], p.e, ai, allow, buf.data());
                    for (size_t j = 0; j < k; j++) {
                      uint32_t c = cls[buf[j]];
                      if (prevDollar && c == '{') continue;
                      expand(p, c, s, pidx, (uint16_t)L, o);
                    }
                  }
                }
              }
            });
          for (auto &x : th) x.join();
          for (auto &o : outs) lev.insert(lev.end(), o.begin(), o.end());
          // threads finish in any order: canonicalise so that a seed reproduces its result
          std::sort(lev.begin(), lev.end(), [](const St &a, const St &b) {
            return a.parent != b.parent ? a.parent < b.parent : a.ch != b.ch ? a.ch < b.ch : a.cur < b.cur;
          });
          if (lev.size() >= need || hi >= 1) break;
          lo = hi;
          hi = std::min(1.0, hi * 2);
        }
        if (lev.size() > need) {
          if (KEEPMIN) {  // keep the smallest |e| (slows a growing state at no byte cost)
            std::nth_element(lev.begin(), lev.begin() + need, lev.end(),
                             [](const St &a, const St &b) { return std::fabs(a.e) < std::fabs(b.e); });
          } else
            for (size_t j = 0; j < need; j++) std::swap(lev[j], lev[j + rng() % (lev.size() - j)]);
          lev.resize(need);
        }
        next.insert(next.end(), lev.begin(), lev.end());
      }
    }
    if (MU > 0 && next.size() > BEAM) {  // Lagrangian selection: cost + MU * ln|e|
      std::nth_element(next.begin(), next.begin() + BEAM, next.end(), [](const St &a, const St &b) {
        return a.cost + MU * std::log(std::fabs(a.e)) < b.cost + MU * std::log(std::fabs(b.e));
      });
      next.resize(BEAM);
    }
    if (next.empty()) { fprintf(stderr, "dead end at step %d\n", t); return 1; }
    auto &h = hist[t];
    h.resize(next.size());
    for (size_t j = 0; j < next.size(); j++) h[j] = {next[j].parent, next[j].ch};
    cur.swap(next);
    if (t % 8 == 7) {
      // drop ancestors no longer referenced by the current beam
      std::vector<uint32_t> remap;
      for (int u = t; u > 0; u--) {
        auto &hu = hist[u], &hp = hist[u - 1];
        remap.assign(hp.size(), UINT32_MAX);
        for (auto &x : hu) remap[x.first] = 0;
        uint32_t k = 0;
        for (size_t j = 0; j < hp.size(); j++) if (remap[j] == 0) { remap[j] = k; hp[k++] = hp[j]; }
        bool shrunk = k != hp.size();
        hp.resize(k);
        hp.shrink_to_fit();
        for (auto &x : hu) x.first = remap[x.first];
        if (!shrunk && u < t - 8) break;
      }
    }
    if (t % 20 == 0 || t == T - 1) {
      uint16_t minc = 0xffff, maxc = 0;
      for (auto &p : cur) { minc = std::min(minc, p.cost); maxc = std::max(maxc, p.cost); }
      std::vector<size_t> cnt(maxc - minc + 1);
      for (auto &p : cur) cnt[p.cost - minc]++;
      fprintf(stderr, "t=%d min=%d", t, minc);
      for (size_t j = 0; j < cnt.size() && j < 6; j++) fprintf(stderr, " %zu", cnt[j]);
      fprintf(stderr, "\n");
    }
  }
  // best final state (all lines done)
  size_t best = 0;
  for (size_t j = 0; j < cur.size(); j++)
    if (cur[j].mask == 0x1fff && (cur[best].mask != 0x1fff || cur[j].cost < cur[best].cost)) best = j;  // PEND clear
  if (cur[best].mask != 0x1fff) { fprintf(stderr, "no complete state\n"); return 1; }
  std::vector<uint32_t> chars(T);
  size_t idx = best;
  for (int t = T - 1; t >= 0; t--) { chars[t] = hist[t][idx].second; idx = hist[t][idx].first; }
  std::string out;
  for (size_t j = 0; j < chars.size(); j++) {
    uint32_t c = chars[j];
    if (c >= 0xD800 && c < 0xDC00) c = 0x10000 + ((c - 0xD800) << 10) + (chars[++j] - 0xDC00);
    if (c >= 0x10000) { out += (char)(0xF0 | c >> 18); out += (char)(0x80 | (c >> 12 & 63)); out += (char)(0x80 | (c >> 6 & 63)); out += (char)(0x80 | (c & 63)); }
    else if (c == 0xFFFD) out += (char)0xFF;
    else if (c < 0x80) out += (char)c;
    else if (c < 0x800) { out += (char)(0xC0 | c >> 6); out += (char)(0x80 | (c & 63)); }
    else { out += (char)(0xE0 | c >> 12); out += (char)(0x80 | (c >> 6 & 63)); out += (char)(0x80 | (c & 63)); }
  }
  fprintf(stderr, "data bytes %zu (cost %d)\n", out.size(), cur[best].cost);
  if (outpath) { FILE *f = fopen(outpath, "wb"); fwrite(out.data(), 1, out.size(), f); fclose(f); }
  printf("%zu\n", out.size());
  return 0;
}
