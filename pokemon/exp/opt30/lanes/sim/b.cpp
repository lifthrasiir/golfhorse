#include "sim.h"
#include <thread>
#include <atomic>
// coordinate search on prior variances, dual logistic with replay
int main(int c,char**v){
  auto D=load(arg(c,v,"al","_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2"));int N=D.size();
  string fs=arg(c,v,"f","B:1,0:.1,1:1,2:1,3:1,L:.3,u:.5");double damp0=stod(arg(c,v,"d","1"));int per=stoi(arg(c,v,"per","3")),passes=stoi(arg(c,v,"p","1"));int rounds=stoi(arg(c,v,"r","0"));
  vector<string>F;vector<double>C;{stringstream ss(fs);string t;while(getline(ss,t,',')){auto p=t.find(':');F.push_back(t.substr(0,p));C.push_back(stod(t.substr(p+1)));}}
  int J=F.size();vector<int>id(N*J);unordered_map<string,int>M;
  for(int i=0;i<N;i++)for(int j=0;j<J;j++){auto&d=D[i];string k=to_string(j)+"|"+to_string(d.K)+"|";const string&n=F[j];int S=d.s.size();
    auto g=[&](int q){return q<=S?d.s[S-q]:-1;};
    // tokens separated by '+': each adds to the key
    stringstream ss(n);string t;while(getline(ss,t,'+')){
      if(t=="B");else if(t=="G")k=to_string(j)+"|"+(d.K<0?"M":"L");else if(t=="L")k+="L"+to_string(d.L);else if(t=="L1")k+="L"+to_string(min(d.L,1));else if(t=="L3")k+="L"+to_string(min(d.L,3));else if(t=="L2")k+="L"+to_string(d.L/2);
      else if(t=="u")k+="u"+to_string(d.u);else if(t[0]=='s'){k+="s"+to_string(g(t[1]-'0'));}
      else if(t[0]=='v'){int o=t[1]-'0';for(int q=1;q<=o;q++)k+=q>S?"$":g(q)<7?"1":"0";}
      else if(t[0]=='w'){int q=t[1]-'0';k+=q>S?"$":g(q)<7?"1":"0";}
      else if(t=="f")k+="f"+(S?to_string(d.s[0]):"");else if(t=="p")k+="p"+to_string(d.prev);else if(t=="P")k+=d.prev<0?"0":"1";
      else if(t=="c")k+=d.K>=0&&count(d.s.begin(),d.s.end(),d.K)?"c1":"c0"; // letter already used
      else if(t=="l")k+="l"+to_string(d.l);
      else if(isdigit(t[0])){int o=t[0]-'0';for(int q=1;q<=min(o,S);q++)k+=to_string(g(q))+",";}
      else {fprintf(stderr,"bad %s\n",t.c_str());return 1;}}
    id[i*J+j]=M.emplace(k,M.size()).first->second;}
  int W=M.size();bool dump=false;string dn=arg(c,v,"o","");vector<double>lo(N);
  auto run=[&](vector<double>C,bool pr){vector<double>w(W,0),A(N,0);double q=0;for(double x:C)q+=x;double damp=damp0/(1+q*.25);double tot=0,ek=0,mk=0;
    auto tr=[&](int i){int*p=&id[i*J];double t=0;for(int j=0;j<J;j++)t+=w[p[j]];double g=(D[i].b-1/(1+exp(-t))-A[i])*damp;A[i]+=g;for(int j=0;j<J;j++)w[p[j]]+=C[j]*g;};
    for(int i=0;i<N;i++){int*p=&id[i*J];double t=0;for(int j=0;j<J;j++)t+=w[p[j]];if(dump)lo[i]=t;double s=1/(1+exp(-t));double co=-log2(D[i].b?s:1-s);tot+=co;if(D[i].K==0)ek+=co;if(D[i].K<0)mk+=co;tr(i);
      if(per==1||(D[i].b&&per==2)||(per==3&&D[i].K==0)||(per==4&&D[i].K==0&&D[i].b))for(int z=0;z<passes;z++)for(int k=i;k>=0;k--)tr(k);}
    if(dump&&dn.size()){ofstream f(dn,ios::binary);f.write((char*)lo.data(),8*N);}double B=log2(142);if(pr)printf("%.2f E=%.1f M=%.1f W=%d\n",tot/B,ek/B,mk/B,W);return tot/B;};
  dump=true;double best=run(C,true);dump=false;double step=2;
  auto T0=chrono::steady_clock::now();double TL=stod(arg(c,v,"tl","25"));
  for(int r=0;r<rounds;r++){bool ch=false;if(chrono::duration<double>(chrono::steady_clock::now()-T0).count()>TL)break;
    vector<vector<double>>cand;for(int j=0;j<J;j++)for(double m:{step,1/step}){auto x=C;x[j]*=m;cand.push_back(x);}
    vector<double>res(cand.size());atomic<int>nx{0};vector<thread>T;int th=stoi(arg(c,v,"t","4"));for(int t=0;t<th;t++)T.emplace_back([&]{for(int k;(k=nx++)<(int)cand.size();)res[k]=run(cand[k],false);});for(auto&t:T)t.join();
    // combine all improving moves, fall back to best single
    auto x=C;int bi=min_element(res.begin(),res.end())-res.begin();for(int j=0;j<J;j++){int k=res[2*j]<res[2*j+1]?2*j:2*j+1;if(res[k]<best)x[j]=cand[k][j];}
    double y=run(x,false);if(y<best&&y<=res[bi]){best=y;C=x;ch=true;}else if(res[bi]<best){best=res[bi];C=cand[bi];ch=true;}
    if(!ch){step=sqrt(step);if(step<1.15)break;}
  }
  printf("%.2f ",best);for(int j=0;j<J;j++)printf("%s:%.3g,",F[j].c_str(),C[j]);puts("");
}
