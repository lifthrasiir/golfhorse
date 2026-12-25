// fast exact annealer (alphabet, optional ctx order). ctx j-exprs over y,A ; init exprs over y,A,j,k ; mk over l ; U = const per b
#include "m.h"
struct SA{Trie T;vector<Ex> cx;vector<string> cs;Ex i0,i1,W,cls,mk;bool guard=true;Ex U;int T0i=4;D lt0=0;vector<int> al;
 static const int HS=1<<18;D UV[NV];struct Ent{u64 k;float p,q,lr;int st;};vector<Ent> h;int stamp=0;D ew[16];u64 lH[40];int lL[40];u64 mH[40];int mL[40];int uL;u64 uH;vector<int> last;D z,lim;vector<D> bz,b2;D mar;int cnt,fail;D cl[81];
 SA():h(HS){for(auto&e:h)e.st=-1,e.k=0;uH=hs("undefined",&uL);}
 void prep(){D V[NV]={0};for(size_t k=0;k<cx.size();k++){V[V_k]=k;ew[k]=W(V);}for(int l=0;l<35;l++){lH[l]=hs(to_string(l),&lL[l]);V[V_l]=l?l:NAN;mH[l]=hs(jsnum(mk(V),mk.boo,0),&mL[l]);}lH[0]=uH;lL[0]=uL;V[V_y]=1;lt0=log(cx[T0i](V));}
 struct NC{D Y,A;int len;const u64*H;int nl;int lk[12];int n;int kk[12];u64 a[12],pj[12],jh[12];float i0[12],i1[12],il[12];};
 struct JC{D j;u64 h;int q;};vector<JC> jc=vector<JC>(4096,JC{-1e99,0,0});
 void sj(NC&c,int i,D j,bool boo){D st=trunc(c.Y-j);int len=c.len;int a=st!=st?0:st<0?max(0,(int)max(-99.,len+st)):min((D)len,st);c.a[i]=c.H[len]-c.H[a]*PW[len-a];if(boo||j!=j){int q;c.jh[i]=hs(jsnum(j,boo,0),&q);c.pj[i]=PW[q];return;}u64 z;memcpy(&z,&j,8);JC&e=jc[(z*0x9E3779B97F4A7C15ull)>>52];if(e.j!=j){e.j=j;e.h=hs(jsnum(j,0,0),&e.q);}c.jh[i]=e.h;c.pj[i]=PW[e.q];}
 void dec(NC&N,u64 sH,int sL,int b,int l){if(N.nl){D V[NV];V[V_l]=l?l:NAN;V[V_y]=N.Y;V[V_A]=N.A;for(int q=0;q<N.nl;q++){int i=N.lk[q];const Ex&e=cx[N.kk[i]];sj(N,i,e(V),e.boo);}}D x=lt0;Ent*cp[12];u64 ps=PW[sL];for(int i=0;i<N.n;i++){u64 k=((N.a[i]*ps+sH)*N.pj[i])+N.jh[i];k*=0x9FB21C651E98DF25ull;k^=k>>29;uint32_t q=(k*0xD6E8FEB86659FD93ull)>>46;Ent*e;for(;;q=(q+1)&(HS-1)){e=&h[q];if(e->st!=stamp){e->st=stamp;e->k=k;e->p=N.i0[i];e->q=N.i1[i];e->lr=N.il[i];break;}if(e->k==k)break;}cp[i]=e;x+=ew[N.kk[i]]*e->lr;}
  D T=1+exp(x);z+=b?log(T):log(T)-x;UV[V_b]=b;UV[V_t]=T;UV[V_y]=N.Y;UV[V_A]=N.A;D v=U(UV);if(!(cnt++&2047)){b2.push_back(z);if(z>lim||((size_t)(cnt>>11)<bz.size()&&z>bz[cnt>>11]+mar)){fail=1;}}
  for(int i=0;i<N.n;i++){Ent&e=*cp[i];(b?e.q:e.p)+=v;e.lr=lrat(e.p,e.q);}}
 void F(int nd,D Y,D A,const u64*H,int len){auto&N=T.v[nd];NC c;c.n=c.nl=0;c.Y=Y;c.A=A;c.H=H;c.len=len;D V[NV];V[V_y]=Y;V[V_A]=A;V[V_b]=0;V[V_s]=V[V_l]=NAN;for(size_t k=0;k<cx.size();k++){D j=cx[k](V);if(guard&&j>Y)continue;V[V_j]=j;V[V_k]=k;int i=c.n++;c.kk[i]=k;if((cx[k].mask>>V_l)&1)c.lk[c.nl++]=i;else sj(c,i,j,cx[k].boo);c.i0[i]=i0(V);c.i1[i]=i1(V);c.il[i]=log(c.i0[i]/c.i1[i]);}
  int last=0;for(int q=34;q>0;q--)if(N.ch[al[q]]>=0){last=q;break;}
  for(int l=0;;l++){int b=l?N.ch[al[l]]>=0:N.w;dec(c,lH[l],lL[l],b,l);if(fail)return;if(b){if(l){u64 H2[16];memcpy(H2,H,8*(len+1));H2[len+1]=H[len]*B+T.cc[al[l]]+1;V[V_l]=l;V[V_y]=Y;V[V_A]=A;F(N.ch[al[l]],Y!=Y?1:Y+1,cls(V),H2,len+1);if(fail)return;}dec(c,mH[l],mL[l],l<last,l);if(fail||l>=last)return;}}}
 D run(D li){stamp++;z=0;cnt=0;fail=0;lim=li*log(142.);b2.clear();u64 H[16]={0};F(0,NAN,NAN,H,0);return fail?1e9:z/log(142.);}
};
int main(int c,char**v){map<string,string> O;for(int i=1;i<c;i++){string s=v[i];auto e=s.find('=');O[s.substr(0,e)]=s.substr(e+1);}auto g=[&](string k,string d){return O.count(k)?O[k]:d;};static SA S;S.T.load();ifstream f("al2");string a0;getline(f,a0);S.al=S.T.parse(g("al",a0));S.cs=split(g("cx","~l/9-A,~y,3,t=2,1,-y"),',');
 auto sc=[&]{S.cx.clear();for(size_t i=0;i<S.cs.size();i++){string x=S.cs[i];if(x.substr(0,2)=="t="){x=x.substr(2);S.T0i=i;}S.cx.push_back(Ex(x));}};S.T0i=stoi(g("ti","4"));sc();S.i0=Ex(g("i0","2"));S.i1=Ex(g("i1","2"));S.W=Ex(g("W","1"));S.cls=Ex(g("cls","3*A%9^l<7"));S.mk=Ex(g("mk","~l|15"));S.guard=g("g","0")=="1";S.U=Ex(g("U","b||1.8/t"));S.mar=stod(g("mar","30"))*log(142.);S.prep();
 mt19937 r(stoi(g("seed","1")));auto U=[&]{return r()/4294967296.;};D cur=S.run(1e8),best=cur;S.bz=S.b2;auto ba=S.al;auto bc=S.cs;printf("start %.3f\n",cur);fflush(stdout);D secs=stod(g("secs","0")),T0=stod(g("T",".5")),pc=stod(g("pc","0"));if(secs<=0)return 0;auto t0=chrono::steady_clock::now();long n=0;
 for(;;n++){D el=chrono::duration<D>(chrono::steady_clock::now()-t0).count()/secs;if(el>1)break;D T=T0*pow(.04,el);auto oa=S.al;auto oc=S.cs;bool ct=U()<pc;
  if(ct){int a=r()%S.cs.size(),b=r()%S.cs.size();if(a==b)continue;swap(S.cs[a],S.cs[b]);sc();S.prep();}else{int a=1+r()%34,b=U()<.7?a+(int)(r()%9)-4:1+r()%34;if(b<1||b>34||a==b)continue;if(U()<.5)swap(S.al[a],S.al[b]);else{int t=S.al[a];S.al.erase(S.al.begin()+a);S.al.insert(S.al.begin()+b,t);}}
  D l=cur-T*log(U()+1e-300);D x=S.run(l);if(x<l){cur=x;S.bz=S.b2;if(x<best-1e-6){best=x;ba=S.al;bc=S.cs;}}else{S.al=oa;if(ct){S.cs=oc;sc();S.prep();}}}
 printf("%.3f\t%s\t",best,S.T.str(ba).c_str());for(auto&x:bc)printf("%s,",x.c_str());printf("\tn=%ld\n",n);}
