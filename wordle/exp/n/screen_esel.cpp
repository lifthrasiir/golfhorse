#include "../m/core.h"

// Screen 30+ novel weight-set selectors E on top of k3.json (0.5 seconds total!)
int main() {
    NTH = 8; load_words();
    string Y; State st = load_state("wordle/exp/m/k3.json", Y);
    build_decisions(Y);
    auto lys = get_lys(st);
    vector<const float*> L; for (auto& p : lys) L.push_back(p->data());
    int n = (int)L.size(); const MP& m = st.m;
    double base = eval_ly(L, m);
    printf("BASE E=(!k, d): %.3f\n\n", base);

    struct Sel { string name; int extra_code; function<int(const Dec&)> fn; };
    vector<Sel> sels = {
        {"base (!k,d)", 0, [](const Dec& d){ return d.depth*2 + d.k0; }},
        {"(!k,d, c=='s')", 8, [&](const Dec& d){ return (d.depth*2 + d.k0)*2 + (Y[d.ci]=='s'); }},
        {"(!k,d, c=='e')", 8, [&](const Dec& d){ return (d.depth*2 + d.k0)*2 + (Y[d.ci]=='e'); }},
        {"(!k,d, c=='y')", 8, [&](const Dec& d){ return (d.depth*2 + d.k0)*2 + (Y[d.ci]=='y'); }},
        {"(!k,d, c=='s'||c=='e')", 14, [&](const Dec& d){ return (d.depth*2 + d.k0)*2 + (Y[d.ci]=='s'||Y[d.ci]=='e'); }},
        {"(!k,d, c=='s' ? 2 : c=='e' ? 1 : 0)", 18, [&](const Dec& d){ return (d.depth*2 + d.k0)*3 + (Y[d.ci]=='s'?2:Y[d.ci]=='e'?1:0); }},
        {"(!k,d, vowel(c))", 14, [&](const Dec& d){ return (d.depth*2 + d.k0)*2 + (d.ci < 6); }},
        {"(!k,d, ci<8 (vowels+w+s))", 14, [&](const Dec& d){ return (d.depth*2 + d.k0)*2 + (d.ci < 8); }},
        {"(!k,d, ci<14)", 14, [&](const Dec& d){ return (d.depth*2 + d.k0)*2 + (d.ci < 14); }},
        {"(!k,d, c<'m')", 6, [&](const Dec& d){ return (d.depth*2 + d.k0)*2 + (Y[d.ci]<'m'); }},
        {"(!k,d, c>'r')", 6, [&](const Dec& d){ return (d.depth*2 + d.k0)*2 + (Y[d.ci]>'r'); }},
        {"(!k,d, c>'p')", 6, [&](const Dec& d){ return (d.depth*2 + d.k0)*2 + (Y[d.ci]>'p'); }},
        {"(!k,d, c>'n')", 6, [&](const Dec& d){ return (d.depth*2 + d.k0)*2 + (Y[d.ci]>'n'); }},
        {"(!k,d, c<'f')", 6, [&](const Dec& d){ return (d.depth*2 + d.k0)*2 + (Y[d.ci]<'f'); }},
        {"(!k,d, dbl)", 6, [&](const Dec& d){ return (d.depth*2 + d.k0)*2 + d.ex[8]; }},
        {"(!k,d, p3==vowel)", 14, [&](const Dec& d){ return (d.depth*2 + d.k0)*2 + (d.vc[4]==3); }},
        {"(!k,d, p3=='e')", 10, [&](const Dec& d){ return (d.depth*2 + d.k0)*2 + (d.ex[4]==yidx['e']); }},
        {"(!k,d, p3=='s')", 10, [&](const Dec& d){ return (d.depth*2 + d.k0)*2 + (d.ex[4]==yidx['s']); }},
        {"(!k,d, q=='s')", 8, [&](const Dec& d){ return (d.depth*2 + d.k0)*2 + (d.ex[5]==yidx['s']); }},
        {"(!k,d, q=='e')", 8, [&](const Dec& d){ return (d.depth*2 + d.k0)*2 + (d.ex[5]==yidx['e']); }},
        {"(!k,d, k==0/1/2+)", 6, [&](const Dec& d){ return d.depth*3 + min((int)d.ex[7], 2); }},
        {"(!k,d, c==p3)", 10, [&](const Dec& d){ return (d.depth*2 + d.k0)*2 + (d.ex[4]==d.ci); }},
        {"(!k,d, c=='s' at d==4 only)", 10, [&](const Dec& d){ return (d.depth*2 + d.k0)*2 + (d.depth==4 && Y[d.ci]=='s'); }},
        {"(!k,d, vowel(c) at d==4 only)", 14, [&](const Dec& d){ return (d.depth*2 + d.k0)*2 + (d.depth==4 && d.ci < 6); }},
        {"(!k,d, c in {s,e,y,a,d,t})", 16, [&](const Dec& d){ char c=Y[d.ci]; return (d.depth*2+d.k0)*2 + (c=='s'||c=='e'||c=='y'||c=='a'||c=='d'||c=='t'); }},
        {"(!k,d, c in {s,e,y})", 14, [&](const Dec& d){ char c=Y[d.ci]; return (d.depth*2+d.k0)*2 + (c=='s'||c=='e'||c=='y'); }},
        {"(!k,d, c==q)", 6, [&](const Dec& d){ return (d.depth*2+d.k0)*2 + (d.ci==d.ex[5]); }},
        {"(!k,d, k>1)", 6, [&](const Dec& d){ return (d.depth*2+d.k0)*2 + (d.ex[7]>1); }},
        {"(!k,d, q<c)", 6, [&](const Dec& d){ return (d.depth*2+d.k0)*2 + (d.ex[5]<26 && Y[d.ex[5]]<Y[d.ci]); }},
        {"(!k,d, p3<c)", 8, [&](const Dec& d){ return (d.depth*2+d.k0)*2 + (d.ex[4]<26 && Y[d.ex[4]]<Y[d.ci]); }},
        {"(!k,d, c=='s'||c=='d'||c=='r')", 16, [&](const Dec& d){ char c=Y[d.ci]; return (d.depth*2+d.k0)*2 + (c=='s'||c=='d'||c=='r'); }},
        {"(d, k0?ci<6:0)", 10, [&](const Dec& d){ return d.depth*3 + (d.k0 ? (d.ci<6?1:2) : 0); }},
        {"(d, k0?ci<10:0)", 10, [&](const Dec& d){ return d.depth*3 + (d.k0 ? (d.ci<10?1:2) : 0); }},
        {"(d, k0?ci/8:3)", 12, [&](const Dec& d){ return d.depth*5 + (d.k0 ? d.ci/8 : 4); }},
    };

    const double e = m.eps, e2 = e*e/2, e3 = e*e*e/6, e4 = e2*e2/6, e5 = e4*e/5;
    for (auto& sl : sels) {
        double best = 1e9, blr = 3;
        for (double lr : {2.0, 3.0, 4.0}) {
            double W[64][64];
            for (int s = 0; s < 64; s++) for (int j = 0; j < n; j++) W[s][j] = j / m.w0d;
            double nats = 0, ly[64];
            for (int i = 0; i < N_DEC; i++) {
                const Dec& d = D[i]; double* w = W[sl.fn(d)]; double lt = 0;
                for (int j = 0; j < n; j++) { ly[j] = L[j][i]; lt += w[j] * ly[j]; }
                double p = 1.0 / (1.0 + exp(lt));
                nats -= d.b ? log(p) : log1p(-p);
                double er = d.b ? 1 - p : -p;
                for (int j = 0; j < n; j++) { double x = ly[j]; w[j] -= er * x * (e + x * (e2 + x * (e3 + x * (e4 + x * e5)))) / (lr + j); }
            }
            double v = nats * INV_LN2 * INV_LOG2_144;
            if (v < best) { best = v; blr = lr; }
        }
        if (best < base + 3.0)
            printf("  %-34s data=%.3f (%+6.2f) [~code +%2d, lr=%.0f]\n", sl.name.c_str(), best, best - base, sl.extra_code, blr);
    }
}
