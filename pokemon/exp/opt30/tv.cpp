// h6 seed secs spread minchars alphabet : heads of 6/8 chars "(X,y/*" "(X,y,A/*" for the equal-weight template; prints rem = data left after the head + code
#include "gk.h"
typedef long long ll;
static const string NM="abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ$_";
static const double TS[]={1500,2e3,2500,3e3,3500,4e3,4500,5e3,5500,6e3,6500,7e3,7500,8e3,8500,9e3,9500,1e4,15e3,2e4,3e4};
struct Hd{double g=0;string s;double T;int MU,hi,rr;ll X;};
int main(int c,char**v){loadtrie();GM m;double secs=atof(v[2]),spread=atof(v[3]);int minc=atoi(v[4]);m.set(v[5]);mt19937 r(atoi(v[1]));auto t0=clock();auto el=[&]{return double(clock()-t0)/CLOCKS_PER_SEC;};const double LG=log(142.);
 // code offset relative to the 331 B template
 static const double CU[]={2,1.8,1.6,1.9},CI[]={2.6,2.4,2.5,2.7,2.8,2.3,2.2,2.9};static const double CO[]={0,2,2,2};const int NC=64;static unordered_set<unsigned long long> seen;static long dist=0;
 int cfg=0;double off=0;auto SET=[&](int u){cfg=u;m.cu=CU[u%4];m.c00=CI[u/4%8];bool f2=u>>7&1;m.ry=f2?0:1;m.r1=f2?1:0;m.t0=1+(u>>8&1);m.ms=4-(u>>5&1);m.o4=u>>6&1;m.gd=!(u>>9&1);int R=u>>10&1?3:6;m.nx=[R](double A,double l){return (double)(((int)(A!=A?0:R*A)%9)^(int)(l<7));};off=CO[u%4]+(u>>6&1)*2-(u>>9&1)*5;};
 vector<GM::D3> tr;vector<double> cb;double T;int MU;Hd best;string got;
 function<void(int,double,int)> rec=[&](int i,double X,int rr){for(;;){if(i>=(int)tr.size()-1)return;if(rr<tr[i].n&&!(X>T)){int k=got.size();int ch=-1; // choose char
     auto push=[&](char q){got.push_back(q);rec(i,X*MU+q,rr+1);got.pop_back();};
     if(k>=4&&got[k-1]=='*'){if(k>=minc){double g=(cb[i]+log(max(X,1.)))/LG; if(g>best.g)best={g,got,T,MU,i,rr,(ll)X};}return;}
     if(k==0){push('(');return;}
     if(got[k-1]=='/'){push('*');return;}
     if(got[k-1]=='('||got[k-1]==','){for(char q:NM)if(got.find(q)==string::npos)push(q);return;}
     if(k<8)push(',');if(k+2>=minc)push('/');return;}
   double t=tr[i].t;bool b=fmod(X,t)<1;if(b!=(bool)tr[i].b)return;X=b?(double)((int)(-X/t)^-1):(double)(int)(X-X/t);if(X<0)return;i++;rr=0;}};
 auto head=[&](bool all,Hd*fix)->Hd{tr.clear();m.tr=&tr;m.nl=all?60:520;m.lim=1e18;m.run();m.tr=nullptr;m.nl=1<<30;cb.assign(tr.size()+1,0);for(size_t i=0;i<tr.size();i++){double p=1/tr[i].t;cb[i+1]=cb[i]-log(tr[i].b?p:1-p);}
   best=Hd();if(all){unsigned long long hh=0;for(int i=0;i<34&&i<(int)tr.size();i++){unsigned long long w;memcpy(&w,&tr[i].t,8);hh=(hh^w)*0x9E3779B97F4A7C15ull+tr[i].b;hh^=hh>>31;}if(!seen.insert(hh).second)return best;dist++;for(double q:TS)for(int u:{141,142,143,144,145,146,147,148}){T=q;MU=u;got="";rec(0,0,0);}}else{T=fix->T;MU=fix->MU;got="";rec(0,0,0);}return best;};
 // forward beam: excess bytes (relative to the entropy) of the best continuation of the head over the next decisions
 unordered_map<unsigned long long,double> fc;struct FS{int x,h,c;};
 auto fwd=[&](const Hd&h)->double{int e=min((int)tr.size()-1,h.hi+450);unsigned long long hh=h.X*1000003+(long)h.T*7+h.MU;for(int i=h.hi;i<e;i++){unsigned long long w;memcpy(&w,&tr[i].t,8);hh=(hh^w)*0x9E3779B97F4A7C15ull+tr[i].b;hh^=hh>>31;}auto it=fc.find(hh);if(it!=fc.end())return it->second;
  struct RS{int x,s,h,e;};vector<vector<RS>> bk(e-h.hi+1);const int M=h.MU,T_=h.T;double ex=99;long alive=0;
  // run from decision i (slot s) with value x; pending hp: stop at the next free read
  auto run=[&](int i,int s,int x,int hp,int ex_){for(;;){if(i>=e){ex=min(ex,(double)ex_);return;}int n=tr[i].n;while(s<n&&x<=T_){int d=hp/M;if(!d){bk[i-h.hi].push_back({x,s,0,ex_});alive++;return;}x=x*M-d;hp=-d;s++;}
     double t=tr[i].t;bool q=fmod((double)x,t)<1;if(q!=(bool)tr[i].b)return;x=q?((int)(-x/t)^-1):(int)(x-x/t);i++;s=0;}};
  run(h.hi,h.rr,h.X,0,0);
  for(int i=h.hi;i<e;i++)while(!bk[i-h.hi].empty()){vector<RS> A;A.swap(bk[i-h.hi]);alive-=A.size();sort(A.begin(),A.end(),[](const RS&a,const RS&b){return a.e!=b.e?a.e<b.e:a.x<b.x;});A.erase(unique(A.begin(),A.end(),[](const RS&a,const RS&b){return a.x==b.x&&a.s==b.s;}),A.end());size_t K=40;if(A.size()>K){size_t z=0;while(z<A.size()&&A[z].e==A[0].e)z++;if(z>K){for(size_t k=0;k<K;k++)A[k]=A[k*z/K];}A.resize(K);}
   for(auto&q:A){const long av=alive+A.size();int QL=av>60?128:av>5?2048:65536;for(int c=1;c<QL;c++){if(c==13||(c>=0xd800&&c<0xe000))continue;int w=c<M?(c<128?0:1):c<2048?0:c<M*M?1:0;run(i,q.s+1,q.x*M+c,c,q.e+w);}}}
  fc[hh]=ex;
  if(fc.size()>200000)fc.clear();return fc[hh]=ex;};
 auto mv=[&]{int k=r()%10;int a=1+r()%34,b=1+r()%34;if(k<4){b=a+1+r()%3;if(b>34)b=34;swap(m.al[a],m.al[b]);}else if(k<6){swap(m.al[a],m.al[b]);}else{int x=m.al[a];if(a<b)for(int i=a;i<b;i++)m.al[i]=m.al[i+1];else for(int i=a;i>b;i--)m.al[i]=m.al[i-1];m.al[b]=x;}};
 // cdiv is shared by the first context lambda
 static double CD=6;static const double CDS[]={6,5,7,8,9,4,3,6};
 // ---- stage 2: tail-aware walk. argv: seed secs maxmetric 4 AL linesfile T0
 { vector<string> Ls;{ifstream f(v[6]);string z;while(getline(f,z))if(isdigit((unsigned char)z[0]))Ls.push_back(z);}
  long nt=0,nm=0,tf=0,tt=0,ne=0;double tbest=1e9;struct TS_{int x,p;double g;};
  static vector<GM::D3> ft;vector<double> B;
  auto tail=[&](const Hd&h,string&how)->double{ // returns excess (bytes, negative = tail text decodes for free)
   ft.clear();m.tr=&ft;m.lim=1e18;m.run();m.tr=nullptr;int n=ft.size();const int M=h.MU,D=h.MU;const double T=h.T;B.assign(700,0);auto R=[&](int i){return B[n-i];};for(int k=1;k<700;k++){auto&d=ft[n-k];double p=1/d.t;B[k]=B[k-1]-log(d.b?p:1-p);}
   const string TL="*/,?,?";struct Mt{int i,V,tm;string nm;};vector<Mt> mt;
   for(int i=n-1;i>n-690;i--){double r=R(i);if(r<log(T)+1.3*LG)continue;if(r>5.6*LG)break;double pt=ft[i-1].t;double ex=ft[i-1].b?pt:pt/(pt-1);int lo=max(1,(int)(T/ex)-1);
    const double ti=ft[i].t,iv=1/ti;const bool bi=ft[i].b;const bool t2=i+1<n;const double tj=t2?ft[i+1].t:2,ij=1/tj;const bool bj=t2?ft[i+1].b:false;static vector<double> f1(40000);{const int hi_=(int)T;double*F=f1.data();for(int V=lo;V<=hi_;V++){double X0=(double)V*M+42,q=floor(X0*iv),re=X0-q*ti;double X1=bi?q-1:X0-q-1;double q1=floor(X1*ij),r1=X1-q1*tj;double bad0=(bi?(re<1+1e-6):(re>=1-1e-6))?0.:1.;double bad1=(X1>T)?((bj?(r1<1+1e-6):(r1>=1-1e-6||r1<1e-6))?0.:1.):0.;F[V]=bad0+(t2?bad1:0.);}}
    for(int V=lo;V<=T;V++){if(f1[V]!=0&&(double)V*M+42>T)continue;double X0=(double)V*M+42;if(X0>T){double q=floor(X0*iv),re=X0-q*ti;if(re<-1e-6||re>=ti)re=fmod(X0,ti);if((re<1)!=bi)continue;double X1=bi?q-1:X0-q-1;if(X1>T&&t2){double q1=floor(X1*ij),r1=X1-q1*tj;if(fabs(r1-1)>1e-6&&r1>1e-6&&r1<tj-1e-6&&(r1<1)!=bj)continue;}}
     // forward
     bool done=false;function<void(int,double,int,int,string&)> go;go=[&](int j,double X,int k,int s,string&g){for(;;){if(done)return;if(j>=n){done=true;mt.push_back({i,V,k,g});return;}
       while(s<ft[j].n&&!(X>T)){if(k>=6)return;char ch=TL[k];if(ch=='?'){for(char q:NM)if(g.find(q)==string::npos&&h.s.find(q)==string::npos){g.push_back(q);go(j,X*M+q,k+1,s+1,g);g.pop_back();if(done)return;}return;}X=X*M+ch;k++;s++;}
       double t=ft[j].t;bool b=fmod(X,t)<1;if(b!=(bool)ft[j].b)return;X=b?(double)((int)(-X/t)^-1):(double)(int)(X-X/t);j++;s=0;}};
     // fast reject of the first digit
     if(X0>T){if((fmod(X0,ft[i].t)<1)!=(bool)ft[i].b)continue;}
     string g;go(i,V,0,0,g);}}
   if(mt.empty())return 9;
   // backward beam from the matches
   sort(mt.begin(),mt.end(),[](const Mt&a,const Mt&b){return a.i>b.i;});int top=mt[0].i,bot=max(1,mt.back().i-160);
   vector<TS_> A,Q;double best=99;size_t q=0;auto val=[&](const TS_&s,int i){return s.g+(log(s.x+1.)-0)/LG+(s.p?.95:0);};
   for(int i=top;i>bot;i--){while(q<mt.size()&&mt[q].i==i){A.push_back({mt[q].V,0,0});q++;}
    Q.clear();double t=ft[i-1].t;int b=ft[i-1].b,sl=ft[i-1].n;double ex=i>1?(ft[i-2].b?ft[i-2].t:ft[i-2].t/(ft[i-2].t-1)):1;
    for(auto&s0:A){double y=s0.x;double x;if(b)x=ceil((y+1)*t);else x=y+1+floor(y/(t-1));bool okk=false;for(int d:{0,1,-1}){double z=x+d;if(z<0)continue;bool bb=fmod(z,t)<1;if(bb!=(bool)b)continue;double w=bb?(double)((int)(-z/t)^-1):(double)(int)(z-z/t);if(w==y){x=z;okk=true;break;}}if(!okk||x<=T||x>=T*M+2300)continue;
     auto rec=[&](auto&&self,TS_ s,int nd)->void{double lo=(s.x+2.)*ex*1.0001;if(lo<T)return;Q.push_back(s);if(nd==sl)return;int r=s.x%M;auto em=[&](int vv,int np,int cost){long y2=(long)s.x-vv;if(y2<0)return;y2/=M;if(y2>T)return;self(self,TS_{(int)y2,np,s.g+cost},nd+1);};
       if(!s.p){if(r<128&&r!=13)em(r,0,1);else if(r<D)em(r,0,2);int w=M-r;if(w<=14)em(-w,-w,0);}else{int l=-s.p*D;int cc=l+((r-l)%M+M)%M;if(cc<l+D&&cc<2048&&cc>127)em(cc,0,2);}};
     rec(rec,TS_{(int)x,s0.p,s0.g},0);}
    if(Q.empty()){A.clear();if(q>=mt.size())break;continue;}
    if(Q.size()>400){nth_element(Q.begin(),Q.begin()+400,Q.end(),[&](const TS_&a,const TS_&b){return val(a,0)<val(b,0);});Q.resize(400);}swap(A,Q);
    if(i-1==bot){double bits=R(bot)/LG;for(auto&s:A){best=min(best,val(s,0)-bits);}}}
   if(best<90){how="tm"+to_string(mt.back().tm)+"x"+to_string(mt.size())+(mt.back().nm.empty()?"":":"+mt.back().nm);}return best;};
  // several independent walks over the lines
  int li=atoi(v[1])%max<size_t>(1,Ls.size());double mx=atof(v[3]),per=30;if(getenv("TQ")){for(auto&z0:Ls){vector<string>Q;stringstream ss(z0);string z;while(getline(ss,z,(char)9))Q.push_back(z);Hd h;h.T=stod(Q[3]);h.MU=stoi(Q[4]);SET(stoi(Q[5]));m.CDv=CD=stod(Q[9]);m.set(Q[7]);Hd g=head(false,&h);if(g.g==0){puts("nohead");continue;}m.lim=1e18;double y=m.run()+off-g.g+338;clock_t q=clock();double fx=fwd(g);printf("%s %.3f T%g MU%d X%lld exc %.2f (%.0f ms)\n",g.s.c_str(),y,g.T,g.MU,g.X,fx,(clock()-q)/1e3);}return 0;}while(el()<secs){vector<string>Q;stringstream ss(Ls[li%Ls.size()]);li+=4;string z;while(getline(ss,z,(char)9))Q.push_back(z);Hd h;h.T=stod(Q[3]);h.MU=stoi(Q[4]);SET(stoi(Q[5]));m.CDv=CD=stod(Q[9]);m.set(Q[7]);int bs0[35];memcpy(bs0,m.al,sizeof bs0);double t1=el();double cur=1e9;
   while(el()-t1<per&&el()<secs){int sv[35];memcpy(sv,m.al,sizeof sv);if(cur<1e8){if(r()%4){int a=14+r()%21,b=14+r()%21;if(r()%2)swap(m.al[a],m.al[b]);else{int x=m.al[a];if(a<b)for(int i=a;i<b;i++)m.al[i]=m.al[i+1];else for(int i=a;i>b;i--)m.al[i]=m.al[i-1];m.al[b]=x;}}else mv();}Hd g=head(false,&h);if(g.g==0){memcpy(m.al,sv,sizeof sv);if(cur>1e8)break;continue;}m.lim=(mx-338-off+g.g+1)*LG;double y=m.run()+off-g.g+338;ne++;if(m.bits>m.lim){memcpy(m.al,sv,sizeof sv);if(cur>1e8)break;continue;}{double pre=y;clock_t q0=clock();y+=(m.mp*g.T*g.MU<4?20:0);(void)q0;(void)pre;}if(y>mx||(y>cur&&r()/4294967296.>exp((cur-y)/.25))){memcpy(m.al,sv,sizeof sv);if(cur>1e8)break;continue;}
    cur=y;double id=m.bits/LG;string how;nt++;clock_t q1=clock();double tx=tail(g,how);tt+=clock()-q1;if(tx<8)nm++;if(tx<8&&y+tx<tbest+.6){clock_t q2=clock();tx+=fwd(g);tf+=clock()-q2;}if(tx<8&&y+tx<tbest+.6){tbest=min(tbest,y+tx);printf("%.3f\t%.3f\t%s\t%g\t%d\t%d\t%d\t%s\t%lld\t%g\t%.3f\t%s\n",y+tx,id,g.s.c_str(),g.T,g.MU,cfg,g.hi,m.get().c_str(),g.X,CD,tx,how.c_str());fflush(stdout);}}
  }
  fprintf(stderr,"runs %ld fwd %.1fs tail %.1fs ",ne,tf/1e6,tt/1e6);fprintf(stderr,"tail evals %ld matched %ld\n",nt,nm);return 0;}
 int ba[35];memcpy(ba,m.al,sizeof ba);SET(0);double bx=m.run(),opt=bx;long tries=0,found=0,good=0;
 while(el()<secs){memcpy(m.al,ba,sizeof ba);SET(0);int k=1+r()%2;while(k--)mv();m.lim=1e18;double y=m.run();if(y<bx||(y<opt+4&&r()/4294967296.<exp((bx-y)/2.)))bx=y,memcpy(ba,m.al,sizeof ba);
  for(int q=0;q<1500;q++){memcpy(m.al,ba,sizeof ba);{int k=1+r()%5;while(k--){int a=1+r()%13,b=max(1,min(20,a+(int)(r()%9)-4));if(r()%2)swap(m.al[a],m.al[b]);else{int x=m.al[a];if(a<b)for(int i=a;i<b;i++)m.al[i]=m.al[i+1];else for(int i=a;i>b;i--)m.al[i]=m.al[i-1];m.al[b]=x;}}}{int z=r()%512+(r()%4==0)*512+(r()%4==0)*1024;if(r()%4)z&=~3;if(r()%4)z&=~32;if(r()%3)z&=~128;SET(z);};tries++;Hd h=head(true,nullptr);if(h.g==0)continue;m.lim=1e18;double x=m.run();found++;if(m.mp*h.T*h.MU<4)continue;if(x-h.g>opt+spread-(double)h.s.size())continue;good++;{h=head(false,&h);if(h.g==0)continue;double f=fwd(h);if(f>3)continue;h.g-=f;}
   // anneal rem
   int sv0[35];memcpy(sv0,m.al,sizeof sv0);double L=14,t1=el(),cur=x+off-h.g,bs=cur;Hd bh=h;int bb[35];memcpy(bb,m.al,sizeof bb);
   for(;;){double e=(el()-t1)/L;if(e>1)break;double Tm=.8*pow(.05,e);int sv[35];memcpy(sv,m.al,sizeof sv);mv();Hd g=head(false,&h);if(g.g==0){memcpy(m.al,sv,sizeof sv);continue;}double th=cur-Tm*log((r()+1)/4294967297.);m.lim=(th-off+g.g)*LG;double y=m.run()+off-g.g;if(y<th&&m.bits<=m.lim){double f=fwd(g)+(m.mp*g.T*g.MU<4?20:0);y+=f;g.g-=f;}if(y<th&&m.bits<=m.lim){cur=y;if(y<bs)bs=y,memcpy(bb,m.al,sizeof bb),bh=g;}else memcpy(m.al,sv,sizeof sv);if(e>.3&&bs>opt-4+7||e>.6&&bs>opt-4+4)break;}
   memcpy(m.al,bb,sizeof bb);m.lim=1e18;double id=m.run();printf("%.3f\t%.3f\t%s\t%g\t%d\t%d\t%d\t%s\t%lld\t6\n",bs+338,id,bh.s.c_str(),bh.T,bh.MU,cfg,bh.hi,m.get().c_str(),bh.X);fflush(stdout);}
 }
 fprintf(stderr,"distinct %ld ",dist);fprintf(stderr,"opt %.2f tries %ld found %ld annealed %ld\n",opt,tries,found,good);}
