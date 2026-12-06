#include "msim.h"
M m; int MODE;
void dfs(const string&s,const string&u){
  for(int l=0;l<=26;l++){int bl=l==0?WSET.count(s)>0:PSET.count(s+ORD[l-1])>0;
    string Dk = l? to_string(l) : (MODE==0? "0" : MODE==1? "x"+to_string(s.size()) : MODE==2? "x"+to_string(min<int>(s.size(),6)) : "x"+to_string(s.size()>4));
    m.dec(Dk,l?2:0,s,u,bl); if(!bl)continue;
    if(l)dfs(s+ORD[l-1],u+vc(l)); int hm=0;for(int k=l;k<26;k++)if(PSET.count(s+ORD[k])){hm=1;break;}
    string Mk=to_string((~l)>>3); if(MODE==4&&l==0) Mk="y"+to_string(s.size());
    m.dec(Mk,1,s,u,hm); if(!hm)break;}
}
int main(){load_words();for(MODE=0;MODE<5;MODE++){m.reset();dfs("","2");char b[20];snprintf(b,20,"mode%d",MODE);m.report(b);}}
