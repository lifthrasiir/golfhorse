#include "../sim.h"
#include <thread>
#include <atomic>
// mode 0: MAP dual replay; mode 1: diagonal Gaussian ADF online (adpredictor, logistic); mode 2: mode 1 + EP-ish replays (dual with variance)
int main(int c,char**v){
  auto D=load(arg(c,v,"al","_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2"));int N=D.size();
  string fs=arg(c,v,"f","B:1,0:.1,1:1,2:1,3:1,L:.3,u:.5");double damp0=stod(arg(c,v,"d","1")),kap=stod(arg(c,v,"k","1")),m0=stod(arg(c,v,"m0","0"));int per=stoi(arg(c,v,"per","4")),mode=stoi(arg(c,v,"mode","0"));
  vector<string>F;vector<double>C;{stringstream ss(fs);string t;while(getline(ss,t,',')){auto p=t.find(':');F.push_back(t.substr(0,p));C.push_back(stod(t.substr(p+1)));}}
  int J=F.size();vector<int>id(N*J);unordered_map<string,int>M;
  for(int i=0;i<N;i++)for(int j=0;j<J;j++){auto&d=D[i];string k=to_string(j)+"|";const string&n=F[j];int S=d.s.size();bool useK=true;
    auto g=[&](int q){return q<=S?d.s[S-q]:-1;};auto cl=[&](int x){return x<0?"$":x==0?"_":x<7?"v":x<28?"c":"s";};
    stringstream ss(n);string t;string e;while(getline(ss,t,'+')){
      if(t=="B");else if(t=="G"){useK=false;e+=d.K<0?"M":"L";}else if(t=="C"){useK=false;e+=d.K<0?"M":cl(d.K);}else if(t=="Z"){useK=false;e+=d.K<0?"M":"Z"+to_string(d.K/4);}
      else if(t=="L")e+="L"+to_string(d.L);else if(t=="L3")e+="L"+to_string(min(d.L,3));else if(t=="L2")e+="L"+to_string(d.L/2);
      else if(t=="u")e+="u"+to_string(d.u);else if(t[0]=='s')e+="s"+to_string(g(t[1]-'0'));
      else if(t[0]=='v'){int o=t[1]-'0';for(int q=1;q<=o;q++)e+=cl(g(q));}
      else if(t[0]=='w')e+=cl(g(t[1]-'0'));
      else if(t=="f")e+="f"+(S?to_string(d.s[0]):"");else if(t=="f2")e+="F"+(S?to_string(d.s[0]):"")+","+(S>1?to_string(d.s[1]):"");else if(t=="p")e+="p"+to_string(d.prev);else if(t=="P")e+=d.prev<0?"0":"1";
      else if(t=="c")e+=d.K>=0&&count(d.s.begin(),d.s.end(),d.K)?"c1":"c0";
      else if(t=="l")e+="l"+to_string(d.l);else if(t=="l4")e+="l"+to_string(d.l/4);
      else if(t=="r")e+=d.K==g(1)?"r1":"r0"; else if(t=="r2")e+=d.K==g(2)?"r1":"r0";
      else if(isdigit(t[0])){int o=t[0]-'0';for(int q=1;q<=min(o,S);q++)e+=to_string(g(q))+",";}
      else {fprintf(stderr,"bad %s\n",t.c_str());return 1;}e+="/";}
    if(useK)k+=to_string(d.K)+"|";k+=e;id[i*J+j]=M.emplace(k,M.size()).first->second;}
  int W=M.size();bool dump=true;string dn=arg(c,v,"o","");vector<double>lo(N);const double PI8=M_PI/8;double B=log2(142);
  auto run=[&](const vector<double>&X,bool pr,double ab){vector<double>C(X.begin(),X.begin()+J);double kap=X[J],m0=X[J+1];
    vector<double>w(W,0),A(N,0),V,PR;double q=0;for(double x:C)q+=x;double damp=damp0/(1+q*.25);double tot=0,ek=0,mk=0;
    if(mode){PR.resize(W);for(int i=0;i<N;i++)for(int j=0;j<J;j++)PR[id[i*J+j]]=1/C[j];}
    vector<double>w0(N,0);// site precision
    auto tr=[&](int i){int*p=&id[i*J];double t=m0;for(int j=0;j<J;j++)t+=w[p[j]];double g=(D[i].b-1/(1+exp(-t))-A[i])*damp;A[i]+=g;for(int j=0;j<J;j++)w[p[j]]+=C[j]*g;};
    for(int i=0;i<N;i++){int*p=&id[i*J];double t=m0,S=0;for(int j=0;j<J;j++)t+=w[p[j]];
      if(mode){for(int j=0;j<J;j++)S+=1/PR[p[j]];}
      double k=mode?1/sqrt(1+kap*PI8*S):1,z=k*t;if(dump)lo[i]=z;double s=1/(1+exp(-z)),co=-log2(D[i].b?s:1-s);tot+=co;if(D[i].K==0)ek+=co;if(D[i].K<0)mk+=co;
      if(tot>ab*B)return 1e9;
      if(mode!=1)tr(i);
      if(mode==1){double g=k*(D[i].b-s),ga=k*k*s*(1-s);for(int j=0;j<J;j++){double vv=1/PR[p[j]];w[p[j]]+=vv*g;PR[p[j]]=1/(vv-vv*vv*ga);}}
      if(mode==2){double ga=s*(1-s);for(int j=0;j<J;j++)PR[p[j]]+=ga;}
      if(mode!=1&&(per==1||(D[i].b&&per==2)||(per==3&&D[i].K==0)||(per==4&&D[i].K==0&&D[i].b)))for(int k=i;k>=0;k--)tr(k);}
    if(pr)printf("%.2f E=%.1f M=%.1f W=%d\n",tot/B,ek/B,mk/B,W);return tot/B;};
  auto X=C;X.push_back(kap);X.push_back(m0);double best=run(X,true,1e9);if(dn.size()){ofstream f(dn,ios::binary);f.write((char*)lo.data(),8*N);}dump=false;
  auto T0=chrono::steady_clock::now();double TL=stod(arg(c,v,"tl","0"));auto el=[&]{return chrono::duration<double>(chrono::steady_clock::now()-T0).count();};
  vector<double>st(X.size(),2);while(el()<TL){for(size_t j=0;j<X.size()&&el()<TL;j++){if(X[j]==0||st[j]<1.07||(j==(size_t)J&&!mode))continue;bool ok=false;for(double m:{st[j],1/st[j]}){auto x=X;x[j]*=m;double y=run(x,false,best);if(y<best-1e-2){best=y;X=x;ok=true;break;}}if(!ok)st[j]=sqrt(st[j]);}
    bool alive=false;for(size_t j=0;j<X.size();j++)alive|=X[j]!=0&&st[j]>=1.07&&!(j==(size_t)J&&!mode);if(!alive)break;}
  if(TL>0){printf("%.2f f=",best);for(int j=0;j<J;j++)printf("%s%s:%.3g",j?",":"",F[j].c_str(),X[j]);printf(" k=%.3g m0=%.3g (%.0fs)\n",X[J],X[J+1],el());}
}
