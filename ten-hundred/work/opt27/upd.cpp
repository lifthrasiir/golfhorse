#include "m3.cpp"
int main(int argc, char** argv) {
    load_words();
    auto cls = [](int l) { return string(1, l < 7 ? '1' : '0'); };
    auto go = [&](const char* nm) { run({"", "2"}, [&](auto& V, char a, int l) { return vector<string>{V[0] + a, V[1] + cls(l)}; }, wk_def); rep(nm); };
    go("base");
    for (double k : {1.5, 2., 3., 4.}) { UPD = [k](Cell* c, int b) { (b ? c->c1 : c->c0) *= k; }; for (double p0 : {1.,2.,3.}) { P0 = p0; char nm[64]; snprintf(nm, 64, "*=%g prior %g", k, p0); go(nm); } }
    P0 = 3;
    for (double k : {1., 2., 3., 4.}) { UPD = [k](Cell* c, int b) { double& x = b ? c->c1 : c->c0; x += x + k; }; char nm[64]; snprintf(nm, 64, "x+=x+%g", k); go(nm); }
    for (double k : {.5, 1., 2.}) { UPD = [k](Cell* c, int b) { double& x = b ? c->c1 : c->c0; x += sqrt(x) * k; }; char nm[64]; snprintf(nm, 64, "x+=sqrt(x)*%g", k); go(nm); }
    for (double k : {2., 4., 6., 8.}) { UPD = [k](Cell* c, int b) { double& x = b ? c->c1 : c->c0; double& y = b ? c->c0 : c->c1; x += k; y = y * .9 ; }; char nm[64]; snprintf(nm, 64, "x+=%g y*=.9", k); go(nm); }
    for (double k : {4., 6., 8.}) { UPD = [k](Cell* c, int b) { double& x = b ? c->c1 : c->c0; double& y = b ? c->c0 : c->c1; x += y + k; }; char nm[64]; snprintf(nm, 64, "x+=y+%g", k); go(nm); }
    for (double k : {3., 6., 10., 15.}) { UPD = [k](Cell* c, int b) { double& x = b ? c->c1 : c->c0; x += k / (c->c0 + c->c1) * 4; }; char nm[64]; snprintf(nm, 64, "x+=%g*4/(n)", k); go(nm); }
}
