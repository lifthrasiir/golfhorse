// stage 2: keep a matched head, randomise late decisions, exact encode + DP pack + free-name tail
// stdin: HEAD lines. args: ctx= secs= margin= maxtl=
#include <array>
#include <unordered_set>
#include <functional>
#include <iostream>
#include <sstream>
#include "fast.h"
// min UTF-8 bytes for digits [st,en); 1/2/3/4(surrogate pair)-byte chars. 1e6 if impossible or has "*/"
static int F_[4000];
int pack_cost(const vector<uint8_t>& d, int st, int en) {
  int*f=F_; f[st]=0;
  for(int k=st+1;k<=en;k++){int b=1000000;
    if(d[k-1]>=14)b=f[k-1]+1;
    if(k-2>=st){int v=(d[k-1]+1)*142+d[k-2]+1-15;int c=f[k-2]+(v<2048?2:3);if(c<b)b=c;}
    if(k-3>=st){int v=((d[k-1]+1)*142+d[k-2]+1)*142+d[k-3]+1-15;if(v<65536&&!(v>=0xD800&&v<0xE000)){int c=f[k-3]+3;if(c<b)b=c;}}
    if(k-6>=st){int h=((d[k-4]+1)*142+d[k-5]+1)*142+d[k-6]+1-15,l=((d[k-1]+1)*142+d[k-2]+1)*142+d[k-3]+1-15;if(h>=0xD800&&h<0xDC00&&l>=0xDC00&&l<0xE000){int c=f[k-6]+4;if(c<b)b=c;}}
    f[k]=b;}
  for(int k=st;k+1<en;k++)if(d[k]==56&&d[k+1]==61)return 1000000;
  if(en>st&&(d[en-1]==56||d[en-1]==61))return 1000000;
  return f[en];
}


struct Mv{int a,b,t;double d;};
int main(int c,char**v){for(int i=1;i<c;i++){string s=v[i];auto e=s.find('=');A[s.substr(0,e)]=s.substr(e+1);}
 static Fast f;vector<string>sy;initf(f,sy);f.ctx=parse_ctx(g("ctx",""));f.w.resize(7);for(int k=0;k<7;k++)f.w[k]=pow(k,.2)-.8;
 double secs=stod(g("secs","20")),margin=stod(g("margin","1"));int maxtl=stoi(g("maxtl","6"));int gb=1<<30;string ln;mt19937 r(stoi(g("seed","1")));
 uint64_t P[12];P[0]=1;for(int i=1;i<12;i++)P[i]=P[i-1]*142;
 while(getline(cin,ln)){vector<string>q;{stringstream ss(ln);string t;while(getline(ss,t,'\t'))q.push_back(t);}if(q.size()<6||q[0]!="HEAD")continue;
  string head=q[1];double th=stod(q[2]);int o=stoi(q[3]);int hk=head.size();setal(f,sy,q[5]);
  // tail text and names already fixed ($ and head letters)
  string tail=hk==5?"*/,u,l=-1,D=K":hk==6?"*/u,l=-1,D=K":hk==7?"*/,l=-1,D=K":hk==8?"*/l=-1,D=K":"*/=-1,D=K";
  string fixed="$";if(hk>=5)fixed+=head[2];if(hk>=7)fixed+=head[4];if(hk>=9)fixed+=head[6];string fr;for(char ch:string("ABCDEFGHIJKLMNOPQRSTUVWXYZ_abcdefghijklmnopqrstuvwxyz"))if(fixed.find(ch)==string::npos)fr+=ch;
  int al0[35];memcpy(al0,f.al,sizeof al0);f.keep=false;f.lim=1<<30;double base=f.run();double lb=base;int lbB=1<<30;
  static vector<double>E1;long n=0,ne=0;auto t0=chrono::steady_clock::now();unordered_set<uint64_t>seen;
  auto app=[&](const Mv&m){if(m.t==0)swap(f.al[m.a],f.al[m.b]);else{int t=f.al[m.a];if(m.a<m.b)memmove(f.al+m.a,f.al+m.a+1,(m.b-m.a)*4);else memmove(f.al+m.b+1,f.al+m.b,(m.a-m.b)*4);f.al[m.b]=t;}};
  int cur[35];memcpy(cur,al0,sizeof cur);double cc=base,bi=base;
  while(chrono::duration<double>(chrono::steady_clock::now()-t0).count()<secs){
   if(n){memcpy(f.al,cur,sizeof cur);int k=1+r()%2;for(int i=0;i<k;i++){Mv m;m.a=1+r()%34;m.b=r()%4?m.a+(int)(r()%7)-3:1+r()%34;m.t=r()%2;if(m.b<1||m.b>34||m.a==m.b)continue;app(m);}}
   n++;uint64_t h=0;for(int i=0;i<35;i++)h=h*1000003+f.al[i];if(!seen.insert(h).second)continue;
   auto sim=[&](size_t N,vector<uint8_t>&dg,double&Rf){double R=1;dg.clear();size_t e=0;for(size_t i=0;i<N;i++){double E=1+exp(f.tw[i].second);for(int q=0;q<f.nc[i];q++)if(R<th)R*=142,dg.push_back(0);int y=int(R/E)|o;if(y<1||y>=R)return false;if(f.tw[i].first)R=y;else{int ca=y,id=(int)dg.size()-1;while(ca>0&&id>=0){int s=dg[id]+ca;dg[id]=s%142;ca=s/142;id--;}if(ca)return false;R-=y;}}Rf=R;return true;};
   vector<uint8_t>dg;double Rf;f.keep=true;f.lim=200;f.run();if(!sim(f.tw.size(),dg,Rf))continue;bool ok=true;for(int i=0;i<hk;i++)ok&=dg[i]==(unsigned char)head[i]+14;if(!ok)continue;
   f.lim=1<<30;double x=f.run();if(x>bi+margin)continue;if(x<bi)bi=x;if(x<cc+.15||r()%8==0){memcpy(cur,f.al,sizeof cur);cc=x;}
   if(!sim(f.tw.size(),dg,Rf))continue;ne++;int D=dg.size();for(int i=0;i<hk;i++)ok&=dg[i]==(unsigned char)head[i]+14;if(!ok)continue;
   if(pack_cost(dg,hk,D-maxtl-1)>min(gb,lbB)+1&&n>1)continue;
   for(int tl=maxtl;tl>=0;tl--){uint64_t M=P[tl],low=0,R=(uint64_t)Rf;for(int k=D-tl;k<D;k++)low=low*142+dg[k];vector<pair<uint64_t,uint64_t>>iv;if(low+R<=M)iv.push_back({low,low+R});else{iv.push_back({low,M});iv.push_back({0,low+R-M});if(tl==0)iv={{0,1}};}
    string used,as;int cnt=0;function<void(int,uint64_t)>rec=[&](int i,uint64_t Pp){if(cnt>200)return;uint64_t lo=Pp*P[tl-i],up=(Pp+1)*P[tl-i];bool hit=false;for(auto&w:iv)if(lo<w.second&&up>w.first)hit=true;if(!hit)return;
     if(i==tl){cnt++;uint64_t ca=(Pp+M-low)%M;auto d2=dg;int id=D-1;while(ca>0&&id>=0){uint64_t s=d2[id]+ca;d2[id]=s%142;ca=s/142;id--;}for(int z=0;z<hk;z++)if(d2[z]!=(unsigned char)head[z]+14)return;int pc=pack_cost(d2,hk,D-tl);
       if(pc<lbB){lbB=pc;}if(pc<gb||(pc==gb&&pc<100000&&r()%50==0)){gb=pc;printf("HIT\t%d\t%s\t%g\t%d\t%d\t%s\t%s\t%.3f\t%s\n",374+pc,head.c_str(),th,o,tl,used.empty()?"-":used.c_str(),g("ctx","").c_str(),x,getal(f,sy).c_str());fflush(stdout);}return;}
     char ch=tail[i];if(isalpha(ch)){for(char k:fr)if(used.find(k)==string::npos){used+=k;rec(i+1,Pp*142+(unsigned char)k+14);used.pop_back();}}else rec(i+1,Pp*142+(unsigned char)ch+14);};
    rec(0,0);}
  }
  fprintf(stderr,"%s th=%g o=%d n=%ld enc=%ld ideal %.3f->%.3f best payload %d\n",head.c_str(),th,o,n,ne,base,bi,lbB);
 }}
