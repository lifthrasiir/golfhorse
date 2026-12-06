#include "../opt27/common.h"
#include "../opt28/fit2.h"
// generic model: dec(Dstr, ty, s, u, b)
struct M {
  vector<int> ords{3,1,2,5}; double p0=3,p1=1,inc=6;
  unordered_map<string,pair<double,double>> cnt; map<string,int> wid; DS ds;
  int wk(const string&k){auto it=wid.find(k);if(it==wid.end()){int id=wid.size();wid[k]=id;return id;}return it->second;}
  void reset(){cnt.clear();wid.clear();ds=DS();}
  void dec(const string& Ds,int ty,const string&s,const string&u,int b){
    map<int,double> a; vector<pair<double,double>*> up;
    for(int j:ords)for(int k=0;k<2;k++){const string&v=k?u:s; string ck=Ds+sl(v,j)+to_string(j);
      auto it=cnt.find(ck); if(it==cnt.end()) it=cnt.emplace(ck,make_pair(p0,p1)).first; up.push_back(&it->second);
      string w=to_string(ty)+","+to_string(j)+(v<s?"1":"0")+((int)v.size()<=j?"1":"0");
      a[wk(w)]+=log(it->second.first/it->second.second);}
    for(auto*c:up)(b?c->second:c->first)+=inc;
    ds.rows.push_back(vector<pair<int,double>>(a.begin(),a.end())); ds.bits.push_back(b); ds.bias.push_back(0);
  }
  double report(const char*nm){ds.nk=wid.size();auto w=fit2(ds);double q=quant(ds,w,lev8());
    printf("%-40s N=%zu K=%d cont %.2f q8 %.2f +side %.2f\n",nm,ds.bits.size(),ds.nk,loss(ds,w),q,q+side(ds.nk));fflush(stdout);return q+side(ds.nk);}
};
static const string ORD="oeiauyrlhntspgwcmdkfbvzxqj";
static inline char vc(int l){return l<7?'1':'0';}
