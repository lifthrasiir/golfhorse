#include "core.h"
int main(int argc, char** argv) {
    load_words(); string Y; State s = load_state(argv[1], Y); build_decisions(Y);
    if (getenv("EPS")) s.m.eps = atof(getenv("EPS")); if (getenv("LRC")) s.m.lrc = atof(getenv("LRC")); if (getenv("W0D")) s.m.w0d = atof(getenv("W0D"));
    if (getenv("A0")) s.m.a0 = atof(getenv("A0")); if (getenv("W0M")) s.m.w0m = atoi(getenv("W0M"));
    printf("%.4f\n", eval_state(s));
}
