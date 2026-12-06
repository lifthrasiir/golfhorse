#include "m3.cpp"
int main(int argc, char** argv) {
    load_words();
    auto cls = [](int l) { return string(1, l < 7 ? '1' : '0'); };
    for (int mode = 0; mode < 2; mode++) {
        NS = 2 + mode;
        if (mode == 0) run({"", "2"}, [&](auto& V, char a, int l) { return vector<string>{V[0] + a, V[1] + cls(l)}; }, wk_def);
        else run({"", "2", ""}, [&](auto& V, char a, int l) { return vector<string>{V[0] + a, V[1] + cls(l), V[1] + a}; }, wk_def);
        auto w = fit(ds); printf("mode %d cont %.2f\n w:", mode, loss(ds, w));
        vector<double> ws(w); sort(ws.begin(), ws.end()); for (double x : ws) printf(" %.2f", x); printf("\n");
        for (int den : {5, 6, 7, 8, 9, 10, 12}) for (double hi : {.3, .4, .5, .6, .7, .8, .9}) {
            double q = quant(ds, w, lev8(hi, 1.0 / den));
            printf("  hi %.1f den %d: q8 %.2f\n", hi, den, q);
        }
    }
}
