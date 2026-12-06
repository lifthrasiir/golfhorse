// alphabet local search: ./ords ORD seconds seed mode   (mode 0: base [$,A], 1: P=A+a shared, 2: base KEY1)
#include "m3.cpp"
#include <chrono>
int MODE = 0;
double evalOrd(const string& o, double* contOut = nullptr) {
    ORD = o;
    auto cls = [](int l) { return string(1, l < 7 ? '1' : '0'); };
    KEYMODE = MODE == 2 ? 1 : 0;
    if (MODE == 1) { NS = 3; run({"", "2", ""}, [&](auto& V, char a, int l) { return vector<string>{V[0] + a, V[1] + cls(l), V[1] + a}; }, wk_def); }
    else { NS = 2; run({"", "2"}, [&](auto& V, char a, int l) { return vector<string>{V[0] + a, V[1] + cls(l)}; }, wk_def); }
    auto w = fit(ds, 10); if (contOut) *contOut = loss(ds, w);
    double best = 1e9;
    for (auto lv : {lev8(.6, 1/7.), lev8(.7, 1/6.), lev8(.5, 1/7.)}) best = min(best, quant(ds, w, lv));
    return best + side(ds.nk);
}
int main(int argc, char** argv) {
    load_words();
    string o = argv[1]; double secs = atof(argv[2]); unsigned seed = atoi(argv[3]); MODE = atoi(argv[4]);
    srand(seed);
    double cur = evalOrd(o), best = cur; string bo = o;
    printf("start %s %.3f\n", o.c_str(), cur); fflush(stdout);
    auto t0 = chrono::steady_clock::now(); int it = 0;
    while (chrono::duration<double>(chrono::steady_clock::now() - t0).count() < secs) {
        string n = o; int a = rand() % 26, b = rand() % 26; if (a == b) continue;
        if (rand() % 2) swap(n[a], n[b]); else { char c = n[a]; n.erase(a, 1); n.insert(b, 1, c); }
        double v = evalOrd(n); it++;
        if (v < cur - 1e-6) { cur = v; o = n; if (v < best) { best = v; bo = n; printf("%d %s %.3f\n", it, bo.c_str(), best); fflush(stdout); } }
    }
    printf("done %d best %s %.3f\n", it, bo.c_str(), best);
}
