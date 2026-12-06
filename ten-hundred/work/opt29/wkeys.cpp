#include "msim.h"
int WM;
unordered_map<string,pair<double,double>> cnt; map<string,int> wid; DS ds;
int wk(const string&k){auto it=wid.find(k);if(it==wid.end()){int id=wid.size();wid[k]=id;return id;}return it->second;}
void dec(int D,int ty,const string&s,const string&u,int b){
  map<int,double> a; vector<pair<double,double>*> up; string Ds=to_string(D);
  for(int j:{3,1,2,5})for(int k=0;k<2;k++){const string&v=k?u:s; string ck=Ds+sl(v,j)+to_string(j);
    auto f=cnt.find(ck); if(f==cnt.end()) f=cnt.emplace(ck,make_pair(3.,1.)).first; up.push_back(&f->second);
    int nv=(int)v.size()<=j; string w;
    switch(WM){case 0: w=to_string(ty)+to_string(j)+to_string(k)+to_string(nv);break;
      case 1: w=to_string(j)+to_string(k);break; case 2: w=to_string(ty)+to_string(j)+to_string(k);break;
      case 3: w=to_string(j)+to_string(k)+to_string(nv);break; case 4: w="x";break; case 5: w=to_string(ty);break;
      case 6: w=to_string(k)+to_string(nv); break; case 7: w=to_string(ty)+to_string(k)+to_string(nv); break;}
    a[wk(w)]+=log(f->second.first/f->second.second);}
  for(auto*c:up)(b?c->second:c->first)+=6;
  ds.rows.push_back(vector<pair<int,double>>(a.begin(),a.end())); ds.bits.push_back(b); ds.bias.push_back(0);
}
void dfs(const string&s,const string&u){
  for(int l=0;l<=26;l++){int bl=l==0?WSET.count(s)>0:PSET.count(s+ORD[l-1])>0; dec(l,l?2:0,s,u,bl); if(!bl)continue;
    if(l)dfs(s+ORD[l-1],u+vc(l)); int hm=0;for(int k=l;k<26;k++)if(PSET.count(s+ORD[k])){hm=1;break;}
    dec((~l)>>3,1,s,u,hm); if(!hm)break;}
}
int main(){load_words();const char*nm[]={"ty,j,st,nv","j,st","ty,j,st","j,st,nv","single","ty","st,nv","ty,st,nv"};
 for(WM=0;WM<8;WM++){cnt.clear();wid.clear();ds=DS();dfs("","2");ds.nk=wid.size();auto w=fit2(ds);
  printf("%-12s K=%d cont %.2f  w:",nm[WM],ds.nk,loss(ds,w)); if(ds.nk<=8)for(auto x:w)printf(" %.3f",x); printf("\n");fflush(stdout);}}
