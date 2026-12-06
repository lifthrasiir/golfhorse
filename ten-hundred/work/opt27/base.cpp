// baseline model replica + shared count->stretch table fit
#include "common.h"
struct Cell { int n0 = 0, n1 = 0; };
string ORD = "oeiauyrlhntspgwcmdkfbvzxqj";
int ORDS[4] = {3, 1, 2, 5};
// record: per row, inputs (wid, cell n0, n1)
struct In { int wid, n0, n1; };
vector<vector<In>> RIN; vector<int> BITS; int NK;
int KEYMODE = 0; // 0: D+slice+j, 1: slice+j+D
void build(const vector<Dec>& decs) {
    unordered_map<string, Cell> cnt; map<string,int> wid; RIN.clear(); BITS.clear();
    for (auto& d : decs) {
        vector<In> row; vector<Cell*> up;
        string Ds = to_string(d.D);
        string ty = d.D == 0 ? "E" : d.D < 0 ? "M" : "L";
        for (int j : ORDS) for (int k = 0; k < 2; k++) {
            const string& v = k ? d.u : d.s;
            string ck = KEYMODE ? sl(v, j) + to_string(j) + Ds : Ds + sl(v, j) + to_string(j);
            Cell& c = cnt[ck];
            string wk = ty + to_string(j) + (v < d.s ? "1" : "0") + ((int)v.size() <= j ? "1" : "0");
            auto it = wid.find(wk); int id; if (it == wid.end()) { id = wid.size(); wid[wk] = id; } else id = it->second;
            row.push_back({id, c.n0, c.n1}); up.push_back(&c);
        }
        for (auto* c : up) (d.b ? c->n1 : c->n0)++;
        RIN.push_back(row); BITS.push_back(d.b);
    }
    NK = wid.size();
}
DS mk(function<double(int,int,int)> g) { // g(wid,n0,n1)
    DS ds; ds.nk = NK; ds.bits = BITS; ds.bias.assign(BITS.size(), 0);
    for (auto& r : RIN) { map<int,double> a; for (auto& i : r) a[i.wid] += g(i.wid, i.n0, i.n1); ds.rows.push_back(vector<pair<int,double>>(a.begin(), a.end())); }
    return ds;
}
void report(const char* name, function<double(int,int,int)> g) {
    DS ds = mk(g); auto w = fit(ds); double c = loss(ds, w); double q = quant(ds, w, lev8());
    printf("%-40s K=%d cont=%.2f q8=%.2f +side=%.2f\n", name, ds.nk, c, q, q + side(ds.nk));
}
int main(int argc, char** argv) {
    load_words();
    auto decs = gen(ORD, [](int l) { return l < 7 ? '1' : '0'; }, "2");
    printf("decisions %zu\n", decs.size());
    build(decs);
    report("baseline [3,1]+6", [](int, int a, int b) { return log((3. + 6*a) / (1. + 6*b)); });
    KEYMODE = 1; build(decs);
    report("key slice+j+D", [](int, int a, int b) { return log((3. + 6*a) / (1. + 6*b)); });
    KEYMODE = 0; build(decs);
    // shared table fit: x = T[min(n0,C)][min(n1,C)]
    const int C = 12, S = C + 1;
    vector<double> T(S*S); for (int a = 0; a < S; a++) for (int b = 0; b < S; b++) T[a*S+b] = log((3. + 6*a) / (1. + 6*b));
    auto tab = [&](int, int a, int b) { return T[min(a,C)*S+min(b,C)]; };
    vector<double> w;
    for (int round = 0; round < 8; round++) {
        DS ds = mk(tab); w = fit(ds, 10, w);
        double c = loss(ds, w);
        printf("round %d: cont=%.2f q8=%.2f\n", round, c, quant(ds, w, lev8()));
        // fit T given w: rows in terms of table entries: z = sum w_wid * T[cell]
        DS dt; dt.nk = S*S; dt.bits = BITS; dt.bias.assign(BITS.size(), 0);
        for (auto& r : RIN) { map<int,double> a; for (auto& i : r) a[min(i.n0,C)*S+min(i.n1,C)] += w[i.wid]; dt.rows.push_back(vector<pair<int,double>>(a.begin(), a.end())); }
        T = fit(dt, 8, T);
    }
    // normalise: print T scaled so that T[1][0] matches baseline
    printf("table (rows n0, cols n1), baseline below\n");
    for (int a = 0; a < 8; a++) { for (int b = 0; b < 8; b++) printf("%6.2f", T[a*S+b]); printf("   |"); for (int b = 0; b < 8; b++) printf("%6.2f", log((3. + 6*a) / (1. + 6*b))); printf("\n"); }
    // usage counts
    map<pair<int,int>,int> uc; for (auto& r : RIN) for (auto& i : r) uc[{min(i.n0,7),min(i.n1,7)}]++;
    printf("usage\n"); for (int a = 0; a < 8; a++) { for (int b = 0; b < 8; b++) printf("%7d", uc[{a,b}]); printf("\n"); }
}
