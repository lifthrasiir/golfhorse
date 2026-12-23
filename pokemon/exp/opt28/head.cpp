// stage 1: models whose first digits equal a code head. out: alpha th or head ideal
#include <array>
#include <unordered_set>
#include "fast.h"
struct Mv{int a,b,t;double d;};
int main(int c,char**v){for(int i=1;i<c;i++){string s=v[i];auto e=s.find('=');A[s.substr(0,e)]=s.substr(e+1);}
 static Fast f;vector<string>sy;initf(f,sy);setal(f,sy,g("alpha",""));f.ctx=parse_ctx(g("ctx","0,2,~,1,u,-,3"));f.w.resize(7);string form=g("form","pow");for(int k=0;k<7;k++)f.w[k]=form=="pow"?pow(k,.2)-.8:k?k/8.:-.7;
 double base=f.run(),margin=stod(g("margin","1")),secs=stod(g("secs","50"));int al0[35];memcpy(al0,f.al,sizeof al0);printf("base %.3f v=%.5f\n",base,f.lo);
 auto app=[&](const Mv&m){if(m.t==0)swap(f.al[m.a],f.al[m.b]);else{int t=f.al[m.a];if(m.a<m.b)memmove(f.al+m.a,f.al+m.a+1,(m.b-m.a)*4);else memmove(f.al+m.b+1,f.al+m.b,(m.a-m.b)*4);f.al[m.b]=t;}};
 vector<Mv>ms;for(int a=1;a<35;a++)for(int b=1;b<35;b++)for(int t=0;t<2;t++){if(a==b||(t==0&&b<a)||(t==1&&abs(a-b)==1))continue;Mv m{a,b,t,0};app(m);m.d=f.run()-base;memcpy(f.al,al0,sizeof al0);if(m.d<margin)ms.push_back(m);}
 sort(ms.begin(),ms.end(),[](const Mv&x,const Mv&y){return x.d<y.d;});printf("moves %zu best %.3f\n",ms.size(),ms[0].d);
 vector<double>ths;for(int e=3;e<=6;e++)for(int m=1;m<=9;m++)ths.push_back(m*pow(10,e));ths.push_back(1e7);
 // heads: digits after '$'
 struct H{string s;double lo,wd;};vector<H>hs;auto add=[&](string s){double l=0,w=1;for(char ch:s){w/=142;l+=w*((unsigned char)ch+14);}hs.push_back({s,l,w});};
 int minh=stoi(g("minh","3"));if(minh<=3)add("$/*");add("$,/*");for(char ch:string("ABCDEFGHIJKLMNOPQRSTUVWXYZ_abcdefghijklmnopqrstuvwxyz"))add(string("$,")+ch+"/*");
 double T3=50/142.+61/142./142.,T4=50/142.+58/142./142.;bool nm[256]={};for(char ch:string("ABCDEFGHIJKLMNOPQRSTUVWXYZ_abcdefghijklmnopqrstuvwxyz"))nm[ch+14]=true;double wlo=T4-1e-4,whi=(minh<=3?T3:T4)+59/142./142./142.+4e-4;
 int KM=stoi(g("km","5"));mt19937 r(stoi(g("seed","1")));unordered_set<uint64_t>seen,pre;auto t0=chrono::steady_clock::now();long n=0,nn=0,hit=0;f.keep=true;double tol=stod(g("tol","2e-3"));
 while(chrono::duration<double>(chrono::steady_clock::now()-t0).count()<secs){for(int rep=0;rep<200;rep++){
  memcpy(f.al,al0,sizeof al0);double sd=0;int k=1+r()%KM;for(int i=0;i<k;i++){double u=r()/4294967296.;auto&m=ms[(size_t)(ms.size()*u*u)];if(sd+max(0.,m.d)>margin)continue;sd+=m.d;app(m);}
  uint64_t h=0;for(int i=0;i<35;i++)h=h*1000003+f.al[i];if(!seen.insert(h).second)continue;
  n++;f.lim=70;f.run();if(f.lo<wlo-tol||f.lo>whi+tol)continue;nn++;{uint64_t q=0;for(auto&z:f.tw){uint64_t w;double d=z.second;memcpy(&w,&d,8);q=(q^w^z.first)*0x9E3779B97F4A7C15ull;q^=q>>29;}if(!pre.insert(q).second)continue;}
  static double E1[300];for(size_t i=0;i<f.tw.size();i++)E1[i]=1+exp(f.tw[i].second);
  double full=-1;
  f.keep=true;bool deep=false;
  for(double th:ths)for(int o=0;o<10;o++){
    auto sim=[&](int need,int*dg)->int{ // returns number of determined digits (up to need)
      double R=1;unsigned __int128 V=0;int D=0;
      for(size_t i=0;i<f.tw.size();i++){for(int q=0;q<f.nc[i];q++)if(R<th){if(D>=15)break;R*=142;V*=142;D++;}int y=int(R/E1[i])|o;if(y<1||y>=R)return 0;if(f.tw[i].first)R=y;else V+=y,R-=y;
        if(D>=need+2&&(i%4==3||i+1==f.tw.size())){unsigned __int128 a=V,b=V+(unsigned)R-1;for(int k=D;k>need;k--)a/=142,b/=142;if(a==b){for(int k=need-1;k>=0;k--)dg[k]=int(a%142),a/=142;return need;}}}
      return 0;};
    int dg[12];if(!sim(4,dg))continue;
    if(dg[0]!=50||dg[1]!=58||!nm[dg[2]]||(dg[3]!=61&&dg[3]!=58))continue;
    if(!deep){deep=true;f.lim=260;f.run();for(size_t i=0;i<f.tw.size();i++)E1[i]=1+exp(f.tw[i].second);}
    if(!sim(9,dg))continue;auto at=[&](int k){return dg[k]==61&&dg[k+1]==56;};int hk=0;
    if(at(3))hk=5;else if(at(4))hk=6;else if(nm[dg[4]]&&dg[4]!=dg[2]){if(at(5))hk=7;else if(dg[5]==58){if(at(6))hk=8;else if(nm[dg[6]]&&dg[6]!=dg[4]&&dg[6]!=dg[2]&&at(7))hk=9;}}
    if(hk<minh)continue;if(full<0){f.lim=1<<30;f.keep=false;auto t1=f.tw;auto n1=f.nc;full=f.run();f.keep=true;f.tw=t1;f.nc=n1;}if(full>base+margin)break;hit++;string s;for(int k=0;k<hk;k++)s+=char(dg[k]-14);
    printf("HEAD\t%s\t%g\t%d\t%.3f\t%s\n",s.c_str(),th,o,full,getal(f,sy).c_str());fflush(stdout);
  }}}
 printf("n=%ld near=%ld prefixes=%zu hits=%ld\n",n,nn,pre.size(),hit);}
