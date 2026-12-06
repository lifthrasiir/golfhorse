// SA over alphabet order + weight digits on the exact evaluator.
// usage: sa27b secs seed alpha ctx digs div off mode(3|2) [vT] [mShift]
#include "ev27.h"
#include <chrono>
#include <random>
Evaluator E;
int mode;
double score(double* loOut = nullptr) {
  double r = E.run();
  if (loOut) *loOut = E.lo;
  if (mode == 3 && E.lo >= 0.3332) return r + 1e6;
  if (mode == 2 && !(E.lo >= 56.0 / 284 + 1e-5 && E.hi < 57.0 / 284 - 1e-5)) {
    // soft penalty: distance to window
    double c = 56.5 / 284, d = fabs(E.lo - c);
    return r + 1e3 + d * 1e3;
  }
  return r;
}
int main(int argc, char** argv) {
  load_words();
  int secs = atoi(argv[1]), seed = atoi(argv[2]);
  E.m.alpha = utf8_chars(argv[3]);
  E.m.ctx = parse_ctx(argv[4]);
  E.m.digs = argv[5];
  E.m.div = atof(argv[6]); E.m.off = atof(argv[7]);
  mode = atoi(argv[8]);
  if (argc > 9) E.m.vT = atoi(argv[9]);
  if (argc > 10) E.m.mShift = atoi(argv[10]);
  E.build_trie();
  mt19937 rng(seed);
  double cur = score(), best = cur;
  Model bestM = E.m, curM = E.m;
  auto print = [&](const char* tag) {
    string a; for (auto& c : bestM.alpha) a += c;
    double lo; Model sv = E.m; E.m = bestM; E.build_trie(); double r = score(&lo); E.m = sv; E.build_trie();
    printf("%s ideal=%.4f score=%.4f lo=%.6f digs=%s alpha=%s\n", tag, r, best, lo, bestM.digs.c_str(), a.c_str());
    fflush(stdout);
  };
  print("START");
  auto t0 = chrono::steady_clock::now();
  long it = 0;
  while (true) {
    double el = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
    if (el > secs) break;
    double temp = 0.3 * pow(0.01, el / secs);
    Model cand = curM;
    int mv = rng() % 10;
    if (mv < 4) { int i = 1 + rng() % 34, j = 1 + rng() % 34; if (i == j) continue; swap(cand.alpha[i], cand.alpha[j]); }
    else if (mv < 7) { int i = 1 + rng() % 34, j = 1 + rng() % 34; if (i == j) continue; auto v = cand.alpha[i]; cand.alpha.erase(cand.alpha.begin() + i); cand.alpha.insert(cand.alpha.begin() + j, v); }
    else if (mv < 9) { int i = 1 + rng() % 33; swap(cand.alpha[i], cand.alpha[i + 1]); }
    else { int k = rng() % cand.digs.size(); int d = cand.digs[k] + (rng() % 2 ? 1 : -1); if (d < '0' || d > '9') continue; cand.digs[k] = d; }
    E.m = cand; E.build_trie();
    double sc = score(); it++;
    if (sc < cur || uniform_real_distribution<double>(0, 1)(rng) < exp((cur - sc) / temp)) {
      cur = sc; curM = cand;
      if (sc < best - 1e-9) { best = sc; bestM = cand; print("BEST"); }
    }
  }
  // final polish: digits coordinate
  E.m = bestM; E.build_trie();
  bool imp = true;
  while (imp) {
    imp = false;
    for (size_t k = 0; k < E.m.digs.size(); k++) for (char d = '0'; d <= '9'; d++) {
      Model c = bestM; c.digs[k] = d; E.m = c; double sc = score();
      if (sc < best - 1e-9) { best = sc; bestM = c; imp = true; }
    }
    for (int i = 1; i <= 34; i++) for (int j = i + 1; j <= 34; j++) {
      Model c = bestM; swap(c.alpha[i], c.alpha[j]); E.m = c; E.build_trie(); double sc = score();
      if (sc < best - 1e-9) { best = sc; bestM = c; imp = true; }
    }
  }
  print("FINAL");
  printf("iters=%ld\n", it);
}
