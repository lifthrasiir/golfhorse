#include "gm.h"
#define J(e) [](double y,double A,double l,bool b)->double{return e;}
#define N(x) ((x)!=(x)?0:(x))
int main(int c,char**v){loadtrie();GM m;m.set(v[2]);double cut=atof(v[3]);string f=v[1];ifstream t(f+".txt"),b(f+".bin",ios::binary);int n;t>>n;string e;vector<double> r(n);getline(t,e);
 struct V{const char*s;int len;bool neg;GM::J f;};vector<V> V_={{"~l/9-A",0,0,J(~(int)N(l)/9.-A)},{"~l/9+A",0,0,J(~(int)N(l)/9.+A)},{"A-l*9",-2,1,J(A-l*9)},{"A-20",-3,1,J(A-20)},{"~A",-5,1,J(~(int)N(A))},{"-A",-5,1,J(-A)}};
 while(getline(t,e)){b.read((char*)r.data(),n*8);m.AT=r.data();for(auto&q:V_){m.neg=q.neg;m.js[0]=q.f;double L=(int)e.size()+q.len;m.lim=(cut-L)*log(142.);double x=m.run();if(m.bits>m.lim||x+L>cut)continue;printf("%.2f %.2f %s | %s\n",x+L,x,e.c_str(),q.s);fflush(stdout);}}}
