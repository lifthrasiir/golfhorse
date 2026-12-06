// phantom updates: after M=0, remaining letters' L cells updated with b=0 (free)
#include "../opt27/common.h"
#include "fit2.h"
int ORDS[4]={3,1,2,5}; string ORD="oeiauyrlhntspgwcmdkfbvzxqj";
struct C2{double a=3,b=1;}; unordered_map<string,C2> cnt; map<string,int> wid; DS ds; int PM; double PINC;
int wk(const string&k){auto it=wid.find(k);if(it==wid.end()){int id=wid.size();wid[k]=id;return id;}return it->second;}
void dec(int D,const string&s,const string&u,int b,bool ph=false){ int ty=D==0?0:D<0?1:2; string Ds=to_string(D); map<int,double>a; vector<C2*>up;
  for(int j:ORDS)for(int k=0;k<2;k++){const string&v=k?u:s; string ck=Ds+sl(v,j)+to_string(j); C2&c=cnt[ck]; up.push_back(&c);
    a[wk(to_string(ty)+","+to_string(j)+(v<s?"1":"0")+((int)v.size()<=j?"1":"0"))]+=log(c.a/c.b);}
  for(auto*c:up)(b?c->b:c->a)+=ph?PINC:6; if(ph) return; ds.rows.push_back(vector<pair<int,double>>(a.begin(),a.end())); ds.bits.push_back(b); ds.bias.push_back(0);}
void dfs(const string&s,const string&u){
  for(int l=0;l<=26;l++){int bl=l==0?WSET.count(s)>0:PSET.count(s+ORD[l-1])>0; dec(l,s,u,bl); if(!bl)continue;
    if(l>0)dfs(s+ORD[l-1],u+(l<7?'1':'0'));
    int hm=0;for(int k=l;k<26;k++)if(PSET.count(s+ORD[k])){hm=1;break;} dec((~l)>>3,s,u,hm); if(!hm){ if(PM==1 || (PM==2&&l>0)) for(int k=l+1;k<=26;k++) dec(k,s,u,0,true); break;}}}
int main(){load_words(); for(int pm:{0,1,2}) for(double pi:{6.,3.,1.5}){ if(pm==0&&pi!=6.) continue; PM=pm;PINC=pi;cnt.clear();wid.clear();ds=DS();dfs("","2");ds.nk=wid.size();auto w=fit2(ds);double q=quant(ds,w,lev8());
  printf("PM %d PINC %g K=%d cont %.2f q8 %.2f +side %.2f\n",pm,pi,ds.nk,loss(ds,w),q,q+side(ds.nk)); fflush(stdout);}}
