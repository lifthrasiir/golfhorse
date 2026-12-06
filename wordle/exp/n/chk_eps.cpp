#include "../m/core.h"
int main() {
    NTH = 10; load_words();
    string Y; State st = load_state("wordle/exp/n/ppj_y.json", Y);
    build_decisions(Y);
    for (double ep : {0.012, 0.013, 0.014, 0.015, 0.016, 0.017, 0.018, 0.019}) {
        double best = 1e9, bw = 0;
        for (double w0d = 180; w0d <= 280; w0d += 10) {
            State s = st; s.m.eps = ep; s.m.w0d = w0d;
            double v = eval_state(s, false);
            if (v < best) { best = v; bw = w0d; }
        }
        printf("eps=%.3f -> data=%.4f obj=%.4f (w0d=%.0f)\n", ep, best, best + st.tp(), bw);
    }
}
