// exact-semantics model with N streams; streams defined by child-update rules
#include "common.h"
string ORD = "oeiauyrlhntspgwcmdkfbvzxqj";
vector<int> ORDS = {3, 1, 2, 5};
int KEYMODE = 0; // 0: D+slice+j ; 1: slice+j+D
int NS = 2;
// child rule: given parent streams vals, letter char a, letter index l -> child streams
typedef function<vector<string>(const vector<string>&, char, int)> Rule;
struct Cell { double c0 = 3, c1 = 1; };
double P0 = 3, P1 = 1, INC = 6;
function<void(Cell*,int)> UPD = [](Cell* c, int b) { (b ? c->c1 : c->c0) += INC; };
DS ds; map<string,int> wid;
void run(const vector<string>& root, Rule rule, function<string(const vector<string>&,int,int,int)> wkey) {
    unordered_map<string, Cell> cnt; cnt.reserve(1<<16); wid.clear();
    ds = DS();
    function<void(const vector<string>&)> dfs = [&](const vector<string>& V) {
        const string& s = V[0];
        auto dec = [&](int D, int b) {
            string Ds = to_string(D); int ty = D == 0 ? 0 : D < 0 ? 1 : 2;
            vector<Cell*> up; map<int,double> a;
            for (int j : ORDS) for (int k = 0; k < NS; k++) {
                const string& v = V[k];
                string ck = KEYMODE ? sl(v, j) + to_string(j) + Ds : Ds + sl(v, j) + to_string(j);
                auto it = cnt.find(ck); if (it == cnt.end()) it = cnt.emplace(ck, Cell{P0, P1}).first;
                string wk = to_string(ty) + "," + wkey(V, k, j, ty);
                auto wi = wid.find(wk); int id; if (wi == wid.end()) { id = wid.size(); wid[wk] = id; ds.names.push_back(wk); } else id = wi->second;
                a[id] += log(it->second.c0 / it->second.c1); up.push_back(&it->second);
            }
            for (auto* c : up) UPD(c, b);
            ds.rows.push_back(vector<pair<int,double>>(a.begin(), a.end())); ds.bits.push_back(b); ds.bias.push_back(0);
        };
        for (int l = 0; l <= 26; l++) {
            int bl = l == 0 ? WSET.count(s) > 0 : PSET.count(s + ORD[l - 1]) > 0;
            dec(l, bl);
            if (!bl) continue;
            if (l > 0) dfs(rule(V, ORD[l-1], l));
            int hm = 0; for (int k = l; k < 26; k++) if (PSET.count(s + ORD[k])) { hm = 1; break; }
            dec((~l) >> 3, hm);
            if (!hm) break;
        }
    };
    dfs(root);
    ds.nk = wid.size();
}
// default weight key: j, v<$, !v[j] (stream values: k=0 is $)
string wk_def(const vector<string>& V, int k, int j, int) { return to_string(j) + (V[k] < V[0] ? "1" : "0") + ((int)V[k].size() <= j ? "1" : "0"); }
string wk_own(const vector<string>& V, int k, int j, int) { return to_string(j) + "s" + to_string(k) + ((int)V[k].size() <= j ? "1" : "0"); }
void rep(const char* name) {
    auto w = fit(ds); double c = loss(ds, w);
    double q = quant(ds, w, lev8());
    printf("%-50s K=%d cont=%.2f q8=%.2f +side=%.2f\n", name, ds.nk, c, q, q + side(ds.nk)); fflush(stdout);
}
int main_old(int argc, char** argv) {
    load_words();
    if (argc > 1) ORD = argv[1];
    auto cls = [](int l) { return string(1, l < 7 ? '1' : '0'); };
    NS = 2;
    run({"", "2"}, [&](auto& V, char a, int l) { return vector<string>{V[0] + a, V[1] + cls(l)}; }, wk_def); rep("base");
    KEYMODE = 1;
    run({"", "2"}, [&](auto& V, char a, int l) { return vector<string>{V[0] + a, V[1] + cls(l)}; }, wk_def); rep("base KEY1");
    run({"", "2"}, [&](auto& V, char a, int l) { return vector<string>{V[0] + a, V[1] + string(1, l > 6 ? '1' : '0')}; }, wk_def); rep("base KEY1 l>6");
    KEYMODE = 0;
    NS = 3;
    run({"", "2", ""}, [&](auto& V, char a, int l) { return vector<string>{V[0] + a, V[1] + cls(l), V[1] + a}; }, wk_def); rep("P=A+a shared, root P=''");
    run({"", "2", ""}, [&](auto& V, char a, int l) { return vector<string>{V[0] + a, V[1] + cls(l), V[1] + a}; }, wk_own); rep("P=A+a own");
    KEYMODE = 1;
    run({"", "2", ""}, [&](auto& V, char a, int l) { return vector<string>{V[0] + a, V[1] + cls(l), V[1] + a}; }, wk_def); rep("KEY1 P=A+a shared, root P=''");
    run({"", "2", ""}, [&](auto& V, char a, int l) { return vector<string>{V[0] + a, V[1] + cls(l), V[1] + a}; }, wk_own); rep("KEY1 P=A+a own");
    run({"", "2", ""}, [&](auto& V, char a, int l) { return vector<string>{V[0] + a, V[1] + string(1, l > 6 ? '1' : '0'), V[1] + a}; }, wk_def); rep("KEY1 l>6 P=A+a shared");
}
