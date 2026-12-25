// ANS encoder: argv: trace.bin T M H off x0 tailtext(after payload) free-letters-positions tmin head(hex/none) out
// backward from all end states, coalescing; cost-minimising pack.
#include <bits/stdc++.h>
using namespace std;typedef long long ll;typedef vector<int> VI;
struct S{ll x;int org;double g[7];int d[7];}; // g[k] cost of digits from k-th newest... d[0] newest(leftmost)
static ll T_;static int MU,H,OFF;
static double chc(const int*d,int L){ // cost of char(s) covering d[0..L-1] , inf if impossible
 const double I=1e9;if(L==1){int v=d[0]-OFF;return v>=0&&v<128&&d[0]>0?1:I;}
 if(L==2){if(d[1]<=0)return I;ll v=(ll)d[1]*H+d[0]-OFF;return v<128?I:v<2048?2:3;}
 if(L==3){if(d[2]<=0)return I;ll v=((ll)d[2]*H+d[1])*H+d[0]-OFF;return v>65535||(v>=0xd800&&v<0xe000)?I:3;}
 if(L==6){if(d[2]<=0||d[5]<=0)return I;ll a=((ll)d[2]*H+d[1])*H+d[0]-OFF,b=((ll)d[5]*H+d[4])*H+d[3]-OFF;return a>=0xd800&&a<0xdc00&&b>=0xdc00&&b<0xe000?4:I;}return I;}
static inline double push(S&s,int d){for(int k=6;k>0;k--)s.d[k]=s.d[k-1],s.g[k]=s.g[k-1];s.d[0]=d;double b=1e9;for(int L:{1,2,3,6})if(s.g[L]<1e8)b=min(b,s.g[L]+chc(s.d,L));s.g[0]=b;return b;}
struct Dc{double t;int b,n;};static vector<Dc> E;
static inline ll fwd(ll x,double t,int&b){b=fmod((double)x,t)<1;double v=(b?0.:(double)x)-(double)x/t;return (int)v^-b;}
static inline ll back(ll y,double t,int b){ // find x with fwd(x)=y
 ll x0=b?(ll)ceil((y+1)*t):(ll)floor(y*(t/(t-1)));for(ll x=max(0ll,x0-2);x<=x0+3;x++){if(x>=2147483648ll)return -1;int q;if(fwd(x,t,q)==y&&q==b)return x;}return -1;}
int main(int c,char**v){FILE*f=fopen(v[1],"rb");double z[3];while(fread(z,8,3,f)==3)E.push_back({z[0],(int)z[1],(int)z[2]});fclose(f);T_=atof(v[2]);MU=atoi(v[3]);H=atoi(v[4]);OFF=atoi(v[5]);
 ll X0=atoll(v[6]);string tail=v[7];int tm=atoi(v[8]);ll cap=T_*MU+H;
 // tail[k]: '?' = free letter
 vector<S> A;S z0;for(int k=0;k<7;k++)z0.g[k]=1e9,z0.d[k]=0;z0.g[0]=0;
 int n=E.size();
 // step: process decision i backwards then unread
 vector<vector<int>> tdig; // digits of tail in reading order
 // simulate phase 1 from every end state: emit tm tail digits that must match
 struct P{ll x;int e;};
 auto stepx=[&](ll x,int i,int*ds,int&nd)->ll{x=back(x,E[i].t,E[i].b);nd=0;if(x<0)return -1;if(x>=cap||x<T_)return -1;
   // unread as few digits as allows the previous decision's input < cap
   int N=E[i].n;double ex=i?(E[i-1].b?E[i-1].t:E[i-1].t/(E[i-1].t-1)):1;
   while(nd<N){ if(x>=T_&&i&&(x+2)*ex<cap-2)break; if(!i)break; int d=x%MU;ll q=x/MU;if(d==0&&H>MU){d=MU;q--;} if(q<0||q>=T_)return -1;ds[nd++]=d;x=q;if((x+2)*ex<cap-2)break;}
   if(nd<N&&nd==0&&x<T_&&i)return -1; // decoder would read more
   return x;};
 auto okt=[&](int k,int d){char ch=tail[tm-1-k];if(ch=='?')return (d>=65+OFF&&d<=90+OFF)||(d>=97+OFF&&d<=122+OFF)||d==36+OFF||d==95+OFF;return d==(unsigned char)ch+OFF;};
 for(int e=0;e<1;e++){}
 long cnt=0;for(ll e=0;e<cap;e++){ll x=e;int i=n-1,k=0;bool ok=true;int ds[8],nd;S s=z0;s.x=x;s.org=e;while(ok&&k<tm){x=stepx(x,i,ds,nd);if(x<0){ok=false;break;}for(int q=0;q<nd;q++){if(k<tm){if(!okt(k,ds[q])){ok=false;break;}k++;}else push(s,ds[q]);}i--;if(n-i>400)ok=false;}
   if(ok){s.x=x;s.org=e;s.d[6]=i;/*start idx*/ A.push_back(s);cnt++;}if(cnt>3000000)break;}
 fprintf(stderr,"tail matches %ld\n",cnt);
 // group by start index: insert when loop reaches i
 map<int,vector<S>> byi;for(auto&s:A){int i=s.d[6];s.d[6]=0;byi[i].push_back(s);}A.clear();int st=byi.empty()?-1:byi.rbegin()->first;long work=0;
 for(int i=st;i>=0;i--){auto it=byi.find(i);if(it!=byi.end())for(auto&s:it->second)A.push_back(s);size_t w=0;for(size_t a=0;a<A.size();a++){S s=A[a];int ds[8],nd;ll x=stepx(s.x,i,ds,nd);if(x<0)continue;bool ok=true;for(int q=0;q<nd;q++)push(s,ds[q]);if(min({s.g[0],s.g[1],s.g[2],s.g[3]})>1e8)ok=false;if(!ok)continue;s.x=x;A[w++]=s;}A.resize(w);work+=w;
  if(i%16==0){sort(A.begin(),A.end(),[](const S&a,const S&b){return a.x!=b.x?a.x<b.x:min(a.g[0],a.g[1]+.5)<min(b.g[0],b.g[1]+.5);});size_t u=0;for(size_t a=0;a<A.size();a++)if(!u||A[u-1].x!=A[a].x)A[u++]=A[a];A.resize(u);}
  if(i%5000==0)fprintf(stderr,"i %d states %zu\n",i,A.size());if(A.empty())break;}
 // finish: x at decision 0 after reads: unread down to X0
 double best=1e9;S bs;map<int,int> hist;for(auto&s:A){S q=s;for(;;){if(q.x==X0){if(q.g[0]<1e8)hist[(int)q.g[0]]++;if(q.g[0]<best)best=q.g[0],bs=q;break;}if(q.x<X0)break;int d=q.x%MU;q.x/=MU;if(d==0&&H>MU)d=MU,q.x--;push(q,d);}}
 for(auto&h:hist)fprintf(stderr,"%d:%d ",h.first,h.second);fprintf(stderr,"\nwork %ld\n",work);if(best>1e8){puts("none");return 1;}
 // replay
 {vector<int> dg;ll x=bs.org;int ds[8],nd;for(int i=n-1;i>=0;i--){x=stepx(x,i,ds,nd);for(int q=0;q<nd;q++)dg.push_back(ds[q]);}while(x!=X0){int d=x%MU;x/=MU;if(d==0&&H>MU)d=MU,x--;dg.push_back(d);}
  reverse(dg.begin(),dg.end());printf("%g %d\n",best,(int)dg.size());for(int d:dg)printf("%d ",d);puts("");}
}
