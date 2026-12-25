// ev in.bin out.txt P T K head tail use3 [sh=7] : event-synchronous forward encoder for  X>T?0:X=X*K+(h=h>>sh||CC)  b=X%t<1  X=b?X/t:X-X/t
#include <bits/stdc++.h>
using namespace std;typedef double D;typedef uint32_t U;typedef uint64_t L;
struct S{D X;U n;float s;int h;};struct N{U p;U c;};
L rs=88172645463325252ull;static inline U rnd(){rs^=rs<<13;rs^=rs>>7;rs^=rs<<17;return rs>>32;}
double cn[60000],cp[60000];int main(int c,char**v){vector<D>T_,I;vector<char>w;vector<int>nj;{ifstream i(v[1],ios::binary);D x[3];while(i.read((char*)x,24)){T_.push_back(x[0]);I.push_back(1/x[0]);w.push_back(x[1]!=0);nj.push_back(x[2]);}}int nd=T_.size();
 D P=atof(v[3]),T=atof(v[4]),K=atof(v[5]);string head=v[6],tail=v[7];int u3=atoi(v[8]),sh=c>9?atoi(v[9]):7;D lam=log(K);vector<D>H(nd+1);for(int d=0;d<nd;d++)H[d+1]=H[d]+(w[d]?log(T_[d]):-log(1-I[d]));
 vector<N>ar(1,{0,0});vector<vector<S>>q(nd+1);
 // run: advance until refill needed; returns d or -1 dead, nd = done
 auto run=[&](D&X,int d)->int{while(d<nd&&X>T){D t=T_[d];D k=floor(X*I[d]),r=fma(-k,t,X);if(r<0)r+=t;else if(r>=t)r-=t;cn[d]++;if((r<1)==(bool)w[d])cp[d]++;else return -1;X=w[d]?X/t:X-X/t;d++;}return d;};
 auto spell=[&](U n){vector<int>r;while(n){r.push_back(ar[n].c);n=ar[n].p;}reverse(r.begin(),r.end());return r;};auto by=[](int c){return c<128?1:c<2048?2:3;};
 auto pend=[&](int h){int k=0;while(h>>=sh)k++;return k;};
 int bestn=1e9;
 auto fin=[&](S a,int d){D X=a.X;int h=a.h,k=0;while(d<nd){while(!(X>T)){if(h>>sh)h>>=sh;else{if(k>=(int)tail.size())return;h=(unsigned char)tail[k++];}X=X*K+h;}d=run(X,d);if(d<0)return;}auto r=spell(a.n);int n=0;for(int x:r)n+=by(x);if(n<bestn){bestn=n;ofstream o(v[2]);for(int x:r)o<<x<<' ';o<<endl;fprintf(stderr,"payload %d\n",n);}};
 // head
 {D X=0;int d=0,i=0,h=0;while(i<(int)head.size()){while(!(X>T)&&i<(int)head.size())X=X*K+(h=head[i++]);if(X>T)d=run(X,d);if(d<0){fprintf(stderr,"head fails\n");return 1;}}fprintf(stderr,"ideal %.1f (K: %.1f) head to %d X %.1f\n",H[nd]/log(142.),H[nd]/lam,d,X);q[d].push_back({X,0,0,h});}
 vector<L>hs(1<<14);auto bin=[&](float s){return max(0,min((1<<14)-1,(int)(s*32)+3000));};L pn=1;hs[bin(0)]++;L proc=0,gen=0;time_t t0=time(0);int maxd=0;
 for(int d=0;d<nd;d++){
  for(size_t z=0;z<q[d].size();z++){S a=q[d][z];int bn=bin(a.s);hs[bn]--;pn--;
   // threshold: P best pending
   if(pn>P&&!(a.h>>sh)){L cum=0;int k=0;for(;k<bn&&cum<P;k++)cum+=hs[k];if(cum>=P)continue;}
   if(H[nd]-H[d]<60)fin(a,d);
   auto push=[&](D X,U n,int h,D B){int e=run(X,d);if(e<0)return;if(e>=nd)return;ar.push_back({a.n,n});float s=B-pend(h)*lam-H[e];q[e].push_back({X,n==~0u?(ar.pop_back(),a.n):(U)ar.size()-1,s,h});hs[bin(s)]++;pn++;};
   D B=a.s+H[d]+pend(a.h)*lam,X=a.X*K;proc++;
   if(a.h>>sh){int h=a.h>>sh;push(X+h,~0u,h,B);continue;}
   int last=a.n?ar[a.n].c:0;
   for(int h=0;h<2048;h++){if(h==47&&last==42)continue;push(X+h,h,h,B+(h<128?1:2)*lam);}gen+=2048;
   if(u3){for(int h=u3;h<65536;h++){if(h==0xD800)h=0xE000;push(X+h,h,h,B+3*lam);}gen+=65536-u3;}
  }
  if(getenv("DBG")){fprintf(stderr,"d%d t%.2f b%d H%.1f q%zu pend%lld \n",d,T_[d],w[d],H[d],q[d].size(),(long long)pn);}
  vector<S>().swap(q[d]);
  if(d%4000==0||pn==0){fprintf(stderr,"%d pend %llu proc %llu gen %.2e excess %.2f nats arena %zu %lds\n",d,(long long)pn,(long long)proc,(D)gen,0.,ar.size(),time(0)-t0);if(!pn)break;}
 }
for(int d=0;d<240;d++)printf("%d b%d t %.4f n %.0f pass %.4f exp %.4f\n",d,w[d],T_[d],cn[d],cp[d]/cn[d],w[d]?I[d]:1-I[d]); printf("P%s T%s K%s => %d\n",v[3],v[4],v[5],bestn);}
