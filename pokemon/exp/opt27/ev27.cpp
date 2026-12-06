#include "ev27.h"
#include <chrono>
int main(int argc, char** argv) {
  load_words();
  Evaluator E;
  E.m.alpha = utf8_chars(argc > 1 ? argv[1] : "_oyiaeulrhntdsbkpfgmcwzxvqjé'.-♂ 2♀");
  E.m.ctx = parse_ctx(argc > 2 ? argv[2] : "u,2,0,1,~,-,3");
  E.m.digs = argc > 3 ? argv[3] : "861757989";
  E.build_trie();
  auto t0 = chrono::steady_clock::now();
  double r = E.run();
  double el = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
  printf("ideal=%.4f lo=%.6f hi=%.6f cells=%zu time=%.3f\n", r, E.lo, E.hi, E.c0.size(), el);
}
