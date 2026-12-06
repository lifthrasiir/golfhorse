// ceiling: many inputs, static fitted weights (continuous), no side cost accounting
#include "../opt27/common.h"
#include "fit2.h"
struct C2 { double a=3,b=1; };
string ORD="oeiauyrlhntspgwcmdkfbvzxqj";
unordered_map<string,C2> cnt; map<string,int> wid; DS ds;
vector<int> JS; int USEP, USED, USEB;
int wk(const string& k){auto it=wid.find(k); if(it==wid.end()){int id=wid.size(); wid[k]=id; return id;} return it->second;}
void dec(int D,const string& s,const string& u,const string& p,int b){
  string Ds=to_string(D); int ty=D==0?0:D<0?1:2; map<int,double> a; vector<C2*> up;
  vector<const string*> st={&s,&u}; if(USEP) st.push_back(&p);
  for(int j:JS)for(size_t k=0;k<st.size();k++){const string&v=*st[k]; string ck=Ds+"|"+to_string(k)+sl(v,j)+to_string(j); C2&c=cnt[ck]; up.push_back(&c);
    a[wk(to_string(ty)+","+to_string(k)+","+to_string(j)+((int)v.size()<=j?"1":"0"))]+=log(c.a/c.b);}
  if(USED){ string ck=Ds+"|d"+to_string(min<int>(s.size(),8)); C2&c=cnt[ck]; up.push_back(&c); a[wk(to_string(ty)+"d")]+=log(c.a/c.b);} 
  if(USEB){ a[wk(to_string(ty)+"bias")]+=1; }
  for(auto*c:up)(b?c->b:c->a)+=6;
  ds.rows.push_back(vector<pair<int,double>>(a.begin(),a.end())); ds.bits.push_back(b); ds.bias.push_back(0);
}
void dfs(const string& s,const string& u,const string& p){
  for(int l=0;l<=26;l++){int bl=l==0?WSET.count(s)>0:PSET.count(s+ORD[l-1])>0; dec(l,s,u,p,bl); if(!bl)continue;
    if(l>0){char x=ORD[l-1]; dfs(s+x,u+(l<7?'1':'0'),u+x);} 
    int hm=0;for(int k=l;k<26;k++)if(PSET.count(s+ORD[k])){hm=1;break;} dec((~l)>>3,s,u,p,hm); if(!hm)break;}
}
void go(vector<int> js,int P,int Dd,int B){JS=js;USEP=P;USED=Dd;USEB=B; cnt.clear(); wid.clear(); ds=DS(); dfs("","2",""); ds.nk=wid.size(); auto w=fit2(ds,40);
  printf("J={"); for(int j:js)printf("%d,",j); printf("} P%d D%d B%d K=%d cont %.2f q8 %.2f\n",P,Dd,B,ds.nk,loss(ds,w),quant(ds,w,lev8())); fflush(stdout);}
int main(){ load_words();
  go({1,2,3,5},0,0,0);
  go({0,1,2,3,4,5,6},0,0,0);
  go({0,1,2,3,4,5,6},1,0,0);
  go({0,1,2,3,4,5,6,8},1,1,1);
}
