// stage 2, mirrored coder: keep a matched head, vary late letters, exact encode, DP pack, free-name tail. argv: secs seed margin maxtl ; stdin HEAD lines from hg
#include <array>
#include <functional>
#include <iostream>
#include <sstream>
#include <unordered_set>
#include "fast2.h"
static int F_[4000];static string ctxs(const Fast&f){string s;for(int c:f.ctx)s+=(s.empty()?"":",")+(c==100?string("u"):c==101?string("-"):c==102?string("~"):to_string(c));return s;}
static int pack_cost(const vector<uint8_t>&d,int st,int en){int*f=F_;f[st]=0;for(int k=st+1;k<=en;k++){int b=1000000;if(d[k-1]>=14)b=f[k-1]+1;if(k-2>=st){int v=(d[k-1]+1)*142+d[k-2]+1-15;b=min(b,f[k-2]+(v<2048?2:3));}if(k-3>=st){int v=((d[k-1]+1)*142+d[k-2]+1)*142+d[k-3]+1-15;if(v<65536&&!(v>=0xD800&&v<0xE000))b=min(b,f[k-3]+3);}
  if(k-6>=st){int h=((d[k-4]+1)*142+d[k-5]+1)*142+d[k-6]+1-15,l=((d[k-1]+1)*142+d[k-2]+1)*142+d[k-3]+1-15;if(h>=0xD800&&h<0xDC00&&l>=0xDC00&&l<0xE000)b=min(b,f[k-6]+4);}f[k]=b;}
 for(int k=st;k+1<en;k++)if(d[k]==56&&d[k+1]==61)return 1000000;if(en>st&&(d[en-1]==56||d[en-1]==61))return 1000000;return f[en];}
struct Mv{int a,b,t;};struct Cf{double th;int o;};
int main(int c,char**v){static Fast f;vector<string>sy;initf(f,sy);f.w.resize(7);for(int k=0;k<7;k++)f.w[k]=pow(k,.2)-.8;double secs=atof(v[1]),margin=atof(v[3]);mt19937 r(atoi(v[2]));int maxtl=atoi(v[4]);uint64_t P[12];P[0]=1;for(int i=1;i<12;i++)P[i]=P[i-1]*142;int gb=1<<30;string ln;
 vector<Cf> all;for(int th=30;th<100;th++)for(int o:{0,1,2,10,11})all.push_back({(double)th,o});for(int th=101;th<1000;th++)for(int o=0;o<19;o++)all.push_back({(double)th,o});for(int e=3;e<=6;e++)for(int m=1;m<=9;m++)for(int o=0;o<19;o++)all.push_back({m*pow(10,e),o});
 while(getline(cin,ln)){vector<string>q;{stringstream ss(ln);string t;while(getline(ss,t,'\t'))q.push_back(t);}if(q.size()<8||q[0]!="HEAD")continue;string head=q[1];int hk=head.size();setal(f,sy,q[5]);f.ctx=parse_ctx(q[6]);int r0=stoi(q[7]);f.um=stoi(q[8]);
  string tail=hk==4?"*/K,A,l,D=s=>[":hk==5?"*/,A,l,D=s=>[":hk==6?"*/A,l,D=s=>[":hk==7?"*/,l,D=s=>[":"*/l,D=s=>[";string fixed;for(int k=0;k<hk-2;k+=2)fixed+=head[k];string fr;for(char ch:string("$ABCDEFGHIJKLMNOPQRSTUVWXYZ_abcdefghijklmnopqrstuvwxyz"))if(fixed.find(ch)==string::npos)fr+=ch;
  vector<double> I;vector<uint8_t> dg;double Rf;auto pre=[&]{I.resize(f.tw.size());for(size_t i=0;i<I.size();i++)I[i]=1/(1+exp(-f.tw[i].second));};
  auto sim=[&](const Cf&q)->bool{double R=r0;dg.clear();bool hc=false;for(size_t i=0;i<I.size();i++){for(int z=0;z<f.nc[i];z++)if(R<q.th)R*=142,dg.push_back(0);double g=R*I[i];auto op=[&](int x){return q.o<10?x|q.o:x^(q.o-9);};int ya=op((int)(g*(1-1e-12))),yb=op((int)(g*(1+1e-12)));if(ya!=yb)return false;int y=(int)R-ya;if(f.tw[i].first?y<1:(y>=R||y<0))return false;if(f.tw[i].first)R=y;else{int ca=y,id=(int)dg.size()-1;while(ca>0&&id>=0){int s=dg[id]+ca;dg[id]=s%142;ca=s/142;id--;}if(ca)return false;R-=y;}
    if(!hc&&(int)dg.size()>hk+4){hc=true;for(int k=0;k<hk;k++)if(dg[k]!=(unsigned char)head[k]+15)return false;}}Rf=R;return true;};
  auto app=[&](const Mv&m){if(m.t==0)swap(f.al[m.a],f.al[m.b]);else{int t=f.al[m.a];if(m.a<m.b)memmove(f.al+m.a,f.al+m.a+1,(m.b-m.a)*4);else memmove(f.al+m.b+1,f.al+m.b,(m.a-m.b)*4);f.al[m.b]=t;}};
  f.keep=true;f.lim=1<<30;double base=f.run(),bi=base,cc=base;pre();vector<Cf> cf;{auto sv=I;I.resize(150);auto tw=f.tw;for(auto&q:all){if(!sim(q))continue;bool ok=true;for(int k=0;k<hk;k++)ok&=dg[k]==(unsigned char)head[k]+15;if(ok)cf.push_back(q);}I=sv;}fprintf(stderr,"%s base %.3f configs %zu\n",head.c_str(),base,cf.size());if(cf.empty())continue;
  int cur[35];memcpy(cur,f.al,sizeof cur);unordered_set<uint64_t> seen;map<int,int> hist;long n=0,nm=0,ne=0;int lb=1<<30;auto t0=chrono::steady_clock::now();
  while(chrono::duration<double>(chrono::steady_clock::now()-t0).count()<secs){memcpy(f.al,cur,sizeof cur);if(n){int k=1+r()%2;for(int i=0;i<k;i++){Mv m;m.a=1+r()%34;m.b=r()%4?m.a+(int)(r()%7)-3:1+r()%34;m.t=r()%2;if(m.b<1||m.b>34||m.a==m.b)continue;app(m);}}n++;uint64_t h=0;for(int i=0;i<35;i++)h=h*1000003+f.al[i];if(!seen.insert(h).second)continue;double x=f.run();if(x>bi+margin)continue;pre();bool any=false;
   for(auto&q:cf){if(!sim(q))continue;int D=dg.size();bool ok=true;for(int i=0;i<hk;i++)ok&=dg[i]==(unsigned char)head[i]+15;if(!ok)continue;any=true;ne++;int code=q.th<100?369:370;auto cv=[&](vector<uint8_t> d){for(auto&z:d)z=(z+141)%142;return d;};if(code+pack_cost(cv(dg),hk,D-maxtl-1)>min(gb,lb)+1&&n>1)continue;
    for(int tl=maxtl;tl>=0;tl--){uint64_t M=P[tl],low=0,R=(uint64_t)Rf;for(int k=D-tl;k<D;k++)low=low*142+dg[k];vector<pair<uint64_t,uint64_t>>iv;if(low+R<=M)iv.push_back({low,low+R});else{iv.push_back({low,M});iv.push_back({0,low+R-M});if(tl==0)iv={{0,1}};}
     string used,as;int cnt=0;function<void(int,uint64_t)>rec=[&](int i,uint64_t Pp){if(cnt>200)return;uint64_t lo=Pp*P[tl-i],up=(Pp+1)*P[tl-i];bool hit=false;for(auto&w:iv)if(lo<w.second&&up>w.first)hit=true;if(!hit)return;
      if(i==tl){cnt++;uint64_t ca=(Pp+M-low)%M;auto d2=dg;int id=D-1;while(ca>0&&id>=0){uint64_t s=d2[id]+ca;d2[id]=s%142;ca=s/142;id--;}for(int z=0;z<hk;z++)if(d2[z]!=(unsigned char)head[z]+15)return;int pc=code+pack_cost(cv(d2),hk,D-tl);if(pc>900000)return;hist[pc]++;lb=min(lb,pc);if(pc<gb){gb=pc;printf("HIT\t%d\t%s\t%g\t%d\t%d\t%s\t%s\t%.3f\t%s\t%d\t%d\n",pc,head.c_str(),q.th,q.o,tl,used.empty()?"-":used.c_str(),ctxs(f).c_str(),x,getal(f,sy).c_str(),r0,f.um);fflush(stdout);}return;}
      char ch=tail[i];if(isalpha(ch)){for(char k:fr)if(used.find(k)==string::npos){used+=k;rec(i+1,Pp*142+(unsigned char)k+15);used.pop_back();}}else rec(i+1,Pp*142+(unsigned char)ch+15);};
     rec(0,0);}}
   if(any){nm++;if(x<bi)bi=x;if(x<cc+.15||r()%8==0){memcpy(cur,f.al,sizeof cur);cc=x;}}}
  printf("%s r0=%d n=%ld models=%ld enc=%ld ideal %.3f->%.3f best %d |",head.c_str(),r0,n,nm,ne,base,bi,lb);int k=0;for(auto&h:hist)if(k++<5)printf(" %d:%d",h.first,h.second);puts("");fflush(stdout);}}
