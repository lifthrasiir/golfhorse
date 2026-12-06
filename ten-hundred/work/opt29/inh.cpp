#include "msim.h"
// inheritance of new cells from previously visited cell in iteration order
int MODE; vector<int> ORDL; bool SOUT; double SA, SP0, SP1;
unordered_map<string,pair<double,double>> cnt; map<string,int> wid; DS ds; pair<double,double> prevc{3,1};
int wk(const string&k){auto it=wid.find(k);if(it==wid.end()){int id=wid.size();wid[k]=id;return id;}return it->second;}
void dec(int D,int ty,const string&s,const string&u,int b){
  map<int,double> a; vector<pair<double,double>*> up; string Ds=to_string(D);
  vector<pair<int,int>> it; if(SOUT){for(int k=0;k<2;k++)for(int j:ORDL)it.push_back({j,k});} else for(int j:ORDL)for(int k=0;k<2;k++)it.push_back({j,k});
  for(auto [j,k]:it){const string&v=k?u:s; string ck=Ds+sl(v,j)+to_string(j);
    auto f=cnt.find(ck); if(f==cnt.end()){ pair<double,double> init = MODE? make_pair(SA*prevc.first+SP0, SA*prevc.second+SP1) : make_pair(3.0,1.0); f=cnt.emplace(ck,init).first;}
    prevc=f->second; up.push_back(&f->second);
    string w=to_string(ty)+","+to_string(j)+(v<s?"1":"0")+((int)v.size()<=j?"1":"0");
    a[wk(w)]+=log(f->second.first/f->second.second);}
  for(auto*c:up)(b?c->second:c->first)+=6;
  ds.rows.push_back(vector<pair<int,double>>(a.begin(),a.end())); ds.bits.push_back(b); ds.bias.push_back(0);
}
void dfs(const string&s,const string&u){
  for(int l=0;l<=26;l++){int bl=l==0?WSET.count(s)>0:PSET.count(s+ORD[l-1])>0; dec(l,l?2:0,s,u,bl); if(!bl)continue;
    if(l)dfs(s+ORD[l-1],u+vc(l)); int hm=0;for(int k=l;k<26;k++)if(PSET.count(s+ORD[k])){hm=1;break;}
    dec((~l)>>3,1,s,u,hm); if(!hm)break;}
}
void run(const char*nm){cnt.clear();wid.clear();ds=DS();prevc={3,1};dfs("","2");ds.nk=wid.size();auto w=fit2(ds);double q=quant(ds,w,lev8());
  printf("%-44s K=%d cont %.2f q8 %.2f +side %.2f\n",nm,ds.nk,loss(ds,w),q,q+side(ds.nk));fflush(stdout);}
int main(){load_words(); char b[100];
  MODE=0;ORDL={3,1,2,5};SOUT=0;run("base");
  for(int so:{0,1})for(auto o:vector<vector<int>>{{3,1,2,5},{1,2,3,5},{5,3,2,1}})for(double a:{1.0,.5,.25})for(auto pr:vector<pair<double,double>>{{0,0},{1.5,.5},{3,1}}){
    MODE=1;ORDL=o;SOUT=so;SA=a;SP0=pr.first;SP1=pr.second; if(a==1&&pr.first>0)continue;
    snprintf(b,100,"so%d o%d%d%d%d a%.2f p%.1f,%.1f",so,o[0],o[1],o[2],o[3],a,pr.first,pr.second);run(b);}
}
