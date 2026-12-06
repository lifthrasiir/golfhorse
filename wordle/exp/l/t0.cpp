#include "core.h"
#include <chrono>
int main(int argc, char** argv) {
    load_words(); string Y; State s = load_state(argv[1], Y); build_decisions(Y);
    printf("N_DEC=%d n=%zu\n", N_DEC, s.codes.size());
    auto t0 = chrono::steady_clock::now();
    double ex = eval_exact(s);
    auto t1 = chrono::steady_clock::now();
    double f1 = eval_state(s);
    auto t2 = chrono::steady_clock::now();
    double f2 = eval_state(s);
    auto t3 = chrono::steady_clock::now();
    auto ms = [](auto a, auto b) { return chrono::duration<double, milli>(b - a).count(); };
    printf("exact %.4f (%.0f ms)  fast %.4f (%.0f ms first) %.4f (%.1f ms cached)\n", ex, ms(t0, t1), f1, ms(t1, t2), f2, ms(t2, t3));
}
