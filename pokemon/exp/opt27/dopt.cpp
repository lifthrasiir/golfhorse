// Digit-table (+ optional ctx permutation) optimizer on exact evaluator.
// args: key=value ... alpha= ctx= digs= div= off= oL= oM= oE= vT= ms= p0= p1= i0= i1= perm=0|1 uoff=
#include "ev27.h"
#include <map>
map<string,string> A;
string g(const string&k,const string&d){return A.count(k)?A[k]:d;}
Evaluator E;
double ev(){double r=E.run(); if(E.lo>=0.3332) r+=0; return r;}
double descend(string& d){
  E.m.digs=d; double best=ev(); bool imp=true;
  while(imp){imp=false; for(size_t k=0;k<d.size();k++){char o=d[k],bc=o; for(char c='0';c<='9';c++){if(c==o)continue; d[k]=c;E.m.digs=d;double s=ev(); if(s<best-1e-9){best=s;bc=c;imp=true;}} d[k]=bc;} }
  E.m.digs=d; return best;
}
int main(int argc,char**argv){
  load_words();
  for(int i=1;i<argc;i++){string s=argv[i];auto e=s.find('=');A[s.substr(0,e)]=s.substr(e+1);}
  E.m.alpha=utf8_chars(g("alpha","_oyiaeulrhntdsbkpfgmcwzxvqjé'.-♂ 2♀"));
  E.m.ctx=parse_ctx(g("ctx","u,2,0,1,~,-,3"));
  E.m.div=stod(g("div","7"));E.m.off=stod(g("off",".6"));
  E.m.oL=stoi(g("oL","0"));E.m.oM=stoi(g("oM","1"));E.m.oE=stoi(g("oE","2"));
  E.m.vT=stoi(g("vT","7"));E.m.mShift=stoi(g("ms","3"));E.m.uOff=stoi(g("uoff","20"));E.m.utype=stoi(g("ut","0"));
  E.m.p0=stod(g("p0","2"));E.m.p1=stod(g("p1","1"));E.m.i0=stod(g("i0","1"));E.m.i1=stod(g("i1","2"));
  int n=E.m.ctx.size(); int T=n+max(E.m.oL,max(E.m.oM,E.m.oE));
  string d=g("digs",string(T,'5')); if((int)d.size()<T) d+=string(T-d.size(),'5'); d=d.substr(0,T);
  E.build_trie();
  E.m.digs=d; double r0=ev();
  double b=descend(d);
  printf("init=%.4f desc=%.4f digs=%s lo=%.4f\n",r0,b,d.c_str(),E.lo);
  if(g("perm","0")=="1"){
    bool imp=true; vector<int> bc=E.m.ctx;
    while(imp){imp=false;
      for(int a=0;a<n;a++)for(int c=a+1;c<n;c++){
        auto ctx=bc; swap(ctx[a],ctx[c]); E.m.ctx=ctx; string d2=d;
        // permute digits too for the swapped weights is not simple (overlap); just descend
        double s=descend(d2);
        if(s<b-1e-9){b=s;d=d2;bc=ctx;imp=true;printf("  perm improve %.4f digs=%s\n",b,d.c_str());fflush(stdout);}
      }
    }
    E.m.ctx=bc;
    printf("ctx=");for(int x:bc){if(x==C_U)printf("u,");else if(x==C_NL)printf("-L,");else if(x==C_TL)printf("~L,");else printf("%d,",x);}printf("\n");
  }
  E.m.digs=d; double rf=ev();
  printf("FINAL %.4f digs=%s lo=%.4f\n",rf,d.c_str(),E.lo);
}
