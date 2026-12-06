#include "msim.h"
// end-marker at alphabet position p (1..27). letters before p: scan; at p: "end?" if no child found since... 
M m;
int P;
void dfs(const string&s,const string&u){
  // baseline semantics when P<0
  int E=WSET.count(s)>0; m.dec("0",0,s,u,E); if(E)cout<<"";
  if(E && !true){}
  // children set
  vector<int> ch; for(int l=1;l<=26;l++) if(PSET.count(s+ORD[l-1])) ch.push_back(l);
  if(P<0){ // baseline
    // replicate: E; if E: M(~0>>3) has child?; then scan
    int l=0; bool asked=E; 
    if(E){int hm=!ch.empty(); m.dec(to_string((~0)>>3),1,s,u,hm); if(!hm) return;}
    size_t ci=0;
    for(l=1;l<=26;l++){int bl=ci<ch.size()&&ch[ci]==l; m.dec(to_string(l),2,s,u,bl); if(!bl)continue;
      dfs(s+ORD[l-1],u+vc(l)); ci++; int hm=ci<ch.size(); m.dec(to_string((~l)>>3),1,s,u,hm); if(!hm)return;}
    return;
  }
  // P mode: E then scan l=1..26 with end question at position P (before letter P). end asked only if node can end: E=1 or a child found already
  size_t ci=0; bool any=E;
  for(int l=1;l<=26;l++){
    if(l==P && any){int en=ci==ch.size(); m.dec("-1",1,s,u,en); if(en)return;}
    if(ci==ch.size() && l>=P) {/* impossible: we'd have ended */}
    int bl=ci<ch.size()&&ch[ci]==l; m.dec(to_string(l),2,s,u,bl); if(!bl)continue;
    dfs(s+ORD[l-1],u+vc(l)); ci++; any=true;
    if(l>=P && ci==ch.size()){ /* still must scan to end: bitmap tail */ }
  }
}
int main(){load_words();
  for(int p:{-1,27,3,5,7,9,12,15,18}){P=p;m.reset();dfs("","2");char b[64];sprintf(b,"P=%d",p);m.report(b);}
}
