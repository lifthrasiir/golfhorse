// e2 in.bin out P T form a k head tail : event-synchronous forward encoder, one char per refill (no h). b=X%t<1 X=b?X/t:X-X/t
#include <bits/stdc++.h>
using namespace std;typedef double D;typedef uint32_t U;typedef uint64_t L;
struct S{D X;U n;float s;};struct N{U p;U c;};
int form;D a_,k_;static inline D pre(D X){return form==0?-(D)~(int)X:X;}
static inline D grow(D p,int c){switch(form){case 0:return p*(c+a_)*k_;case 1:return p*k_+c;case 2:return p*k_+(D)c*c;case 3:return p*k_+pow(c,a_);}return 0;}
int main(int c,char**v){vector<D>T_,I;vector<char>w;{ifstream i(v[1],ios::binary);D x[3];while(i.read((char*)x,24)){T_.push_back(x[0]);I.push_back(1/x[0]);w.push_back(x[1]!=0);}}int nd=T_.size();
 D P=atof(v[3]),T=atof(v[4]);form=atoi(v[5]);a_=atof(v[6]);k_=atof(v[7]);string head=v[8],tail=v[9];vector<D>H(nd+1);for(int d=0;d<nd;d++)H[d+1]=H[d]+(w[d]?log(T_[d]):-log(1-I[d]));
 D lam=4.95,nu=0,best=0;vector<D>x0;for(int q=0;q<40;q++)x0.push_back(T*exp(-1.2*-log((q+.5)/40)));
 for(D m=-.6;m<=.6;m+=.04){D lo=1,hi=12;for(int z=0;z<30;z++){D l=(lo+hi)/2,s=0;for(int q=1;q<2048;q++)for(D x:x0)s+=exp(-l*(q<128?1:2)+m*log(grow(x,q)/x));(s>x0.size()?lo:hi)=l;}D R=(1+m)/lo;if(R>best)best=R,lam=lo,nu=m;}
 fprintf(stderr,"ideal %.1f capacity %.1f lam %.3f nu %.2f\n",H[nd]/log(142.),best*H[nd],lam,nu);
 vector<N>ar(1,{0,0});vector<vector<S>>q(nd+1);
 auto run=[&](D&X,int d)->int{while(d<nd&&X>T){D t=T_[d];D k=floor(X*I[d]),r=fma(-k,t,X);if(r<0)r+=t;else if(r>=t)r-=t;if((r<1)!=(bool)w[d])return -1;X=w[d]?X/t:X-X/t;d++;}return d;};
 auto spell=[&](U n){vector<int>r;while(n){r.push_back(ar[n].c);n=ar[n].p;}reverse(r.begin(),r.end());return r;};
 int bestn=1e9;auto fin=[&](S a,int d){D X=a.X;int k=0;while(d<nd){while(!(X>T)){if(k>=(int)tail.size())return;X=grow(pre(X),(unsigned char)tail[k++]);}d=run(X,d);if(d<0)return;}auto r=spell(a.n);int n=0;for(int x:r)n+=x<128?1:2;for(size_t z=0;z+1<r.size();z++)if(r[z]==42&&r[z+1]==47)return;if(n<bestn){bestn=n;ofstream o(v[2]);for(int x:r)o<<x<<' ';o<<endl;fprintf(stderr,"payload %d\n",n);}};
 const int NB=1<<15;vector<L>hs(NB);auto bin=[&](float s){return max(0,min(NB-1,(int)(s*32)+8000));};L pn=0;
 auto sc=[&](D B,D X,int e){return (float)(B-nu*log(X+1)-(1+nu)*H[e]);};
 {D X=0;int d=0,i=0;while(i<(int)head.size()){while(!(X>T)&&i<(int)head.size())X=grow(pre(X),head[i++]);if(X>T)d=run(X,d);if(d<0){printf("head fails\n");return 1;}}fprintf(stderr,"head to %d X %.1f\n",d,X);float s=sc(0,X,d);q[d].push_back({X,0,s});hs[bin(s)]++;pn++;}
 vector<float>cs(2048);{for(int h=1;h<2048;h++)cs[h]=(h<128?1:2)*lam;}vector<int>od;for(int h=1;h<2048;h++)od.push_back(h);
 D th=1e9;L proc=0,gen=0;time_t t0=time(0);int cnt=0;
 for(int d=0;d<nd;d++){
  for(size_t z=0;z<q[d].size();z++){S a=q[d][z];hs[bin(a.s)]--;pn--;
   if(cnt--<=0){cnt=P/50;if(pn<=P)th=1e9;else{L cum=0;int k=0;for(;k<NB&&cum<P;k++)cum+=hs[k];th=(k-8000)/32.;}}
   if(a.s>th)continue;if(H[nd]-H[d]<80)fin(a,d);proc++;
   D B=a.s+nu*log(a.X+1)+(1+nu)*H[d],pX=pre(a.X);D lx=log(T);
   for(int h:od){D X=grow(pX,h);
     if(h>=128){ // lower bound of the score at the next refill: Xfin>=T*e^-5
       if((h&15)==0||h==128){D g=sc(B+cs[h],T,d)-(1+nu)*(log(X)-lx);if(g-5>th){h|=0;D gg=sc(B+cs[h],T,d)-(1+nu)*(log(grow(pX,h+15))-lx);if(gg-5>th){/*skip block*/cs[0]=h+15;}}}
       if(h<=cs[0]&&cs[0]>0&&h>cs[0]-16)continue;}
     int e=run(X,d);gen++;if(e<0||e>=nd)continue;float s=sc(B+cs[h],X,e);if(s>th)continue;ar.push_back({a.n,(U)h});q[e].push_back({X,(U)ar.size()-1,s});hs[bin(s)]++;pn++;}
   cs[0]=0;}
  vector<S>().swap(q[d]);
  if(d%4000==0||pn==0){D bb=(th+(1+nu)*H[d]+nu*log(T))/lam;fprintf(stderr,"%d pend %llu proc %llu gen %.2e bytes(th) %.1f H %.1f loss %.1f arena %zu %lds\n",d,(long long)pn,(long long)proc,(D)gen,bb,H[d]/log(142.),bb-H[d]/log(142.),ar.size(),time(0)-t0);if(!pn)break;}
 }
 printf("%s P%s T%s f%d a%s k%s => %d\n",v[1],v[3],v[4],form,v[6],v[7],bestn);}
