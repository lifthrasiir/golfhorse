// h6 seed secs spread minchars alphabet : heads of 6/8 chars "(X,y/*" "(X,y,A/*" for the equal-weight template; prints rem = data left after the head + code
#include "gm.h"
typedef long long ll;
static const string NM="abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ$_";
static const double TS[]={1500,2e3,2500,3e3,3500,4e3,4500,5e3,5500,6e3,6500,7e3,7500,8e3,8500,9e3,9500,1e4};
struct Hd{double g=0;string s;double T;int MU,hi,rr;ll X;};
int main(int c,char**v){loadtrie();GM m;double secs=atof(v[2]),spread=atof(v[3]);int minc=atoi(v[4]);m.set(v[5]);mt19937 r(atoi(v[1]));auto t0=clock();auto el=[&]{return double(clock()-t0)/CLOCKS_PER_SEC;};const double LG=log(142.);
 // code offset relative to the 331 B template
 static const double CU[]={2,1.8,1.6,1.9},CI[]={2.6,2.4,2.5,2.7,2.8,2.3,2.2,2.9};static const double CO[]={0,2,2,2};const int NC=64;static unordered_set<unsigned long long> seen;static long dist=0;
 int cfg=0;double off=0;auto SET=[&](int u){cfg=u;m.cu=CU[u%4];m.c00=CI[u/4%8];bool f2=u>>7&1;m.ry=f2?0:1;m.r1=f2?1:0;m.t0=1+(u>>8&1);m.ms=4-(u>>5&1);m.js.resize(6);if(u>>6&1)m.js.push_back([](double,double,double,bool){return 4.;});off=CO[u%4]+(u>>6&1)*2;};
 vector<GM::D3> tr;vector<double> cb;double T;int MU;Hd best;string got;
 function<void(int,double,int)> rec=[&](int i,double X,int rr){for(;;){if(i>=(int)tr.size()-1)return;if(rr<tr[i].n&&!(X>T)){int k=got.size();int ch=-1; // choose char
     auto push=[&](char q){got.push_back(q);rec(i,X*MU+q,rr+1);got.pop_back();};
     if(k>=4&&got[k-1]=='*'){if(k>=minc){double g=(cb[i]+log(max(X,1.)))/LG; if(g>best.g)best={g,got,T,MU,i,rr,(ll)X};}return;}
     if(k==0){push('(');return;}
     if(got[k-1]=='/'){push('*');return;}
     if(got[k-1]=='('||got[k-1]==','){for(char q:NM)if(got.find(q)==string::npos)push(q);return;}
     if(k<8)push(',');if(k+2>=minc)push('/');return;}
   double t=tr[i].t;bool b=fmod(X,t)<1;if(b!=(bool)tr[i].b)return;X=b?(double)((int)(-X/t)^-1):(double)(int)(X-X/t);if(X<0)return;i++;rr=0;}};
 auto head=[&](bool all,Hd*fix)->Hd{tr.clear();m.tr=&tr;m.nl=all?60:200;m.lim=1e18;m.run();m.tr=nullptr;m.nl=1<<30;cb.assign(tr.size()+1,0);for(size_t i=0;i<tr.size();i++){double p=1/tr[i].t;cb[i+1]=cb[i]-log(tr[i].b?p:1-p);}
   best=Hd();if(all){unsigned long long hh=0;for(int i=0;i<34&&i<(int)tr.size();i++){unsigned long long w;memcpy(&w,&tr[i].t,8);hh=(hh^w)*0x9E3779B97F4A7C15ull+tr[i].b;hh^=hh>>31;}if(!seen.insert(hh).second)return best;dist++;for(double q:TS)for(int u:{141,142,143,144,145}){T=q;MU=u;got="";rec(0,0,0);}}else{T=fix->T;MU=fix->MU;got="";rec(0,0,0);}return best;};
 // forward beam: excess bytes (relative to the entropy) of the best continuation of the head over the next decisions
 unordered_map<unsigned long long,double> fc;struct FS{int x,h,c;};
 auto fwd=[&](const Hd&h)->double{int e=min((int)tr.size()-1,h.hi+130);unsigned long long hh=h.X*1000003+(long)h.T*7+h.MU;for(int i=h.hi;i<e;i++){unsigned long long w;memcpy(&w,&tr[i].t,8);hh=(hh^w)*0x9E3779B97F4A7C15ull+tr[i].b;hh^=hh>>31;}auto it=fc.find(hh);if(it!=fc.end())return it->second;
  vector<FS> A{{(int)h.X,0,0}},B;double ex=99;const int M=h.MU,T_=h.T;for(int i=h.hi;i<e;i++){B.clear();double t=tr[i].t;bool b=tr[i].b;int n=tr[i].n;
   auto step=[&](int x,int hp,int c){bool q=fmod((double)x,t)<1;if(q!=b)return;B.push_back({b?((int)(-x/t)^-1):(int)(x-x/t),hp,c});};
   function<void(int,int,int,int)> rf=[&](int x,int hp,int c,int r){if(r>=n||x>T_){step(x,hp,c);return;}int d=hp/M;if(d){rf(x*M-d,-d,c,r+1);return;}for(int q=1;q<2048;q++){if(q==13)continue;rf(x*M+q,q,c+(q<128?1:2),r+1);}};
   for(auto&s:A)rf(s.x,s.h,s.c,i==h.hi?h.rr:0);
   if(B.empty()){fc[hh]=99;return 99;}
   for(auto&s:B)s.h=s.h/M; // only the pending part matters
   for(auto&s:B)s.h*=M;
   auto val=[&](const FS&s){return s.c*LG-log(s.x+1.)-(s.h?LG*.97:0);};
   size_t K=1500;if(B.size()>K){sort(B.begin(),B.end(),[&](const FS&a,const FS&b){return a.x!=b.x?a.x<b.x:a.h!=b.h?a.h<b.h:a.c<b.c;});B.erase(unique(B.begin(),B.end(),[](const FS&a,const FS&b){return a.x==b.x&&a.h==b.h;}),B.end());if(B.size()>K){vector<pair<double,int>> v(B.size());for(size_t a=0;a<B.size();a++)v[a]={val(B[a]),(int)a};nth_element(v.begin(),v.begin()+K,v.end());A.clear();for(size_t a=0;a<K;a++)A.push_back(B[v[a].second]);}else swap(A,B);}else swap(A,B);
   if(i==e-1){ex=99;for(auto&s:A)ex=min(ex,(val(s)-(cb[i+1]-cb[h.hi])+log(max((double)h.X,1.)))/LG);}}
  if(fc.size()>200000)fc.clear();return fc[hh]=ex;};
 auto mv=[&]{int k=r()%10;int a=1+r()%34,b=1+r()%34;if(k<4){b=a+1+r()%3;if(b>34)b=34;swap(m.al[a],m.al[b]);}else if(k<6){swap(m.al[a],m.al[b]);}else{int x=m.al[a];if(a<b)for(int i=a;i<b;i++)m.al[i]=m.al[i+1];else for(int i=a;i>b;i--)m.al[i]=m.al[i-1];m.al[b]=x;}};
 // cdiv is shared by the first context lambda
 static double CD=8;static const double CDS[]={9,8,7,6,5,8,8,9};m.js[0]=[](double y,double A,double l,bool b){return (l!=l?-1:-l-1)/CD-A;};
 if(c>6){ // refine: v[6]=line, v[7]=T0
  vector<string>Q;stringstream ss(v[6]);string z;while(getline(ss,z,(char)9))Q.push_back(z);Hd h;h.T=stod(Q[3]);h.MU=stoi(Q[4]);SET(stoi(Q[5]));if(Q.size()>9)CD=stod(Q[9]);m.set(Q[7]);double T0=atof(v[7]);
  auto cof=[&]{return CD>9.5?1.:0.;};Hd g=head(false,&h);if(g.g==0){puts("bad");return 1;}{m.lim=1e18;m.run();g.g-=min(20.,fwd(g))+(m.mp*g.T*g.MU<4?20:0);}m.lim=1e18;double cur=m.run()+off+cof()-g.g,bs=cur;for(;;){double e=el()/secs;if(e>1)break;double Tm=T0*pow(.05/T0,e);int sv[35];memcpy(sv,m.al,sizeof sv);double cs=CD;if(r()%40==0)CD=CDS[r()%8];else{mv();if(r()%3==0)mv();}
   Hd g=head(false,&h);if(g.g==0){memcpy(m.al,sv,sizeof sv);CD=cs;continue;}double th=cur-Tm*log((r()+1)/4294967297.);m.lim=(th-off-cof()+g.g)*LG;double y=m.run()+off+cof()-g.g;if(y<th&&m.bits<=m.lim)y+=fwd(g)+(m.mp*g.T*g.MU<4?20:0);if(y<th&&m.bits<=m.lim){cur=y;if(y<bs+.4){bs=min(bs,y);printf("%.3f\t%.3f\t%s\t%g\t%d\t%d\t%d\t%s\t%lld\t%g\n",y+339,m.bits/LG,g.s.c_str(),g.T,g.MU,cfg,g.hi,m.get().c_str(),g.X,CD);fflush(stdout);}}else memcpy(m.al,sv,sizeof sv),CD=cs;}
  return 0;}
 int ba[35];memcpy(ba,m.al,sizeof ba);SET(0);double bx=m.run(),opt=bx;long tries=0,found=0,good=0;
 while(el()<secs){memcpy(m.al,ba,sizeof ba);SET(0);int k=1+r()%2;while(k--)mv();m.lim=1e18;double y=m.run();if(y<bx||(y<opt+4&&r()/4294967296.<exp((bx-y)/2.)))bx=y,memcpy(ba,m.al,sizeof ba);
  for(int q=0;q<1500;q++){memcpy(m.al,ba,sizeof ba);{int k=1+r()%5;while(k--){int a=1+r()%13,b=max(1,min(20,a+(int)(r()%9)-4));if(r()%2)swap(m.al[a],m.al[b]);else{int x=m.al[a];if(a<b)for(int i=a;i<b;i++)m.al[i]=m.al[i+1];else for(int i=a;i>b;i--)m.al[i]=m.al[i-1];m.al[b]=x;}}}{int z=r()%512;if(r()%4)z&=~3;if(r()%4)z&=~32;if(r()%3)z&=~128;SET(z);};tries++;Hd h=head(true,nullptr);if(h.g==0)continue;m.lim=1e18;double x=m.run();found++;if(m.mp*h.T*h.MU<4)continue;if(x-h.g>opt+spread-(double)h.s.size())continue;good++;{h=head(false,&h);if(h.g==0)continue;double f=fwd(h);if(f>3)continue;h.g-=f;}
   // anneal rem
   int sv0[35];memcpy(sv0,m.al,sizeof sv0);double L=14,t1=el(),cur=x+off-h.g,bs=cur;Hd bh=h;int bb[35];memcpy(bb,m.al,sizeof bb);
   for(;;){double e=(el()-t1)/L;if(e>1)break;double Tm=.8*pow(.05,e);int sv[35];memcpy(sv,m.al,sizeof sv);mv();Hd g=head(false,&h);if(g.g==0){memcpy(m.al,sv,sizeof sv);continue;}double th=cur-Tm*log((r()+1)/4294967297.);m.lim=(th-off+g.g)*LG;double y=m.run()+off-g.g;if(y<th&&m.bits<=m.lim){double f=fwd(g)+(m.mp*g.T*g.MU<4?20:0);y+=f;g.g-=f;}if(y<th&&m.bits<=m.lim){cur=y;if(y<bs)bs=y,memcpy(bb,m.al,sizeof bb),bh=g;}else memcpy(m.al,sv,sizeof sv);if(e>.3&&bs>opt-4+7||e>.6&&bs>opt-4+4)break;}
   memcpy(m.al,bb,sizeof bb);m.lim=1e18;double id=m.run();printf("%.3f\t%.3f\t%s\t%g\t%d\t%d\t%d\t%s\t%lld\t8\n",bs+339,id,bh.s.c_str(),bh.T,bh.MU,cfg,bh.hi,m.get().c_str(),bh.X);fflush(stdout);}
 }
 fprintf(stderr,"distinct %ld ",dist);fprintf(stderr,"opt %.2f tries %ld found %ld annealed %ld\n",opt,tries,found,good);}
