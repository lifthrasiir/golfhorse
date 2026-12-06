// order children by model's own predicted probability (greedy), iterate weights
#include "../opt27/common.h"
#include "fit2.h"
int ORDS[4]={3,1,2,5}; string ORD="oeiauyrlhntspgwcmdkfbvzxqj";
struct C2{double a=3,b=1;}; unordered_map<string,C2> cnt; map<string,int> wid; DS ds; vector<double> W; int MODE;
int wk(const string&k){auto it=wid.find(k);if(it==wid.end()){int id=wid.size();wid[k]=id;return id;}return it->second;}
void inputs(const string&Ds,int ty,const string&s,const string&u,map<int,double>&a,vector<C2*>*up){
  for(int j:ORDS)for(int k=0;k<2;k++){const string&v=k?u:s; string ck=Ds+"|"+sl(v,j)+to_string(j); C2*c; if(up) c=&cnt[ck]; else { auto it=cnt.find(ck); static C2 dflt; c=it==cnt.end()?&dflt:&it->second; } if(up) up->push_back(c);
    a[wk(to_string(ty)+","+to_string(j)+(v<s?"1":"0")+((int)v.size()<=j?"1":"0"))]+=log(c->a/c->b);} }
void dec(const string&Ds,int ty,const string&s,const string&u,int b){ map<int,double>a; vector<C2*>up; inputs(Ds,ty,s,u,a,&up);
  for(auto*c:up)(b?c->b:c->a)+=6; ds.rows.push_back(vector<pair<int,double>>(a.begin(),a.end())); ds.bits.push_back(b); ds.bias.push_back(0);}
void dfs(const string&s,const string&u){
  string o=ORD;
  if(MODE&&W.size()){ map<char,double> z; for(char x:o){ map<int,double> a; inputs(string(1,x),2,s,u,a,nullptr); double zz=0; for(auto&p:a) zz+=(p.first<(int)W.size()?W[p.first]:0)*p.second; z[x]=zz; }
    stable_sort(o.begin(),o.end(),[&](char x,char y){return z[x]<z[y];}); }
  o="_"+o;
  for(int l=0;l<27;l++){ char x=o[l]; int bl=x=='_'?WSET.count(s)>0:PSET.count(s+x)>0;
    dec(string(1,x),x=='_'?0:2,s,u,bl); if(!bl)continue;
    if(x!='_') dfs(s+x,u+(strchr("aeiouy",x)?'1':'0'));
    int hm=0; for(int k=l+1;k<27;k++){char y=o[k]; if(y=='_'?WSET.count(s)>0:PSET.count(s+y)>0){hm=1;break;}}
    dec("M"+to_string(l/8),1,s,u,hm); if(!hm)break; } }
int main(){load_words(); for(int m:{0,1}){MODE=m; W.clear(); for(int r=0;r<(m?4:1);r++){cnt.clear();wid.clear();ds=DS();dfs("","2");ds.nk=wid.size();auto w=fit2(ds);double q=quant(ds,w,lev8());
  printf("mode %d round %d decs %zu cont %.2f q8 %.2f +side %.2f\n",m,r,ds.bits.size(),loss(ds,w),q,q+side(ds.nk)); fflush(stdout); W=w;}}}
