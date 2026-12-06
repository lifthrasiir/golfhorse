// Continuous 3-kind weight optimum (lower bound) for a model variant.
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
  E.m.vT=stoi(g("vT","7"));E.m.mShift=stoi(g("ms","3"));E.m.uOff=stoi(g("uoff","20"));E.m.utype=stoi(g("ut","0"));E.m.sse=stod(g("sse","1"));E.m.dec=stod(g("dec","1"));for(int q=0;q<3;q++){E.m.ik0[q]=stod(g("a"+to_string(q),"1"));E.m.ik1[q]=stod(g("b"+to_string(q),"2"));}
  E.m.p0=stod(g("p0","2"));E.m.p1=stod(g("p1","1"));E.m.i0=stod(g("i0","1"));E.m.i1=stod(g("i1","2"));
  E.build_trie();
  int n=E.m.ctx.size();
  E.m.digs="861757989"; E.m.div=7; E.m.off=.6;
  // init from digits if n==7
  for(int q=0;q<3;q++)for(int k=0;k<n;k++) E.wtab[q][k]=0.2;
  if(n>=7){int offs[3]={0,1,2};for(int q=0;q<3;q++)for(int k=0;k<7;k++)E.wtab[q][k]=(E.m.digs[k+offs[q]]-'0')/7.-.6; for(int q=0;q<3;q++)for(int k=7;k<n;k++)E.wtab[q][k]=0;}
  E.fixedW=true;
  double best=E.run();
  for(double st:{0.2,0.1,0.05,0.02}){
    bool imp=true;
    while(imp){imp=false;
      for(int q=0;q<3;q++)for(int k=0;k<n;k++){
        for(int sg:{-1,1}){
          for(;;){E.wtab[q][k]+=sg*st;double r=E.run();if(r<best-1e-7){best=r;imp=true;}else{E.wtab[q][k]-=sg*st;break;}}
        }
      }
    }
  }
  printf("CONT %.4f lo=%.4f W:",best,E.lo);
  for(int q=0;q<3;q++){printf(" [");for(int k=0;k<n;k++)printf("%.2f ",E.wtab[q][k]);printf("]");}
  printf("\n");
}
