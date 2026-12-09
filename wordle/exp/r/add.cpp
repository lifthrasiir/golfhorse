#include "core.h"
#include <set>
// add one new context with digit 9 exact; candidates from existing codes and small c/position combos; coarse z grid
int main(int argc,char**argv){ NTH=8; load_words(); string Y; State st=load_state(argv[1],Y); build_decisions(Y);
  double cur=eval_state(st), obj=cur+st.tp(); printf("START %.3f\n",obj);
  set<int> cs; for(int c:st.codes){ cs.insert(c%19683+19683); }
  for(int c0=1;c0<=2;c0++){ cs.insert(c0+19683); for(int p=1;p<=4;p++) for(int v=1;v<=2;v++){ cs.insert(c0+v*POW3[p]+19683);
    for(int p2=p+1;p2<=4;p2++) cs.insert(c0+v*POW3[p]+POW3[p2]+19683);} }
  cs.insert(19683); for(int p=1;p<=4;p++) cs.insert(19683+POW3[p]);
  vector<int> zs; for(int z=0;z<128;z+=4) if(!bad_char(z)) zs.push_back(z);
  struct R{double o;int c,z;}; vector<R> rs; for(int c:cs) if(valid_code(c)) for(int z:zs) rs.push_back({0,c,z});
  for(int pos: {0,(int)st.codes.size()}){
  run_par(rs.size(),[&](int k){ State s=st; s.codes.insert(s.codes.begin()+pos,rs[k].c); s.Z.insert(s.Z.begin()+pos,rs[k].z); rs[k].o=eval_state(s,false)+s.tp();});
  sort(rs.begin(),rs.end(),[](auto&a,auto&b){return a.o<b.o;});
  printf("pos %d:",pos); for(int i=0;i<5;i++) printf(" [%d z%d %.2f]",rs[i].c,rs[i].z,rs[i].o-obj); puts(""); fflush(stdout);}
}
