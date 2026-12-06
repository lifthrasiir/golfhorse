#include "msim.h"
int MODE;
unordered_map<string,pair<double,double>> cnt; map<string,int> wid; DS ds;
int wk(const string&k){auto it=wid.find(k);if(it==wid.end()){int id=wid.size();wid[k]=id;return id;}return it->second;}
vector<int> O1{3,1,2,5},O2{3,1,2,5};
void dec(int D,int ty,const string&s,const string&u0,int b){
  string u=u0; if(MODE==1&&s.size()) u=u0.substr(0,u0.size()-1)+s.back();
  if(MODE==2&&s.size()>1) u=u0.substr(0,u0.size()-2)+s.substr(s.size()-2);
  map<int,double> a; vector<pair<double,double>*> up; string Ds=to_string(D);
  for(int k=0;k<2;k++)for(int j:(k?O2:O1)){const string&v=k?u:s; string ck=Ds+sl(v,j)+to_string(j)+(k?"u":"");
    auto f=cnt.find(ck); if(f==cnt.end()) f=cnt.emplace(ck,make_pair(3.,1.)).first; up.push_back(&f->second);
    int nv=(int)v.size()<=j; string w=to_string(ty)+to_string(j)+to_string(k)+to_string(nv);
    a[wk(w)]+=log(f->second.first/f->second.second);}
  for(auto*c:up)(b?c->second:c->first)+=6;
  ds.rows.push_back(vector<pair<int,double>>(a.begin(),a.end())); ds.bits.push_back(b); ds.bias.push_back(0);
}
void dfs(const string&s,const string&u){
  for(int l=0;l<=26;l++){int bl=l==0?WSET.count(s)>0:PSET.count(s+ORD[l-1])>0; dec(l,l?2:0,s,u,bl); if(!bl)continue;
    if(l)dfs(s+ORD[l-1],u+vc(l)); int hm=0;for(int k=l;k<26;k++)if(PSET.count(s+ORD[k])){hm=1;break;}
    dec((~l)>>3,1,s,u,hm); if(!hm)break;}
}
void run(const char*nm){cnt.clear();wid.clear();ds=DS();dfs("","2");ds.nk=wid.size();auto w=fit2(ds);double q=quant(ds,w,lev8());
  printf("%-30s K=%d cont %.2f q8 %.2f +side %.2f\n",nm,ds.nk,loss(ds,w),q,q+side(ds.nk));fflush(stdout);}
int main(){load_words();
 MODE=0;run("base");
 MODE=1;for(auto o:vector<vector<int>>{{3,1,2,5},{2,3,4,5},{2,3,4,6},{2,3,5,7},{3,4,5,6}}){O2=o;char b[50];snprintf(b,50,"mix1 u%d%d%d%d",o[0],o[1],o[2],o[3]);run(b);}
 MODE=2;for(auto o:vector<vector<int>>{{3,1,2,5},{3,4,5,6},{3,4,5,7}}){O2=o;char b[50];snprintf(b,50,"mix2 u%d%d%d%d",o[0],o[1],o[2],o[3]);run(b);}
}
