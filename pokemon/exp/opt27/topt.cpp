// Tied continuous table optimum: T[k+off[kind]]
#include "ev27.h"
#include <map>
map<string,string> A;
string g(const string&k,const string&d){return A.count(k)?A[k]:d;}
Evaluator E;
int main(int argc,char**argv){
  load_words();
  for(int i=1;i<argc;i++){string s=argv[i];auto e=s.find('=');A[s.substr(0,e)]=s.substr(e+1);}
  E.m.alpha=utf8_chars(g("alpha","_oyiaeulrhntdsbkpfgmcwzxvqjé'.-♂ 2♀"));
  E.m.ctx=parse_ctx(g("ctx","u,2,0,1,~,-,3"));
  E.m.vT=stoi(g("vT","7"));E.m.mShift=stoi(g("ms","3"));E.m.uOff=stoi(g("uoff","20"));E.m.utype=stoi(g("ut","0"));
  int off[3]={stoi(g("oL","0")),stoi(g("oM","1")),stoi(g("oE","2"))};
  E.build_trie();
  int n=E.m.ctx.size(); int T=n+max(off[0],max(off[1],off[2]));
  string d=g("digs","861757989"); vector<double> w(T); for(int i=0;i<T;i++) w[i]=(d[i]-'0')/7.-.6;
  E.fixedW=true;
  auto setw=[&](){for(int q=0;q<3;q++)for(int k=0;k<n;k++)E.wtab[q][k]=w[k+off[q]];};
  setw(); double best=E.run();
  for(double st:{0.1,0.05,0.02,0.01}){
    bool imp=true;
    while(imp){imp=false;
      for(int i=0;i<T;i++)for(int sg:{-1,1}){for(;;){w[i]+=sg*st;setw();double r=E.run();if(r<best-1e-7){best=r;imp=true;}else{w[i]-=sg*st;break;}}}
    }
  }
  printf("TIED %.4f lo=%.4f T:",best,E.lo);for(double x:w)printf(" %.3f",x);printf("\n");
}
