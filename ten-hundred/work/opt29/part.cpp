#include "msim.h"
// flat weight partitions, eval cont and int-digit quant (P/S-off)
struct In { int ty,oi,k,nv,m0; double x; };
vector<vector<In>> ROWS; vector<int> BITS;
unordered_map<string,pair<double,double>> cnt;
void dec(int D,int ty,int m0,const string&s,const string&u,int b){
  vector<In> r; vector<pair<double,double>*> up; string Ds=to_string(D); int oi=0;
  for(int j:{3,1,2,5}){for(int k=0;k<2;k++){const string&v=k?u:s; string ck=Ds+sl(v,j)+to_string(j);
    auto f=cnt.find(ck); if(f==cnt.end()) f=cnt.emplace(ck,make_pair(3.,1.)).first; up.push_back(&f->second);
    r.push_back({ty,oi,k,(int)v.size()<=j,m0,log(f->second.first/f->second.second)});} oi++;}
  for(auto*c:up)(b?c->second:c->first)+=6; ROWS.push_back(r); BITS.push_back(b);
}
void dfs(const string&s,const string&u){
  for(int l=0;l<=26;l++){int bl=l==0?WSET.count(s)>0:PSET.count(s+ORD[l-1])>0; dec(l,l?2:0,0,s,u,bl); if(!bl)continue;
    if(l)dfs(s+ORD[l-1],u+vc(l)); int hm=0;for(int k=l;k<26;k++)if(PSET.count(s+ORD[k])){hm=1;break;}
    dec((~l)>>3,1,l==0,s,u,hm); if(!hm)break;}
}
DS mk(function<int(const In&)> f,int K){DS d;d.nk=K+1;for(size_t n=0;n<ROWS.size();n++){map<int,double>a;for(auto&i:ROWS[n]){a[f(i)]+=i.x;a[K]+=i.x;}d.rows.push_back({a.begin(),a.end()});d.bits.push_back(BITS[n]);d.bias.push_back(0);}return d;}
double qdig(DS&d,const vector<double>&w,double S,double off){ // weight_i = P_i/S + off, P in 0..9
  int K=d.nk-1; vector<double> lv; for(int p=0;p<10;p++)lv.push_back(p/S+off);
  DS e=d; for(auto&r:e.rows){r.erase(remove_if(r.begin(),r.end(),[&](auto&kv){return kv.first==K;}),r.end());} e.nk=K;
  vector<double> wc(K); for(int i=0;i<K;i++)wc[i]=w[i]+w[K]; return quant(e,wc,lv);
}
void ev(const char*nm,function<int(const In&)> f,int K){DS d=mk(f,K);auto w=fit2(d);double best=1e9,bs=0,bo=0;
  for(double S:{6.,7.,8.,9.})for(double off:{-.3,-.4,-.5,-.6,-.7,-.8}){double q=qdig(d,w,S,off);if(q<best){best=q;bs=S;bo=off;}}
  double q8=quant(d,w,lev8()); // not exactly comparable
  printf("%-28s K=%d cont %.2f qdig %.2f (S=%g off=%g)  q8+side %.2f\n",nm,K,loss(d,w),best,bs,bo,q8+side(K));fflush(stdout);}
int main(){load_words();dfs("","2");
  ev("ty,oi,k,nv",[](const In&i){return ((i.ty*4+i.oi)*2+i.k)*2+i.nv;},48);
  ev("ty+m0,oi,k,nv",[](const In&i){int t=i.ty==1&&i.m0?3:i.ty;return ((t*4+i.oi)*2+i.k)*2+i.nv;},64);
  ev("Mlet|rest,oi,k,nv",[](const In&i){int t=i.ty==1&&!i.m0;return ((t*4+i.oi)*2+i.k)*2+i.nv;},32);
  ev("M|EL,oi,k,nv",[](const In&i){int t=i.ty==1;return ((t*4+i.oi)*2+i.k)*2+i.nv;},32);
  ev("L|EM,oi,k,nv",[](const In&i){int t=i.ty==2;return ((t*4+i.oi)*2+i.k)*2+i.nv;},32);
  ev("E|ML,oi,k,nv",[](const In&i){int t=i.ty==0;return ((t*4+i.oi)*2+i.k)*2+i.nv;},32);
}
