// test: L decision renormalised by remaining-letter probabilities (one must exist)
#include "../opt27/common.h"
string ORD = "oeiauyrlhntspgwcmdkfbvzxqj"; int ORDS[4] = {3,1,2,5};
struct C2 { double a=3,b=1; };
unordered_map<string,C2> cnt; map<string,int> wid;
int wkid(int ty,int j,const string&v,const string&s){ string wk=to_string(ty)+to_string(j)+(v<s?"1":"0")+((int)v.size()<=j?"1":"0"); auto it=wid.find(wk); if(it==wid.end()){int id=wid.size();wid[wk]=id;return id;} return it->second; }
vector<double> W; int MODE; int MLAST;
struct Row { vector<pair<int,double>> in; double f; int b; };
vector<Row> rows;
// z convention: P(b=1)=1/(1+e^z), z=sum w*log(c0/c1)
void inputs(int D,const string&s,const string&u,vector<pair<int,double>>&in,vector<C2*>*up){
  int ty=D==0?0:D<0?1:2; string Ds=to_string(D);
  for(int j:ORDS)for(int k=0;k<2;k++){const string&v=k?u:s; string ck=Ds+sl(v,j)+to_string(j); C2&c=cnt[ck]; if(up)up->push_back(&c); in.push_back({wkid(ty,j,v,s),log(c.a/c.b)});}
}
double zof(const vector<pair<int,double>>&in){double z=0;for(auto&p:in)z+=(p.first<(int)W.size()?W[p.first]:.2)*p.second;return z;}
void dec(int D,const string&s,const string&u,int b){
  Row r; r.b=b; vector<C2*> up; inputs(D,s,u,r.in,&up); r.f=0;
  if(D<0){ int l0=MLAST; // remaining letters k=D..26: P(none) = prod(1-p_k)
    double ln=0; for(int k=l0+1;k<=26;k++){vector<pair<int,double>> in; inputs(k,s,u,in,nullptr); double z=zof(in); double p=1/(1+exp(z)); ln+=log1p(-min(p,1-1e-9));}
    double S=-expm1(ln); r.f=log(max(S,1e-12)); }
  for(auto*c:up)(b?c->b:c->a)+=6; rows.push_back(r);
}
void dfs(const string&s,const string&u){
  for(int l=0;l<=26;l++){int bl=l==0?WSET.count(s)>0:PSET.count(s+ORD[l-1])>0; dec(l,s,u,bl); if(!bl)continue;
    if(l>0)dfs(s+ORD[l-1],u+(l<7?'1':'0'));
    int hm=0;for(int k=l;k<26;k++)if(PSET.count(s+ORD[k])){hm=1;break;} MLAST=l; dec((~l)>>3,s,u,hm); if(!hm)break;}
}
int main(){ load_words();
  for(int round=0;round<5;round++){
    cnt.clear(); rows.clear(); dfs("","2"); int NK=wid.size();
    DS ds; ds.nk=NK; for(auto&r:rows){ds.rows.push_back(r.in);ds.bits.push_back(r.b);ds.bias.push_back(0);}
    // merge dup ids
    for(auto&rw:ds.rows){map<int,double>m;for(auto&p:rw)m[p.first]+=p.second;rw.assign(m.begin(),m.end());}
    auto w=fit(ds); printf("round %d base cont %.2f q8 %.2f\n",round,loss(ds,w),quant(ds,w,lev8()));
    // with feature: extra weight id NK (L only)
    DS d2=ds; d2.nk=NK+1; for(size_t i=0;i<rows.size();i++) if(rows[i].f!=0) d2.rows[i].push_back({NK,rows[i].f});
    auto w2=fit(d2); printf("   +feat cont %.2f q8 %.2f wf=%.3f\n",loss(d2,w2),quant(d2,w2,lev8()),w2[NK]);
    // direct: p/S
    double tot=0; for(size_t i=0;i<rows.size();i++){double z=0;for(auto&p:d2.rows[i]) if(p.first<NK) z+=w[p.first]*p.second; double p=1/(1+exp(z)); if(rows[i].f!=0) p=min(p/exp(rows[i].f),1-1e-6); tot+= rows[i].b?-log(p):-log(1-p);} printf("   direct p/S: %.2f\n",tot/log(142.));
    W.assign(w2.begin(),w2.begin()+NK); fflush(stdout);
  }
}
