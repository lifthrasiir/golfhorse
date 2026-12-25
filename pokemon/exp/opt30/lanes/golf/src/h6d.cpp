// h6 seed secs spread minchars alphabet : heads of 6/8 chars "(X,y/*" "(X,y,A/*" for the equal-weight template; prints rem = data left after the head + code
#include "gm.h"
typedef long long ll;
static const string NM="abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ$_";
static const double TS[]={1500,2e3,2500,3e3,3500,4e3,4500,5e3,5500,6e3,6500,7e3,7500,8e3,8500,9e3,9500,1e4};
struct Hd{double g=0;string s;double T;int MU,hi;ll X;};
int main(int c,char**v){loadtrie();GM m;double secs=atof(v[2]),spread=atof(v[3]);int minc=atoi(v[4]);m.set(v[5]);mt19937 r(atoi(v[1]));auto t0=clock();auto el=[&]{return double(clock()-t0)/CLOCKS_PER_SEC;};const double LG=log(142.);
 // code offset relative to the 331 B template
 static const double CU[]={1.8,1.9,2,1.7,1.75,1.85,1.95,1.78,1.82,1.88,1.92,1.87};static const double CO[]={0,0,-2,0,1,1,1,1,1,1,1,1};const int NC=12;static unordered_set<unsigned long long> seen;static long dist=0;
 int cfg=0;double off=0;auto SET=[&](int u){cfg=u;m.cu=CU[u%NC];m.ms=3+u/NC%2;off=CO[u%NC];};
 vector<GM::D3> tr;vector<double> cb;double T;int MU;Hd best;string got;
 function<void(int,double,int)> rec=[&](int i,double X,int rr){for(;;){if(i>=(int)tr.size()-1)return;if(rr<tr[i].n&&!(X>T)){int k=got.size();int ch=-1; // choose char
     auto push=[&](char q){got.push_back(q);rec(i,X*MU+q,rr+1);got.pop_back();};
     if(k>=4&&got[k-1]=='*'){if(k>=minc){double g=(cb[i]+log(max(X,1.)))/LG; if(g>best.g)best={g,got,T,MU,i,(ll)X};}return;}
     if(k==0){push('(');return;}
     if(got[k-1]=='/'){push('*');return;}
     if(got[k-1]=='('||got[k-1]==','){for(char q:NM)if(got.find(q)==string::npos)push(q);return;}
     if(k<8)push(',');if(k+2>=minc)push('/');return;}
   double t=tr[i].t;bool b=fmod(X,t)<1;if(b!=(bool)tr[i].b)return;X=b?(double)((int)(-X/t)^-1):(double)(int)(X-X/t);if(X<0)return;i++;rr=0;}};
 auto head=[&](bool all,Hd*fix)->Hd{tr.clear();m.tr=&tr;m.nl=60;m.lim=1e18;m.run();m.tr=nullptr;m.nl=1<<30;cb.assign(tr.size()+1,0);for(size_t i=0;i<tr.size();i++){double p=1/tr[i].t;cb[i+1]=cb[i]-log(tr[i].b?p:1-p);}
   best=Hd();if(all){unsigned long long hh=0;for(int i=0;i<34&&i<(int)tr.size();i++){unsigned long long w;memcpy(&w,&tr[i].t,8);hh=(hh^w)*0x9E3779B97F4A7C15ull+tr[i].b;hh^=hh>>31;}if(!seen.insert(hh).second)return best;dist++;for(double q:TS)for(int u:{141,142,143,144,145}){T=q;MU=u;got="";rec(0,0,0);}}else{T=fix->T;MU=fix->MU;got="";rec(0,0,0);}return best;};
 auto mv=[&]{int k=r()%10;int a=1+r()%34,b=1+r()%34;if(k<4){b=a+1+r()%3;if(b>34)b=34;swap(m.al[a],m.al[b]);}else if(k<6){swap(m.al[a],m.al[b]);}else{int x=m.al[a];if(a<b)for(int i=a;i<b;i++)m.al[i]=m.al[i+1];else for(int i=a;i>b;i--)m.al[i]=m.al[i-1];m.al[b]=x;}};
 int ba[35];memcpy(ba,m.al,sizeof ba);SET(12);double bx=m.run(),opt=bx;long tries=0,found=0,good=0;
 while(el()<secs){memcpy(m.al,ba,sizeof ba);SET(12);int k=1+r()%2;while(k--)mv();m.lim=1e18;double y=m.run();if(y<bx||(y<opt+spread&&r()/4294967296.<exp((bx-y)/2.)))bx=y,memcpy(ba,m.al,sizeof ba);
  for(int q=0;q<1500;q++){memcpy(m.al,ba,sizeof ba);{int k=1+r()%5;while(k--){int a=1+r()%13,b=max(1,min(20,a+(int)(r()%9)-4));if(r()%2)swap(m.al[a],m.al[b]);else{int x=m.al[a];if(a<b)for(int i=a;i<b;i++)m.al[i]=m.al[i+1];else for(int i=a;i>b;i--)m.al[i]=m.al[i-1];m.al[b]=x;}}}SET(r()%24);tries++;Hd h=head(true,nullptr);if(h.g==0)continue;m.lim=1e18;double x=m.run();found++;fprintf(stderr,"f %.2f g %.2f %s T%g MU%d cfg%d hi%d\n",x,h.g,h.s.c_str(),h.T,h.MU,cfg,h.hi);if(x-h.g>opt+spread-h.s.size())continue;good++;
   // anneal rem
   int sv0[35];memcpy(sv0,m.al,sizeof sv0);double L=14,t1=el(),cur=x+off-h.g,bs=cur;Hd bh=h;int bb[35];memcpy(bb,m.al,sizeof bb);
   for(;;){double e=(el()-t1)/L;if(e>1)break;double Tm=.8*pow(.05,e);int sv[35];memcpy(sv,m.al,sizeof sv);mv();Hd g=head(false,&h);if(g.g==0){memcpy(m.al,sv,sizeof sv);continue;}double th=cur-Tm*log((r()+1)/4294967297.);m.lim=(th-off+g.g)*LG;double y=m.run()+off-g.g;if(y<th&&m.bits<=m.lim){cur=y;if(y<bs)bs=y,memcpy(bb,m.al,sizeof bb),bh=g;}else memcpy(m.al,sv,sizeof sv);if(e>.3&&bs>opt-4+7||e>.6&&bs>opt-4+4)break;}
   memcpy(m.al,bb,sizeof bb);m.lim=1e18;double id=m.run();printf("%.3f\t%.3f\t%s\t%g\t%d\t%d\t%d\t%s\t%lld\n",bs+331,id,bh.s.c_str(),bh.T,bh.MU,cfg,bh.hi,m.get().c_str(),bh.X);fflush(stdout);}
 }
 fprintf(stderr,"distinct %ld ",dist);fprintf(stderr,"opt %.2f tries %ld found %ld annealed %ld\n",opt,tries,found,good);}
