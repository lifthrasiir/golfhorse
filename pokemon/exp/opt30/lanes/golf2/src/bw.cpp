// bw in.bin out.txt M T K head tail [real=0] [SH=7]: backward DP encoder for h=h>>SH||CC ; int state X=X*!b-X/t^-b (real unsupported)
#include <bits/stdc++.h>
using namespace std;typedef double D;typedef uint32_t U;typedef uint64_t L;typedef long long ll;
struct S{ll X;int k;int r;int c;float s;U bp;int ch;}; // start-of-decision state; ch list via node
struct N{U p;int c;};
int main(int c,char**v){vector<D>T_;vector<char>w;{ifstream i(v[1],ios::binary);D x[3];while(i.read((char*)x,24)){T_.push_back(x[0]);w.push_back(x[1]!=0);}}int nd=T_.size();
 size_t M=atof(v[3]);ll T=atof(v[4]),K=atoi(v[5]);string head=v[6],tail=v[7];int SH=c>8?atoi(v[8]):7;D lam=log(K);
 auto fwd=[&](ll X,int d){D t=T_[d];bool b=fmod((D)X,t)<1;if(b!=(bool)w[d])return -1LL;return b?(ll)(X/t):(ll)(X-X/t);};
 // head
 ll hx=0;int hd=0;{size_t i=0;while(1){while(hx<=T&&i<head.size())hx=hx*K+head[i++];if(hx<=T)break;ll y=fwd(hx,hd);if(y<0){printf("head fails at %d\n",hd);if(getenv("NH")){hd=0;hx=500;break;}return 1;}hx=y;hd++;}}fprintf(stderr,"head to d%d X %lld\n",hd,hx);
 vector<N>ar(1,{0,0});vector<S>A,B;mt19937_64 R(7);uniform_real_distribution<D>u(0,1);
 for(int r=0;r<4;r++){size_t n=M*(r<1?1:r<2?40:400);for(size_t q=0;q<n;q++){ll X=exp(u(R)*log((D)T*K/20));A.push_back({X,0,r,0,0,0,0});}}
 auto pend=[&](int k){int n=0;while(k){n++;k>>=SH;}return n;};
 auto score=[&](S&a){a.s=a.c*lam+log((D)a.X+.5)+pend(a.k)*lam-a.r*lam;};
 int best=1e9;U bn=0;unordered_map<L,U>mp;
 for(int d=nd-1;d>=hd;d--){B.clear();D t=T_[d];
  auto put=[&](S x){score(x);B.push_back(x);};
  auto refill=[&](auto&self,const S&y,int dep)->void{ // y: state right after a digit was added
   if(dep>4)return;int res=y.X%K;
   auto go=[&](int g,int cost,int nk,int nr,int ch){if(y.X<g)return;ll X=(y.X-g)/K;if(X>T)return;S z=y;z.X=X;z.k=nk;z.r=nr;z.c+=cost;z.ch=ch;if(ch>=0){ar.push_back({y.bp,ch});z.bp=ar.size()-1;}put(z);if(X>0)self(self,z,dep+1);};
   if(y.r){int g=(unsigned char)tail[y.r-1];if(y.k==0&&g%K==res)go(g,0,0,y.r-1,-1);return;}
   int lo=y.k<<SH;int g=lo+((res-lo%K)+K)%K;for(;g<lo+(1<<SH)&&g<65536;g+=K){if(!(g>=0xD800&&g<0xE000))go(g,g<128?1:g<2048?2:3,0,0,g);if(g>0&&g<=(65535>>SH))go(g,0,g,0,-1);}};
  for(auto&a:A){ll y0=w[d]?(ll)floor(a.X*t)-1:(ll)floor(a.X*t/(t-1))-2,y1=w[d]?y0+3:(ll)floor((a.X+1)*t/(t-1))+2;if(!w[d]&&y1-y0>60)y1=y0+60;
   for(ll y=max(0LL,y0);y<=y1;y++)if(y>T&&y<=T*K+65535&&fwd(y,d)==a.X){S z=a;z.X=y;put(z);refill(refill,z,0);}}
  if(d==hd){for(auto&b:B)if(b.X==hx&&b.k==0&&b.r==0&&b.c<best)best=b.c,bn=b.bp;D ms=1e9;for(auto&b:B)ms=min(ms,(D)b.s);fprintf(stderr,"B %zu best score-equiv %.2f\n",B.size(),(ms-log(hx+.5))/lam);break;}
  if(B.empty()){printf("dead at %d\n",d);return 1;}
  // dedupe
  sort(B.begin(),B.end(),[](const S&a,const S&b){if(a.X!=b.X)return a.X<b.X;if(a.k!=b.k)return a.k<b.k;if(a.r!=b.r)return a.r<b.r;return a.c<b.c;});
  size_t n=0;for(size_t q=0;q<B.size();q++)if(!q||B[q].X!=B[q-1].X||B[q].k!=B[q-1].k||B[q].r!=B[q-1].r)B[n++]=B[q];B.resize(n);
  if(d<nd-60||1){if(n>M*(d>nd-40?400:1)){size_t m=M*(d>nd-40?400:1);nth_element(B.begin(),B.begin()+m,B.end(),[](const S&a,const S&b){return a.s<b.s;});B.resize(m);}}
  swap(A,B);
  if(ar.size()>2e8){fprintf(stderr,"arena\n");vector<U>mk(ar.size());for(auto&a:A){U n=a.bp;while(n&&!mk[n]){mk[n]=1;n=ar[n].p;}}U k=1;for(U z=1;z<ar.size();z++)if(mk[z]){U p=ar[z].p;ar[k]={p?mk[p]:0,ar[z].c};mk[z]=k++;}for(auto&a:A)a.bp=a.bp?mk[a.bp]:0;ar.resize(k);}
  if(d%5000==0){D ms=1e9,mx=-1e9;for(auto&a:A)ms=min(ms,(D)a.s),mx=max(mx,(D)a.s);D H=0;for(int e=d;e<nd;e++)H+=w[e]?log(T_[e]):-log(1-1/T_[e]);fprintf(stderr,"d%d n%zu loss min %.2f max %.2f bytes (H %.1f)\n",d,A.size(),(ms-H)/lam,(mx-H)/lam,H/lam);}
 }
 printf("M%s T%s K%s => %d\n",v[3],v[4],v[5],best);if(best<1e9){ofstream o(v[2]);while(bn){o<<ar[bn].c<<' ';bn=ar[bn].p;}o<<endl;}}
