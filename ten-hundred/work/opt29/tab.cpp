#include "msim.h"
// rows with raw features; evaluate digit-table weight structures. weight = (A[ia]-B[ib])/S  or A[ia]/S-off
struct In { int ty,oi,k,nv; double x; };
vector<vector<In>> ROWS; vector<int> BITS;
unordered_map<string,pair<double,double>> cnt;
void dec(int D,int ty,const string&s,const string&u,int b){
  vector<In> r; vector<pair<double,double>*> up; string Ds=to_string(D); int oi=0;
  for(int j:{3,1,2,5}){for(int k=0;k<2;k++){const string&v=k?u:s; string ck=Ds+sl(v,j)+to_string(j);
    auto f=cnt.find(ck); if(f==cnt.end()) f=cnt.emplace(ck,make_pair(3.,1.)).first; up.push_back(&f->second);
    r.push_back({ty,oi,k,(int)v.size()<=j,log(f->second.first/f->second.second)});} oi++;}
  for(auto*c:up)(b?c->second:c->first)+=6; ROWS.push_back(r); BITS.push_back(b);
}
void dfs(const string&s,const string&u){
  for(int l=0;l<=26;l++){int bl=l==0?WSET.count(s)>0:PSET.count(s+ORD[l-1])>0; dec(l,l?2:0,s,u,bl); if(!bl)continue;
    if(l)dfs(s+ORD[l-1],u+vc(l)); int hm=0;for(int k=l;k<26;k++)if(PSET.count(s+ORD[k])){hm=1;break;}
    dec((~l)>>3,1,s,u,hm); if(!hm)break;}
}
// generic: each input maps to list of (param, coef). weight = sum coef*P[param]/S + off
typedef function<vector<pair<int,double>>(const In&)> MapF;
DS mk(MapF f,int K){DS d;d.nk=K;for(size_t n=0;n<ROWS.size();n++){map<int,double>a;for(auto&i:ROWS[n])for(auto [p,c]:f(i))a[p]+=c*i.x;d.rows.push_back({a.begin(),a.end()});d.bits.push_back(BITS[n]);d.bias.push_back(0);}return d;}
// integer CD: params in 0..9, weight contribution P/S ; plus constant offset 'off' added once per input (handled by an extra param fixed=1)
double intfit(DS& d,const vector<double>&wc,double S,int nfree,vector<int>&P){
  // wc continuous in weight units for params; P[i]=round(wc*S) clipped to 0..9 (free params only; params >= nfree are fixed with value wc)
  int K=d.nk; P.assign(K,0); vector<double> lv(K);
  for(int i=0;i<K;i++){ if(i<nfree){P[i]=max(0,min(9,(int)lround(wc[i]*S)));lv[i]=P[i]/S;} else lv[i]=wc[i]; }
  int N=d.rows.size(); vector<double> z(N); vector<vector<pair<int,double>>> wr(K);
  for(int r=0;r<N;r++){for(auto&kv:d.rows[r]){z[r]+=lv[kv.first]*kv.second;wr[kv.first].push_back({r,kv.second});}}
  for(int pass=0;pass<30;pass++){bool ch=false;for(int i=0;i<nfree;i++){int bk=P[i];double bd=0;for(int v=0;v<10;v++){if(v==P[i])continue;double dw=(v-P[i])/S,df=0;for(auto&rx:wr[i])df+=rl(d.bits[rx.first],z[rx.first]+dw*rx.second)-rl(d.bits[rx.first],z[rx.first]);if(df<bd-1e-12){bd=df;bk=v;}}
    if(bk!=P[i]){double dw=(bk-P[i])/S;for(auto&rx:wr[i])z[rx.first]+=dw*rx.second;P[i]=bk;ch=true;}}if(!ch)break;}
  double n=0;for(int r=0;r<N;r++)n+=rl(d.bits[r],z[r]);return n/log(142.);
}
int main(){load_words();dfs("","2");
  // 1) flat 48: (ty,oi,k,nv) -> weight = P/S - off
  {auto f=[](const In&i)->vector<pair<int,double>>{return {{((i.ty*4+i.oi)*2+i.k)*2+i.nv,1.},{48,1.}};};
   DS d=mk(f,49); auto w=fit2(d); printf("flat48 cont %.2f\n",loss(d,w));
   for(double S:{6.,7.,8.,9.,10.})for(double off:{-.3,-.4,-.5,-.6,-.7}){vector<double> wc(49);for(int i=0;i<48;i++)wc[i]=(w[i]+w[48]-off);wc[48]=off;vector<int>P;double q=intfit(d,wc,S,48,P);printf(" S=%g off=%g q %.2f\n",S,off,q);}}
  // 2) A[ty,oi,k](24) - B[k,nv](4), weight=(A-B)/S
  {auto f=[](const In&i)->vector<pair<int,double>>{return {{(i.ty*4+i.oi)*2+i.k,1.},{24+i.k*2+i.nv,-1.}};};
   DS d=mk(f,28); auto w=fit2(d); printf("A24-B4 cont %.2f\n",loss(d,w));
   for(double S:{5.,6.,7.,8.,9.}){ // shift so min A >=0, min B>=0
     double ma=1e9,mb=1e9;for(int i=0;i<24;i++)ma=min(ma,w[i]);for(int i=24;i<28;i++)mb=min(mb,w[i]);
     double sh=max(-ma,-mb); // add sh to all A and B
     vector<double> wc(28);for(int i=0;i<28;i++)wc[i]=w[i]+sh; vector<int>P;double q=intfit(d,wc,S,28,P);printf(" S=%g q %.2f  A=",S,q);for(int i=0;i<24;i++)printf("%d",P[i]);printf(" B=");for(int i=24;i<28;i++)printf("%d",P[i]);printf("\n");}}
}
