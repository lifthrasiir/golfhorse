// general exact-ish simulator of the current model with pluggable traversal order
#include "../opt27/common.h"
#include "fit2.h"
int ORDS[4] = {3,1,2,5};
struct C2 { double a=3,b=1; };
struct Sim {
  unordered_map<string,C2> cnt; map<string,int> wid; DS ds; vector<string> meta;
  function<string(const string&)> ordf; int keyLetter = 0; // 0: D=position, 1: D=letter code
  function<string(const string&,const string&,int,int)> extraKey; // optional extra input key (s,u,D,ty) -> "" none
  int wk(const string& k){auto it=wid.find(k); if(it==wid.end()){int id=wid.size(); wid[k]=id; return id;} return it->second;}
  void dec(int D, int Dpos, const string& s, const string& u, int b){
    string Ds=to_string(D); int ty=Dpos==0?0:Dpos<0?1:2; map<int,double> a; vector<C2*> up;
    for(int j:ORDS)for(int k=0;k<2;k++){const string&v=k?u:s; string ck=Ds+sl(v,j)+to_string(j); C2&c=cnt[ck]; up.push_back(&c);
      a[wk(to_string(ty)+","+to_string(j)+(v<s?"1":"0")+((int)v.size()<=j?"1":"0"))]+=log(c.a/c.b);}
    if(extraKey){ string ek=extraKey(s,u,D,ty); if(ek.size()){ C2&c=cnt["X"+ek]; up.push_back(&c); a[wk("X"+to_string(ty))]+=log(c.a/c.b);} }
    for(auto*c:up)(b?c->b:c->a)+=6;
    ds.rows.push_back(vector<pair<int,double>>(a.begin(),a.end())); ds.bits.push_back(b); ds.bias.push_back(0);
  }
  void dfs(const string& s, const string& u){
    string o=ordf(s);
    for(int l=0;l<=26;l++){ int bl=l==0?WSET.count(s)>0:PSET.count(s+o[l-1])>0;
      int D = l==0?0:(keyLetter? (o[l-1]-'a'+1) : l);
      dec(D,l,s,u,bl); if(!bl)continue;
      if(l>0) dfs(s+o[l-1], u+(strchr("aeiouy",o[l-1])?'1':'0'));
      int hm=0; for(int k=l;k<26;k++) if(PSET.count(s+o[k])){hm=1;break;}
      dec((~l)>>3,(~l)>>3,s,u,hm); if(!hm)break; }
  }
  double run(const char* nm){ cnt.clear(); wid.clear(); ds=DS(); dfs("","2"); ds.nk=wid.size();
    auto w=fit2(ds); double q=quant(ds,w,lev8());
    printf("%-40s K=%d cont %.2f q8 %.2f +side %.2f\n",nm,ds.nk,loss(ds,w),q,q+side(ds.nk)); fflush(stdout); return q+side(ds.nk);}
};
