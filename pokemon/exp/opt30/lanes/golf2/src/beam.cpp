// beam in.bin out.txt M T gtype K stype Kz head tail nu : forward beam encoder. gtype 0: X*K+c 1: -~X*c*K 2: ~X*c*K ; stype 0 exact 1 t:1+1/t 2 t**b 3 t:Kz
#include <bits/stdc++.h>
using namespace std;typedef double D;typedef uint32_t U;typedef uint64_t L;
struct S{D X;float s;U n;};struct N{U p;U c;};
int G;D K,Kz,T;int st;static inline int i32(D x){if(fabs(x)<2147483647.)return (int)x;return (int)(U)(L)(long long)fmod(trunc(x),4294967296.);}
static inline D grow(D X,int c){switch(G){case 0:return X*K+c;case 1:return (D)-(D)~i32(X)*c*K;case 2:return (D)~i32(X)*c*K;case 3:return X*c*K+1;case 4:return X*c*K+c;case 5:return X*K-c;case 6:return X*c*K-1;}return 0;}
static inline bool tst(D X,D t){D q=floor(X/t),r=fma(-q,t,X);if(r<0)r+=t;if(r>=t)r-=t;return r<1;}
static inline D shr(D X,D t,bool b){switch(st){case 0:return b?X/t:X-X/t;case 1:return X/(b?t:1+1/t);case 2:return b?X/t:X;case 3:return X/(b?t:Kz);case 4:return trunc(b?X/t:X-X/t);}return 0;}
L rs=88172645463325252ull;static inline U rnd(){rs^=rs<<13;rs^=rs>>7;rs^=rs<<17;return rs>>32;}
int main(int c,char**v){vector<D>f;{ifstream i(v[1],ios::binary);D x;while(i.read((char*)&x,8))f.push_back(x);}size_t nd=f.size()/3;size_t M=atof(v[3]);size_t st0=getenv("ST")?atoi(getenv("ST")):4000,dend=getenv("DE")?atoi(getenv("DE")):1000000;T=atof(v[4]);G=atoi(v[5]);K=atof(v[6]);st=atoi(v[7]);Kz=atof(v[8]);string head=v[9],tail=v[10];
 D lam=4.95,nu=0;{ // eigen
  D H=0,Hs=0;for(size_t d=0;d<nd;d++){D t=f[3*d];bool b=f[3*d+1];H+=b?log(t):-log(1-1/t);Hs-=log(shr(1e6,t,b)/1e6);}D r=Hs/H,best=0;for(D m=-1.5;m<1.5;m+=.01){D lo=.1,hi=30;for(int k=0;k<50;k++){D l=(lo+hi)/2,z=0;for(int q=1;q<2048;q++)z+=exp(-l*(q<128?1:2)+m*log(fabs(grow(1e6,q))/1e6));(z>1?lo:hi)=l;}D R=(1+m*r)*H/lo;if(R>best)best=R,lam=lo,nu=m;}fprintf(stderr,"ideal %.2f shrink ratio %.3f capacity bytes %.1f lam %.3f nu %.2f\n",H/log(142.),r,best,lam,nu);if(c>11){nu=atof(v[11]);}}
 const D BW=16;struct C{int c;float s;};vector<C>ch;for(int q=0;q<2048;q++){if(q==0&&G!=0&&G!=5)continue;ch.push_back({q,(float)(lam*(q<128?1:2)-nu*log(max(1e-9,fabs(grow(1e6,q))/1e6)))});}
 stable_sort(ch.begin(),ch.end(),[](const C&a,const C&b){return a.s<b.s;});float dmin=ch[0].s;vector<D>dh(400);for(auto&q:ch)dh[min(399,(int)((q.s-dmin)*BW))]++;
 vector<S>A,B;vector<N>ar;ar.push_back({0,0});D X=0;size_t d=0;int i=0;if(G==1||G==2)X=0;string bestp;size_t bestn=1e9;
 // deterministic head
 int sub=0;for(;d<nd;){while(sub<f[3*d+2]&&!(X>T)&&i<(int)head.size())X=grow(X,(unsigned char)head[i++]),sub++;if(!(X>T)&&sub<f[3*d+2])break;bool b=tst(X,f[3*d]);if(b!=(f[3*d+1]!=0)){fprintf(stderr,"head fails at %zu\n",d);return 1;}X=shr(X,f[3*d],b);d++;sub=0;}
 fprintf(stderr,"head ok until %zu sub %d i %d\n",d,sub,i);
 A.push_back({X,0,0});D worst=0;L gen=0;size_t lg=0;D lowpop=1e18;time_t t0=time(0);
 vector<S>P,Q;auto spell=[&](U n){vector<int>r;while(n){r.push_back(ar[n].c);n=ar[n].p;}reverse(r.begin(),r.end());return r;};
 auto dump=[&](U n,int extra){ofstream o(v[2]);for(int q:spell(n))o<<q<<' ';o<<endl;};
 for(;d<nd;d++,sub=0){D t=f[3*d];bool want=f[3*d+1]!=0;int nj=f[3*d+2]-sub;D p=want?1/t:1-1/t;B.clear();P.clear();
  for(auto&a:A){if(a.X>T){bool b=tst(a.X,t);if(b==want)B.push_back({shr(a.X,t,b),a.s,a.n});}else P.push_back(a);}
  auto fin=[&](const S&a,int j0){D X=a.X;size_t e=d;int j=j0;int k=0;for(;e<nd;e++,j=0){while(j<f[3*e+2]&&!(X>T)){if(k>=(int)tail.size())return;X=grow(X,(unsigned char)tail[k++]);j++;}D t=f[3*e];bool b=tst(X,t);if(b!=(f[3*e+1]!=0))return;X=shr(X,t,b);}
    auto r=spell(a.n);size_t n=0;for(int q:r)n+=q<128?1:2;if(n<bestn){bool ok=1;for(size_t z=0;z+1<r.size();z++)if(r[z]=='*'&&r[z+1]=='/')ok=0;if(ok){bestn=n;dump(a.n,0);fprintf(stderr,"finish at %zu/%zu: payload %zu\n",d,nd,n);}}};
  for(int j=0;j<nj&&P.size();j++){if(d+400>nd)for(auto&a:P)fin(a,sub+j);
   // threshold
   float s0=1e9;for(auto&a:P)s0=min(s0,a.s);vector<D>ph(2000),kh(2400);for(auto&a:P)ph[min(1999,(int)((a.s-s0)*BW))]++;for(int x=0;x<2000;x++)if(ph[x])for(int y=0;y<400;y++)kh[x+y]+=ph[x]*dh[y];
   D lim=min((D)M*1.0/p,(D)M*40);if(j<nj-1&&d<30)lim=M;D cum=0;int cut=0;D fr=1;for(;cut<2400;cut++){if(cum+kh[cut]>lim){fr=(lim-cum)/kh[cut];break;}cum+=kh[cut];}
   U fu=(U)(fr*4294967295.);Q.clear();
   for(auto&a:P){int x=min(1999,(int)((a.s-s0)*BW));for(auto&q:ch){int y=x+min(399,(int)((q.s-dmin)*BW));if(y>cut)break;if(y==cut&&rnd()>fu)continue;gen++;D X=grow(a.X,q.c);if(X>T||j==nj-1){bool b=tst(X,t);if(X<0)b=1;if(b==want){ar.push_back({a.n,(U)q.c});B.push_back({shr(X,t,b),a.s+q.s,(U)ar.size()-1});}}else{ar.push_back({a.n,(U)q.c});Q.push_back({X,a.s+q.s,(U)ar.size()-1});}}}
   swap(P,Q);if(j==nj-1)P.clear();}
  if(nj<=0)for(auto&a:P){bool b=tst(a.X,t);if(b==want)B.push_back({shr(a.X,t,b),a.s,a.n});}
  if(getenv("VV")&&d>3150)fprintf(stderr,"%zu t %.3f b %d nj %d pop %zu pend %zu -> %zu\n",d,t,want,nj,A.size(),P.size(),B.size());if(B.empty()){fprintf(stderr,"DEAD at %zu\n",d);break;}
  if(B.size()>M*1.4){vector<D>h(4000);float s0=1e9;for(auto&a:B)s0=min(s0,a.s);for(auto&a:B)h[min(3999,(int)((a.s-s0)*BW))]++;D cum=0,fr=1;int cut=0;for(;cut<4000;cut++){if(cum+h[cut]>M){fr=(M-cum)/h[cut];break;}cum+=h[cut];}U fu=(U)(fr*4294967295.);size_t k=0;for(auto&a:B){int y=min(3999,(int)((a.s-s0)*BW));if(y<cut||(y==cut&&rnd()<=fu))B[k++]=a;}B.resize(k);}
  swap(A,B);lowpop=min(lowpop,(D)A.size());
  if(ar.size()>max((size_t)3e7,M*12)){vector<U>mk(ar.size());for(auto&a:A){U n=a.n;while(n&&!mk[n]){mk[n]=1;n=ar[n].p;}}U k=1;for(U z=1;z<ar.size();z++)if(mk[z]){U pp=ar[z].p;ar[k]={pp?mk[pp]:0,ar[z].c};mk[z]=k++;}for(auto&a:A)a.n=a.n?mk[a.n]:0;ar.resize(k);if(getenv("V"))fprintf(stderr,"gc %u\n",k);}
  if(d%st0==0){D n=0,lx=0,mn=1e9;for(size_t q=0;q<A.size();q+=1+A.size()/2000){D k=0;for(U z=A[q].n;z;z=ar[z].p)k+=ar[z].c<128?1:2;mn=min(mn,k);n+=k;lx+=log(A[q].X)/log(142.);lg++;}n/=lg;lx/=lg;lg=0;D H=0;for(size_t e=0;e<=d;e++)H+=f[3*e+1]?log(f[3*e]):-log(1-1/f[3*e]);H/=log(142.);fprintf(stderr,"%zu pop %zu H %.1f bytes %.1f min %.0f X %.2f loss %.2f minpop %.0f gen %.2e %lds\n",d,A.size(),H,n,mn,lx,n-H,lowpop,(D)gen,time(0)-t0);lowpop=1e18;}if(d>=dend)break;
 }
 printf("%s M=%s T=%s g%s K%s s%s %s => %zu\n",v[1],v[3],v[4],v[5],v[6],v[7],v[8],bestn);}
