// class-free lists: no A parameter. code offset vs 331: -16 with "~l/9-A"-> other j ; print best pairs
#include "gm.h"
#define J(e) [](double y,double A,double l,bool b)->double{return e;}
#define N(x) ((x)!=(x)?0:(x))
#define n(x) (~(int)N(x))
int main(){loadtrie();GM m;m.set("_iyeauokvnblcgdsrwhtfmpzqx.'é -2j♀♂");vector<GM::J> base=m.js;struct V{const char*s;GM::J f;};
 vector<V> v={{"~l/9",J(n(l)/9.)},{"b/2-y",J(b/2.-y)},{"b-y",J(b-y)},{"b/9-y",J(b/9.-y)},{"b-9",J(b-9.)},{"-b",J(-(double)b)},{"0",J(0)},{"4",J(4)},{"5",J(5)},{"b/2",J(b/2.)},{"~l/9-y",J(n(l)/9.-y)},{"~l/9-b",J(n(l)/9.-b)},{"~l/40-b",J(n(l)/40.-b)},{"~l",J(n(l))},{"~l/2",J(n(l)/2.)},{"~l/4",J(n(l)/4.)},{"~l/40-y",J(n(l)/40.-y)},{"b/2+1",J(b/2.+1)},{"b/2+2",J(b/2.+2)},{"2-b/2",J(2-b/2.)},{"1-b/2",J(1-b/2.)},{"y/2",J(y/2)},{"~y/9",J(n(y)/9.)},{"-y/2",J(-y/2)},{"~y/2",J(n(y)/2.)},{"y&1",J((int)N(y)&1)}};
 vector<pair<double,string>> o;auto go=[&](vector<GM::J> a,double L,string s){for(int ms:{3,4,5})for(double cu:{1.4,1.6,1.8,2.}){m.ms=ms;m.cu=cu;m.js=a;m.lim=1e18;o.push_back({m.run()+L,s+" ms"+to_string(ms)+" cu"+to_string(cu)});}};
 vector<GM::J> B(base.begin()+1,base.end());go(B,-23,"none");for(auto&q:v){auto a=B;a.push_back(q.f);go(a,-22+strlen(q.s),q.s);for(auto&w:v)if(&w>&q){auto d=a;d.push_back(w.f);m.ms=4;m.cu=1.8;m.js=d;o.push_back({m.run()-21+strlen(q.s)+strlen(w.s),string(q.s)+","+w.s});}}
 sort(o.begin(),o.end());for(int i=0;i<15;i++)printf("%.2f %s\n",o[i].first,o[i].second.c_str());puts("ref 2281.44");}
