#include "msim.h"
double ALPHA,POW; int NDEC=0;
unordered_map<string,pair<double,double>> cnt; map<string,int> wid; DS ds;
int wk(const string&k){auto it=wid.find(k);if(it==wid.end()){int id=wid.size();wid[k]=id;return id;}return it->second;}
void dec(int D,int ty,const string&s,const string&u,int b){
  double g=POW? pow((NDEC+300.)/21106.,POW): 1+ALPHA*NDEC/21106.; NDEC++;
  map<int,double> a; vector<pair<double,double>*> up; string Ds=to_string(D);
  for(int j:{3,1,2,5})for(int k=0;k<2;k++){const string&v=k?u:s; string ck=Ds+sl(v,j)+to_string(j);
    auto f=cnt.find(ck); if(f==cnt.end()) f=cnt.emplace(ck,make_pair(3.,1.)).first; up.push_back(&f->second);
    int nv=(int)v.size()<=j; string w=to_string(ty)+to_string(j)+(v<s?"1":"0")+to_string(nv);
    a[wk(w)]+=g*log(f->second.first/f->second.second);}
  for(auto*c:up)(b?c->second:c->first)+=6;
  ds.rows.push_back(vector<pair<int,double>>(a.begin(),a.end())); ds.bits.push_back(b); ds.bias.push_back(0);
}
void dfs(const string&s,const string&u){
  for(int l=0;l<=26;l++){int bl=l==0?WSET.count(s)>0:PSET.count(s+ORD[l-1])>0; dec(l,l?2:0,s,u,bl); if(!bl)continue;
    if(l)dfs(s+ORD[l-1],u+vc(l)); int hm=0;for(int k=l;k<26;k++)if(PSET.count(s+ORD[k])){hm=1;break;}
    dec((~l)>>3,1,s,u,hm); if(!hm)break;}
}
int main(){load_words();
 for(double a:{0.,-.3,.3,1.}){ALPHA=a;POW=0;NDEC=0;cnt.clear();wid.clear();ds=DS();dfs("","2");ds.nk=wid.size();auto w=fit2(ds);printf("alpha %g cont %.2f\n",a,loss(ds,w));}
 for(double p:{-.1,.1,.2}){POW=p;NDEC=0;cnt.clear();wid.clear();ds=DS();dfs("","2");ds.nk=wid.size();auto w=fit2(ds);printf("pow %g cont %.2f\n",p,loss(ds,w));}
}
