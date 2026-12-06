#include "common.h"
struct Cell { int n0 = 0, n1 = 0; };
string ORD = "oeiauyrlhntspgwcmdkfbvzxqj";
int ORDS[4] = {3, 1, 2, 5};
struct In { int wid, n0, n1, j, k, ty, nv; };
vector<vector<In>> RIN; vector<int> BITS; int NK;
void build(const vector<Dec>& decs) {
    unordered_map<string, Cell> cnt; map<string,int> wid; RIN.clear(); BITS.clear();
    for (auto& d : decs) {
        vector<In> row; vector<Cell*> up;
        string Ds = to_string(d.D);
        int ty = d.D == 0 ? 0 : d.D < 0 ? 1 : 2;
        for (int oi = 0; oi < 4; oi++) for (int k = 0; k < 2; k++) { int j = ORDS[oi];
            const string& v = k ? d.u : d.s;
            string ck = sl(v, j) + to_string(j) + Ds;
            Cell& c = cnt[ck];
            int nv = (int)v.size() <= j;
            string wk = to_string(ty) + to_string(j) + (v < d.s ? "1" : "0") + (nv ? "1" : "0");
            auto it = wid.find(wk); int id; if (it == wid.end()) { id = wid.size(); wid[wk] = id; } else id = it->second;
            row.push_back({id, c.n0, c.n1, oi, k, ty, nv}); up.push_back(&c);
        }
        for (auto* c : up) (d.b ? c->n1 : c->n0)++;
        RIN.push_back(row); BITS.push_back(d.b);
    }
    NK = wid.size();
}
typedef function<double(const In&)> G;
typedef function<void(const In&, vector<pair<string,double>>&)> XF;
void report(const char* name, G g, XF xf = nullptr) {
    DS ds; ds.bits = BITS; ds.bias.assign(BITS.size(), 0); map<string,int> ex;
    for (auto& r : RIN) { map<int,double> a; for (auto& i : r) { a[i.wid] += g(i);
            if (xf) { vector<pair<string,double>> e; xf(i, e); for (auto& p : e) { auto it = ex.find(p.first); int id; if (it == ex.end()) { id = NK + ex.size(); ex[p.first] = id; } else id = it->second; a[id] += p.second; } } }
        ds.rows.push_back(vector<pair<int,double>>(a.begin(), a.end())); }
    ds.nk = NK + ex.size();
    auto w = fit(ds); double c = loss(ds, w); double q = quant(ds, w, lev8());
    printf("%-44s K=%d cont=%.2f q8=%.2f +side=%.2f\n", name, ds.nk, c, q, q + side(ds.nk)); fflush(stdout);
}
int main() {
    load_words();
    auto decs = gen(ORD, [](int l) { return l < 7 ? '1' : '0'; }, "2");
    build(decs);
    auto L0 = [](const In& i) { return log((3. + 6*i.n0) / (1. + 6*i.n1)); };
    report("baseline", L0);
    report("+unseen ind per type", L0, [](const In& i, auto& e) { if (i.n0+i.n1==0) e.push_back({"U"+to_string(i.ty), 1}); });
    report("+unseen ind per type,k", L0, [](const In& i, auto& e) { if (i.n0+i.n1==0) e.push_back({"U"+to_string(i.ty)+to_string(i.k), 1}); });
    report("+unseen ind per type,j", L0, [](const In& i, auto& e) { if (i.n0+i.n1==0) e.push_back({"U"+to_string(i.ty)+to_string(i.j), 1}); });
    report("+unseen ind per wid", L0, [](const In& i, auto& e) { if (i.n0+i.n1==0) e.push_back({"U"+to_string(i.wid), 1}); });
    report("+n==1 ind per wid", L0, [](const In& i, auto& e) { if (i.n0+i.n1==1) e.push_back({"O"+to_string(i.wid)+to_string(i.n0), 1}); });
    report("+x*(n<=1) per wid", L0, [&](const In& i, auto& e) { if (i.n0+i.n1<=1) e.push_back({"X"+to_string(i.wid), log((3. + 6*i.n0) / (1. + 6*i.n1))}); });
    report("+x*(n<=1) per type", L0, [&](const In& i, auto& e) { if (i.n0+i.n1<=1) e.push_back({"X"+to_string(i.ty), log((3. + 6*i.n0) / (1. + 6*i.n1))}); });
    report("+x/(n+1) per wid", L0, [&](const In& i, auto& e) { e.push_back({"Y"+to_string(i.wid), log((3. + 6*i.n0) / (1. + 6*i.n1))/(1+i.n0+i.n1)}); });
    report("+x/(n+1) per type", L0, [&](const In& i, auto& e) { e.push_back({"Y"+to_string(i.ty), log((3. + 6*i.n0) / (1. + 6*i.n1))/(1+i.n0+i.n1)}); });
    report("+x/(n+1) per type,k", L0, [&](const In& i, auto& e) { e.push_back({"Y"+to_string(i.ty)+to_string(i.k), log((3. + 6*i.n0) / (1. + 6*i.n1))/(1+i.n0+i.n1)}); });
    report("bias per type", L0, [](const In& i, auto& e) { if (i.j==0&&i.k==0) e.push_back({"B"+to_string(i.ty), 1}); });
    for (double p0 : {2., 3., 4.}) for (double p1 : {.5, 1., 1.5}) for (double inc : {4., 6., 9.}) {
        char nm[64]; sprintf(nm, "prior [%g,%g]+%g", p0, p1, inc);
        report(nm, [=](const In& i) { return log((p0 + inc*i.n0) / (p1 + inc*i.n1)); });
    }
}
