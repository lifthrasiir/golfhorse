// two-level scan: class decision V before scanning vowels
#include "../opt27/common.h"
#include "fit2.h"
int ORDS[4]={3,1,2,5}; string ORD="oeiauyrlhntspgwcmdkfbvzxqj"; int NV=6; int VMODE;
struct C2{double a=3,b=1;}; unordered_map<string,C2> cnt; map<string,int> wid; DS ds;
int wk(const string&k){auto it=wid.find(k);if(it==wid.end()){int id=wid.size();wid[k]=id;return id;}return it->second;}
void dec(int D,int ty,const string&s,const string&u,int b){ string Ds=to_string(D); map<int,double>a; vector<C2*>up;
  for(int j:ORDS)for(int k=0;k<2;k++){const string&v=k?u:s; string ck=Ds+sl(v,j)+to_string(j); C2&c=cnt[ck]; up.push_back(&c);
    a[wk(to_string(ty)+","+to_string(j)+(v<s?"1":"0")+((int)v.size()<=j?"1":"0"))]+=log(c.a/c.b);}
  for(auto*c:up)(b?c->b:c->a)+=6; ds.rows.push_back(vector<pair<int,double>>(a.begin(),a.end())); ds.bits.push_back(b); ds.bias.push_back(0);}
bool has(const string&s,int l){return PSET.count(s+ORD[l-1])>0;}
void dfs(const string&s,const string&u){
  int e=WSET.count(s)>0; dec(0,0,s,u,e);
  int pos=1, last=0;
  if(e){ int hm=0; for(int k=1;k<=26;k++) if(has(s,k)){hm=1;break;} dec(-1,1,s,u,hm); if(!hm) return; }
  while(true){
    int nx=0; for(int k=pos;k<=26;k++) if(has(s,k)){nx=k;break;}
    if(pos<=NV){ int isv = nx<=NV; dec(VMODE==1?-9:-9-pos,3,s,u,isv); if(!isv) pos=NV+1; }
    for(int k=pos;k<nx;k++) dec(k,2,s,u,0);
    dec(nx,2,s,u,1);
    dfs(s+ORD[nx-1],u+(nx<=NV?'1':'0'));
    pos=nx+1; int hm=0; for(int k=pos;k<=26;k++) if(has(s,k)){hm=1;break;}
    dec((~nx)>>3,1,s,u,hm); if(!hm) return;
  }
}
int main(){load_words(); for(int vm:{1,2}){VMODE=vm; cnt.clear();wid.clear();ds=DS(); dfs("","2"); ds.nk=wid.size(); auto w=fit2(ds); double q=quant(ds,w,lev8());
  printf("vmode %d decs %zu K=%d cont %.2f q8 %.2f +side %.2f\n",vm,ds.bits.size(),ds.nk,loss(ds,w),q,q+side(ds.nk));}}
