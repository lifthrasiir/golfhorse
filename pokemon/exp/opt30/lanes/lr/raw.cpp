// full Bernoulli sets without M decisions: every node tests all letters; cost corrected by nonempty normaliser
#include "../sim.h"
struct RD{int K,b,node,u,V;VI s;};
static vector<RD> R;static int nn=0;
static void wk(Trie*t,VI&s,int u,int V){int nd=nn++;for(int l=0;l<(int)AL.size();l++){bool b=t->c.count(l);R.push_back({l,b,nd,u,V,s});if(b&&l){s.push_back(l);wk(t->c[l],s,(3*u%9)^(l<V),V);s.pop_back();}}}
int main(int c,char**v){AL=cps(arg(c,v,"al","_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2"));int V=7;
  {map<string,int>id;for(size_t i=0;i<AL.size();i++)id[AL[i]]=i;ifstream f("/home/user/entry2/pokemon/pokemon.txt");string w;Trie*T=new Trie;while(getline(f,w)){if(w.empty())continue;Trie*t=T;for(auto&x:cps(w)){int k=id.at(x);if(!t->c[k])t->c[k]=new Trie;t=t->c[k];}t->c[0]=nullptr;}VI s;wk(T,s,0,V);}
  int N=R.size();printf("N=%d nodes=%d\n",N,nn);
  double bi=0;for(double i0:{2.,4.,8.})for(double inc:{1.,2.,3.}){
  unordered_map<string,array<double,2>>F;vector<array<double,7>>Z(N);
  for(int i=0;i<N;i++){auto&d=R[i];int y=d.s.size();int js[7]={0,2,~y,d.u-20,1,-y,3};vector<string>ks;
   for(int k=0;k<7;k++){int j=js[k];Z[i][k]=0;if(y&&j>y)continue;string s;if(j>=0&&y)for(int q=max(0,y-j);q<y;q++)s+=AL[d.s[q]];s+=to_string(d.K)+to_string(j);auto it=F.emplace(s,array<double,2>{i0,1}).first;Z[i][k]=log(it->second[1]/it->second[0]);ks.push_back(s);}
   for(auto&s:ks)F[s][d.b]+=d.b?inc:1;}
  // fit weights by gradient (in-sample)
  double w[7]={-.8,.2,.35,.45,.52,.58,.63};double lr=2e-6;double raw,cor,best=1e9;
  auto ev=[&](double*w,double&raw,double&cor){raw=cor=0;double lp0=0;int cur=-1;vector<double>pn;
    for(int i=0;i<N;i++){double t=0;for(int k=0;k<7;k++)t+=w[k]*Z[i][k];double p=1/(1+exp(-t));if(R[i].node!=cur){cur=R[i].node;}
      raw-=log2(R[i].b?p:1-p);pn.push_back(1-p);}
    unordered_map<int,double>P0;for(int i=0;i<N;i++){auto it=P0.emplace(R[i].node,1).first;it->second*=pn[i];}for(auto&x:P0)cor+=log2(1-x.second);raw/=log2(142);cor/=log2(142);return raw+cor;};
  best=ev(w,raw,cor);double r0=raw,c0=cor;double st=.1;while(st>.004){bool ch=false;for(int k=0;k<7;k++)for(double s:{st,-st}){w[k]+=s;double e=ev(w,raw,cor);if(e<best-1e-3){best=e;ch=true;}else w[k]-=s;}if(!ch)st/=2.5;}
  ev(w,raw,cor);printf("i0=%g inc=%g start %.1f%+.1f fit raw %.1f corr %.1f total %.1f w:",i0,inc,r0,c0,raw,cor,raw+cor);for(double x:w)printf(" %.2f",x);puts("");fflush(stdout);}
}
