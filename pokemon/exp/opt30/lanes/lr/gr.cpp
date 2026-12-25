#include "../sim.h"
// greedy forward feature selection under diagonal ADF (mode 1), all in memory
int main(int c,char**v){auto D=load(arg(c,v,"al","_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2"));int N=D.size();
 vector<string> ctx={"","L","L3","u","1","2","3","4","s2","s3","v1","v2","v3","v4","w2","w3","f","f2","p","P","c","l","r","r2","n"};
 vector<string> base;{stringstream ss(arg(c,v,"f","1,2,3,L,u"));string t;while(getline(ss,t,','))base.push_back(t);}
 bool three=arg(c,v,"three","0")=="1";double TL=stod(arg(c,v,"tl","100"));auto T0=chrono::steady_clock::now();auto el=[&]{return chrono::duration<double>(chrono::steady_clock::now()-T0).count();};
 map<string,vector<int>> tok;int NT=0;
 auto cl=[&](int x){return x<0?0:x==0?1:x<7?2:x<28?3:4;};
 for(auto&t:ctx){vector<int>r(N);map<vector<int>,int>M;for(int i=0;i<N;i++){auto&d=D[i];int S=d.s.size();auto g=[&](int q){return q<=S?d.s[S-q]:-1;};vector<int>k;
   if(t=="L")k={d.L};else if(t=="L3")k={min(d.L,3)};else if(t=="u")k={d.u};else if(t.size()==1&&isdigit(t[0]))for(int q=1;q<=min(t[0]-'0',S);q++)k.push_back(g(q));
   else if(t[0]=='s')k={g(t[1]-'0')};else if(t[0]=='v')for(int q=1;q<=t[1]-'0';q++)k.push_back(cl(g(q)));else if(t[0]=='w')k={cl(g(t[1]-'0'))};
   else if(t=="f")k={S?d.s[0]:-1};else if(t=="f2")k={S?d.s[0]:-1,S>1?d.s[1]:-1};else if(t=="p")k={d.prev};else if(t=="P")k={d.prev<0};else if(t=="c")k={d.K>=0&&count(d.s.begin(),d.s.end(),d.K)};
   else if(t=="l")k={d.l};else if(t=="r")k={d.K==g(1)};else if(t=="r2")k={d.K==g(2)};
   else if(t=="n")k={i?D[i-1].K>=0?D[i-1].b:2:0};
   r[i]=M.emplace(k,M.size()).first->second;}tok[t]=r;}
 {vector<int>k(N),C(N),G(N),Z(N);for(int i=0;i<N;i++){int K=D[i].K;k[i]=K+8;C[i]=K<0?0:cl(K);G[i]=K<0;Z[i]=K<0?99:K/4;}tok["K"]=k;tok["C"]=C;tok["G"]=G;tok["Z"]=Z;}
 auto feat=[&](string s){if(s=="B")s="";string kk="K";stringstream ss(s);string t;vector<string>T;while(getline(ss,t,'+')){if(t=="C"||t=="G"||t=="Z")kk=t;else T.push_back(t);}
   vector<int>r=tok[kk];for(auto&t:T){auto&q=tok[t];unordered_map<long,int>M;for(int i=0;i<N;i++)r[i]=M.emplace((long)r[i]<<32|q[i],M.size()).first->second;}
   unordered_map<int,int>M;for(int i=0;i<N;i++)r[i]=M.emplace(r[i],M.size()).first->second;return r;};
 const double PI8=M_PI/8,B=log2(142);
 struct Mod{vector<string>n;vector<const vector<int>*>f;vector<double>x;double k,m0;};
 auto run=[&](Mod&m,double ab){int J=m.f.size();static vector<vector<float>>w,V;w.resize(J);V.resize(J);for(int j=0;j<J;j++){w[j].assign(N+1,0);V[j].assign(N+1,m.x[j]);}double tot=0;ab*=B*log(2);
   for(int i=0;i<N;i++){double t=m.m0,S=0;float*pw[40],*pv[40];for(int j=0;j<J;j++){int q=(*m.f[j])[i];pw[j]=&w[j][q];pv[j]=&V[j][q];t+=*pw[j];S+=*pv[j];}
     double k=1/sqrt(1+m.k*PI8*S),s=1/(1+exp(-k*t));int b=D[i].b;tot-=log(b?s:1-s);if(tot>ab)return 1e9;double g=k*(b-s),ga=k*k*s*(1-s);for(int j=0;j<J;j++){double vv=*pv[j];*pw[j]+=vv*g;*pv[j]=vv-vv*vv*ga;}}
   return tot/B/log(2);};
 auto tune=[&](Mod&m,double best,double lim){double t1=el();int J=m.x.size();vector<double>st(J+2,1.8);for(;;){bool alive=false;for(int j=0;j<J+2;j++){if(st[j]<1.06)continue;alive=true;double&r=j<J?m.x[j]:j==J?m.k:m.m0;double o=r;bool ok=false;for(double q:{st[j],1/st[j]}){r=o*q;double y=run(m,best);if(y<best-5e-3){best=y;ok=true;break;}r=o;}if(!ok)st[j]=sqrt(st[j]);if(el()-t1>lim)return best;}if(!alive)return best;}};
 vector<string>C;for(string k:{"","C","G","Z"})for(size_t a=0;a<ctx.size();a++)for(size_t b=0;b<ctx.size();b++)for(size_t d=0;d<(three?ctx.size():1);d++){if(b&&b<=a)continue;if(d&&(d<=b||!b))continue;string s=k;for(size_t q:{a,b,d})if(q)s+=(s.size()?"+":"")+ctx[q];C.push_back(s.size()?s:"B");}
 map<string,vector<int>>FC;for(auto&s:base)C.push_back(s);for(auto&s:C)if(!FC.count(s))FC[s]=feat(s);
 fprintf(stderr,"cands %zu %.1fs\n",FC.size(),el());
 Mod m;m.k=.65;m.m0=-1.8;for(auto&s:base)m.n.push_back(s),m.f.push_back(&FC[s]),m.x.push_back(.6);double best=tune(m,run(m,1e9),20);
 auto show=[&](Mod&m,double b){printf("%zu %.2f ",m.x.size(),b);for(size_t j=0;j<m.x.size();j++)printf("%s%s:%.3g",j?",":"",m.n[j].c_str(),m.x[j]);printf(" k=%.3g m0=%.3g %.0fs\n",m.k,m.m0,el());fflush(stdout);};
 show(m,best);
 while(el()<TL){vector<pair<double,pair<string,double>>>R;for(auto&f:FC){if(find(m.n.begin(),m.n.end(),f.first)!=m.n.end())continue;m.n.push_back(f.first);m.f.push_back(&f.second);double bb=1e9,bx=0;for(double x:{.04,.3}){m.x.push_back(x);double y=run(m,best+4);m.x.pop_back();if(y<bb)bb=y,bx=x;}R.push_back({bb,{f.first,bx}});m.n.pop_back();m.f.pop_back();}
  sort(R.begin(),R.end());printf("   ");for(int i=0;i<8;i++)printf("%s %.1f, ",R[i].second.first.c_str(),R[i].first);puts("");Mod bm;double bb=1e9;for(int i=0;i<4;i++){Mod q=m;q.n.push_back(R[i].second.first);q.f.push_back(&FC[R[i].second.first]);q.x.push_back(R[i].second.second);double y=tune(q,run(q,1e9),2);if(y<bb)bb=y,bm=q;}
  if(bb>best-.3)break;best=bb;m=bm;show(m,best);}
}
