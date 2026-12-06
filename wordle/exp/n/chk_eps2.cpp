#include "../m/core.h"
int main() {
    NTH = 10; load_words();
    string Y; State st = load_state("wordle/exp/n/ppj_s1_y.json", Y);
    build_decisions(Y);
    for (double ep : {0.013, 0.014, 0.015, 0.016}) {
        double best = 1e9, bw = 0;
        for (double w0d = 210; w0d <= 260; w0d += 2) {
            State s = st; s.m.eps = ep; s.m.w0d = w0d;
            double v = eval_state(s, false);
            if (v < best) { best = v; bw = w0d; }
        }
        printf("eps=%.3f -> data=%.4f obj=%.4f (w0d=%.0f)\n", ep, best, best + st.tp(), bw);
    }
}
