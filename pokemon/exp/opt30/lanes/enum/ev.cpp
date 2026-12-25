// ev AL [margin] < specs : prints ideal \t spec for those below lim
#include "m.h"
int main(int c,char**v){Trie T;T.load();auto al=T.parse(v[1]);D lim=c>2?atof(v[2]):1e9;struct Rc{Rows R;Ids I;map<string,pair<vector<int>,vector<float>>> cx;};map<string,unique_ptr<Rc>> rc;Eval E;if(c>3)E.mar=atof(v[3])*log(142.);bool first=c>3;string line;
 while(getline(cin,line)){Spec S=spec(line);string rk=S.cls+"|"+S.mk;auto&p=rc[rk];if(!p){if(rc.size()>40){for(auto it=rc.begin();it!=rc.end();)if(it->first!=rk&&it->second&&it->first!="3*A%9^l<7|~l>>3")it=rc.erase(it);else ++it;}auto&q=rc[rk];q=make_unique<Rc>();q->R.build(T,al,Ex(S.cls),Ex(S.mk));}auto&r=*rc[rk];
  vector<const int*> id;vector<const float*> J;int ki=-1;for(auto&x:S.cx){ki++;string kk=x+"|"+S.guard+"|"+S.ks;if(S.ks.find('k')!=string::npos)kk+=to_string(ki);auto it=r.cx.find(kk);if(it==r.cx.end()){Ex g,kse;if(S.ks!="s")kse=Ex(S.ks);if(S.guard!="")g=Ex(S.guard);it=r.cx.emplace(kk,make_pair(vector<int>(),vector<float>())).first;r.I.ctx(r.R,Ex(x),S.guard!=""?&g:0,S.ks=="s"?0:&kse,ki,it->second.first,it->second.second);}id.push_back(it->second.first.data());J.push_back(it->second.second.data());}
  E.rec=first;first=false;D x=E.run(r.R,r.I.m,id,J,S,lim);E.rec=false;if(x<lim)printf("%.3f\t%s\n",x,line.c_str());
  if(r.cx.size()>400){r.cx.clear();r.I.clear();}}}
