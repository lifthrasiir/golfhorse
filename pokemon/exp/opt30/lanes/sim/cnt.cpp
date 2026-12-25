#include "sim.h"
// exact-ish replica of count model; dumps logit of b=1 per decision
int main(int c,char**v){auto D=load(arg(c,v,"al","_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2"));int N=D.size();
 unordered_map<string,array<double,2>>F;double tot=0,ek=0,mk=0;vector<double>o(N),bb(N);
 for(int i=0;i<N;i++){auto&d=D[i];int y=d.s.size();int js[7]={0,2,~y,d.u-20,1,-y,3};double t=0;vector<string>ks;
  for(int k=0;k<7;k++){int j=js[k];if(y&&j>y)continue;string s;
    if(j>=0&&y)for(int q=max(0,y-j);q<y;q++)s+=AL[d.s[q]];
    string js_=(y==0&&(k==5))?"NaN":to_string(j);if(y==0&&k==3&&0)js_="NaN";
    s+=to_string(d.K)+js_;auto it=F.emplace(s,array<double,2>{2,1}).first;t+=(pow(k,.2)-.8)*log(it->second[1]/it->second[0]);ks.push_back(s);}
  for(auto&s:ks)F[s][d.b]+=1+d.b;
  o[i]=t;double co=log2(1+exp(d.b?-t:t));tot+=co;if(d.K==0)ek+=co;if(d.K<0)mk+=co;}
 double B=log2(142);printf("%.2f E=%.1f M=%.1f\n",tot/B,ek/B,mk/B);ofstream f("cnt.bin",ios::binary);f.write((char*)o.data(),8*N);
 for(int i=0;i<N;i++)bb[i]=D[i].b;ofstream g("b.bin",ios::binary);g.write((char*)bb.data(),8*N);}
