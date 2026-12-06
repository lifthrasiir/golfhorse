// gating: weight key also includes (partial log-odds so far > thr), iterate fit
#include "common.h"
string ORD = "oeiauyrlhntspgwcmdkfbvzxqj"; int ORDS[4] = {3,1,2,5};
struct In { int base, x_dummy; double x; };
vector<vector<pair<int,double>>> RIN; vector<int> BITS; // base wid (45) and x
int NB;
void build(const vector<Dec>& decs) {
    unordered_map<string, pair<double,double>> cnt; map<string,int> wid;
    for (auto& d : decs) { vector<pair<int,double>> row; vector<pair<double,double>*> up; string Ds = to_string(d.D); int ty = d.D==0?0:d.D<0?1:2;
        for (int j : ORDS) for (int k = 0; k < 2; k++) { const string& v = k ? d.u : d.s; string ck = Ds + sl(v,j) + to_string(j);
            auto it = cnt.find(ck); if (it == cnt.end()) it = cnt.emplace(ck, make_pair(3.,1.)).first;
            string wk = to_string(ty)+to_string(j)+(v<d.s?"1":"0")+((int)v.size()<=j?"1":"0");
            auto wi = wid.find(wk); int id; if (wi==wid.end()) { id = wid.size(); wid[wk]=id; } else id = wi->second;
            row.push_back({id, -log(it->second.first/it->second.second)}); up.push_back(&it->second); }
        for (auto* c : up) (d.b ? c->second : c->first) += 6;
        RIN.push_back(row); BITS.push_back(d.b); }
    NB = wid.size();
}
int main(int argc, char** argv) {
    load_words(); double thr = argc > 1 ? atof(argv[1]) : 0; int mode = argc > 2 ? atoi(argv[2]) : 0;
    build(gen(ORD, [](int l){ return l<7?'1':'0'; }, "2"));
    vector<double> w(2*NB, 0.2);
    for (int round = 0; round < 6; round++) {
        DS ds; ds.nk = 2*NB; ds.bits = BITS; ds.bias.assign(BITS.size(), 0); vector<int> used(2*NB,0);
        for (auto& r : RIN) { map<int,double> a; double z = 0; int i = 0;
            for (auto& p : r) { int g = (mode==0 ? (z > thr) : (i>=4 && z>thr)); int id = p.first + g*NB; a[id] += p.second; z += w[id]*p.second; used[id]=1; i++; }
            ds.rows.push_back(vector<pair<int,double>>(a.begin(), a.end())); }
        // z here is sum w*x with x=-log(c0/c1): P(1)=sigmoid(z)? sign conv irrelevant for gating
        w = fit(ds, 10, w); int nk=0; for(int u:used) nk+=u;
        printf("round %d cont %.2f q8 %.2f nk %d side %.2f\n", round, loss(ds,w), quant(ds,w,lev8()), nk, side(nk)); fflush(stdout);
    }
}
