// joint SA over alphabet, j list, shift formula, class rule. Exact JS semantics for keys [X.slice(y-j),s>>H(k),j]
#include "../sim.h"
#include <random>
#include <functional>
typedef vector<string> VS;
struct CtxD{const char*n;int c;};
static const CtxD CX[]={{"0",1},{"1",1},{"2",1},{"3",1},{"4",1},{"-y",2},{"~y",2},{"A-20",4},{"A/9-y",5},{"b/2-y",5},{"b/2+~y",6},{"2-A/9",5},{"1-A/9",5},{"2-b/2",5},{"1-b/2",5},{"A/9+~l",6},{"b/2+~l",6},{"b-9",3},{"b/2-A-9",7},{"~l",2},{"~l/99-y",7},{"3-A/9",5},{"0-A/9",5},{"A/9+~l-y*99",11},{"b/2+A/9-y",9},{"A/9",3},{"b/2",3},{"b",1},{"b+1",3},{"2-b",3},{"3-b",3},{"A/4",3},{"A/3",3},{"A/2",3},{"-A",2},{"y/2",3},{"y/3",3},{"y",1},{"b/2-A",5},{"~l/40-A",7},{"b-y*2",5},{"b/2-y-A*9",9},{"~l-y/9",6},{"b/2+~l-A*40",11},{"-b",2},{"A/9-y*b",7},{"y/2-1",5},{"A/99+~l",7},{"A/99-y",6},{"b/2-A-y*99",10},{"A/99",4},{"2-A/99",6}};
static const int NC=sizeof(CX)/sizeof(*CX);
struct Hf{string n;int s[16];};static vector<Hf> HF;
static void mkH(){auto add=[&](string n,function<double(int)>f){Hf h;h.n=n;for(int k=0;k<16;k++){double x=trunc(f(k));h.s[k]=((long)x%32+32)%32;}HF.push_back(h);};
 for(int a=1;a<10;a++){string s=to_string(a);if(a>1)add("k/"+s,[=](int k){return k/(double)a;});add("k-"+s,[=](int k){return k-a;});add(s+"-k",[=](int k){return a-k;});add("k*k/"+s,[=](int k){return k*k/(double)a;});add("2**k/"+s,[=](int k){return pow(2,k)/a;});if(a>1)add("k%"+s,[=](int k){return k%a;});if(a>1)add("k*"+s,[=](int k){return k*a;});add(s+"/k",[=](int k){return k?a/(double)k:0;});for(int b=2;b<10;b++){string t=to_string(b);if(a>1)add("k%"+s+"*"+t,[=](int k){return k%a*b;});add("k*"+t+"%"+s,[=](int k){return k*b%a;});add("k/"+s+"*"+t,[=](int k){return k/(double)a*b;});}}}
struct St{VI p;/*alphabet: position->symbol id*/vector<int>f;int h;int uf,V,kt=1,ms=3,qf=0,w0=0;double q0,m0,base;};
static VS SY;static vector<VI> W;
static struct Nd{int c[36];int n;}T[4200];static int NT;
struct Rec{int K,l,L,A,b0,b;int o[12];int nd;};static vector<Rec> R;
static int ust(int uf,int u,int l,int V){int c=l<V;switch(uf){case 0:return (3*u%9)^c;case 1:return (2*u&6)|c;case 2:return 2*u&4|(l>>3);case 3:return (3*u%9)^(l>>3);case 4:return (2*u&14)|c;case 5:return (4*u&12)|(l>>3);case 6:return (3*u%8)^c;case 7:return (3*u%7)^c;case 8:return (2*u&2)|c;case 9:return l>>2;case 10:return l>>3;case 11:return c;case 12:return l;case 13:return (8*u&56)|(l>>2);case 14:return (3*u)^c;case 15:return (u/9)^l;case 16:return (u/9)^(l>>2);case 17:return l>>1;case 18:return (u/3)^(l>>1);case 19:return l/3;case 20:return (2*u)|c;}return 0;}
static const char*UN[]={"3*A%9^l<V","2*A&6|l<V","2*A&4|l>>3","3*A%9^l>>3","2*A&14|l<V","4*A&12|l>>3","3*A%8^l<V","3*A%7^l<V","2*A&2|l<V","l>>2","l>>3","l<V","l","8*A&56|l>>2","3*A^l<V","A/9^l","A/9^l>>2","l>>1","A/3^l>>1","l/3|0","2*A|l<V"};static const int UB[]={9,9,10,10,10,11,9,9,9,4,4,3,1,11,7,5,8,4,8,5,7};
static const double WV[]={1,.9,.8,.7,.6,1.1};static const char*QN[]={"1","2","k+1","9-k","7/-~k","k/3+1","k/2+1","3"};static const int QB[]={0,0,2,2,4,4,4,0};
static double qv(int f,int k){switch(f){case 0:return 1;case 1:return 2;case 2:return k+1;case 3:return 9-k;case 4:return 7./(k+1);case 5:return k/3.+1;case 6:return k/2.+1;case 7:return 3;}return 1;}
static const int MB[]={-3,0,0,0,0};
static int LB,NDC;static void wlk(int t,VI&s,int A,const St&S){int l=-1,left=T[t].n,y=s.size(),nd=NDC++;
  int o[12];for(int j=0;j<12;j++){int st=max(0,y-j);long h=0;for(int q=st;q<y;q++)h=h*37+s[q]+1;o[j]=h%2000003+1;}
  auto rec=[&](int K,int bit){R.push_back({K,l,y,A,LB,bit,{0,o[1],o[2],o[3],o[4],o[5],o[6],o[7],o[8],o[9],o[10],o[11]},nd});LB=bit;};
  for(;;){l++;int ch=l<(int)S.p.size()?T[t].c[l]:0;rec(l,ch!=0);if(!ch)continue;if(l){s.push_back(l);wlk(ch,s,ust(S.uf,A==1e9?0:A,l,S.V),S);s.pop_back();}left--;rec((~l)>>S.ms,left>0);if(!left)break;}}
static void build(const St&S){static int inv[40];for(size_t i=0;i<S.p.size();i++)inv[S.p[i]]=i;NT=1;memset(&T[0],0,sizeof(Nd));for(auto&w:W){int t=0;for(int x:w){int k=inv[x];if(!T[t].c[k]){memset(&T[NT],0,sizeof(Nd));T[t].c[k]=NT++;T[t].n++;}t=T[t].c[k];}T[t].c[0]=1;T[t].n++;}
  R.clear();LB=2;NDC=0;VI s;wlk(0,s,1000000000,S);}
struct HM{struct E{unsigned long k;array<float,2>v;};vector<E>e;vector<int>used;HM():e(1<<17,E{0,{0,0}}){}array<float,2>*get(unsigned long x,float q,float w){unsigned long h=(x*0x9E3779B97F4A7C15ul)>>47;while(e[h].k){if(e[h].k==x)return &e[h].v;h=(h+1)&((1<<17)-1);}e[h].k=x;e[h].v={w,q};used.push_back(h);return &e[h].v;}void clr(){for(int h:used)e[h].k=0;used.clear();}};
static double Ks[3];static const double B142=log(142);
static double score(const St&S,double ab=1e9){static HM H;H.clr();build(S);int J=S.f.size();static long CC[4000][16][2];memset(CC,0,sizeof(CC[0])*NDC);bool ld[16];for(int j=0;j<J;j++)ld[j]=strstr(CX[S.f[j]].n,"~l");double tot=0,lim=ab*B142;float sc=log(S.base);float Q0[16];float W0=log(WV[S.w0])/sc;for(int j=0;j<J;j++)Q0[j]=qv(S.qf,j);Ks[0]=Ks[1]=Ks[2]=0;
  for(auto&r:R){array<float,2>*p[16];float t=S.m0;int l1=r.l+1,y=r.L,b=r.b0;
   double L1=l1>1?l1:1,A=y?r.A:NAN,Y=y?y:NAN;double bb=(S.m0==0)==(b==1);
   double rty=y;auto jv=[&](int f)->double{double y=Y,b=bb;switch(f){case 0:return 0;case 1:return 1;case 2:return 2;case 3:return 3;case 4:return 4;case 5:return -y;case 6:return (-(rty+1));case 7:return A-20;case 8:return A/9.-y;case 9:return b/2.-y;case 10:return b/2.+(-(rty+1));case 11:return 2-A/9.;case 12:return 1-A/9.;case 13:return 2-b/2.;case 14:return 1-b/2.;case 15:return A/9.+(-L1);case 16:return b/2.+(-L1);case 17:return b-9;case 18:return b/2.-A-9;case 19:return (-L1);case 20:return (-L1)/99-y;case 21:return 3-A/9.;case 22:return 0-A/9.;case 23:return A/9.+(-L1)-y*99;case 24:return b/2.+A/9.-y;case 25:return A/9.;case 26:return b/2.;case 27:return b;case 28:return b+1;case 29:return 2-b;case 30:return 3-b;case 31:return A/4.;case 32:return A/3.;case 33:return A/2.;case 34:return -A;case 35:return Y/2.;case 36:return Y/3.;case 37:return Y;case 38:return b/2.-A;case 39:return -L1/40.-A;case 40:return b-Y*2;case 41:return b/2.-Y-A*9;case 42:return -L1-Y/9.;case 43:return b/2.-L1-A*40;case 44:return -b;case 45:return A/9.-Y*b;case 46:return Y/2.-1;case 47:return A/99.-L1;case 48:return A/99.-Y;case 49:return b/2.-A-Y*99;case 50:return A/99.;case 51:return 2-A/99.;}return 0;};
   for(int j=0;j<J;j++){int f=S.f[j];long c;long*cc=&CC[r.nd][j][bb>0];if(ld[j]||!*cc){double v=jv(f);if(v!=v)c=1;else c=lround(v*3960)+(1L<<22);
     if(y&&v==v&&v>0){double st=trunc(y-v);if(st<y){int q=st<0?y+(int)st:(int)st;if(q<0)q=0;c+=(1L<<24)*r.o[min(11,y-q)];}}
     if(S.kt)c+=(long)(j+1)<<50;*cc=c;}else c=*cc;
     int s=r.K>>HF[S.h].s[j];p[j]=H.get(((unsigned long)c<<7)+(s+40)+1,Q0[j],W0);t+=(*p[j])[0];}
   float P=1/(1+expf(-sc*t));double co=-logf(r.b?P:1-P);tot+=co;Ks[r.K<0?2:r.K?1:0]+=co/B142;if(tot>lim||H.used.size()>110000)return 1e9;float g=r.b-P,h=g*g;for(int j=0;j<J;j++){float&q=(*p[j])[1];q+=h;(*p[j])[0]+=g/q;}}
  return tot/B142;}
static double T3(const St&S){return -log(3)/log(S.base);}static double T2(const St&S){return -log(2)/log(S.base);}
static int bytes(const St&S){int c=0;for(int x:S.f)c+=CX[x].c+1;return c+HF[S.h].n.size()+UB[S.uf]+2*S.kt+QB[S.qf]+MB[S.ms]+(S.m0==0||fabs(S.m0-T3(S))<1e-6||fabs(S.m0-T2(S))<1e-6?-3:0)+(S.w0?1:0)-2;}
static string shw(const St&S){string a,f;for(int x:S.p)a+=SY[x];for(int x:S.f)f+=(f.size()?",":"")+string(CX[x].n);char b[200];sprintf(b," kt=%d V=%d uf=%d(%s) ms=%d qf=%d(%s)w0=%d m0=%.3g(t=%.3g) base=%.3g",S.kt,S.V,S.uf,UN[S.uf],S.ms,S.qf,QN[S.qf],S.w0,S.m0,pow(S.base,S.m0),S.base);return "al="+a+" f="+f+" h="+HF[S.h].n+b;}
int main(int c,char**v){mkH();string al=arg(c,v,"al","_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2");SY=cps(al);map<string,int>id;for(size_t i=0;i<SY.size();i++)id[SY[i]]=i;{ifstream f("/home/user/entry2/pokemon/pokemon.txt");string w;while(getline(f,w))if(w.size()){VI x;for(auto&q:cps(w))x.push_back(id.at(q));W.push_back(x);}}
 St S;for(size_t i=0;i<SY.size();i++)S.p.push_back(i);S.uf=stoi(arg(c,v,"uf","0"));S.V=stoi(arg(c,v,"V","7"));S.kt=stoi(arg(c,v,"kt","1"));S.w0=stoi(arg(c,v,"w0","0"));S.ms=stoi(arg(c,v,"ms","3"));S.qf=stoi(arg(c,v,"qf","0"));S.m0=stod(arg(c,v,"m0","-1"));S.base=stod(arg(c,v,"base","2"));
 {stringstream ss(arg(c,v,"f","1,2,3,b/2-y,A/9+~l,-y,b/2-y"));string t;while(getline(ss,t,',')){int k=-1;for(int i=0;i<NC;i++)if(t==CX[i].n)k=i;if(k<0){puts("bad ctx");return 1;}S.f.push_back(k);}}
 string hn=arg(c,v,"h","k*k/8");S.h=-1;for(size_t i=0;i<HF.size();i++)if(HF[i].n==hn)S.h=i;if(S.h<0){puts("bad h");return 1;}
 double TL=stod(arg(c,v,"tl","0")),T0=stod(arg(c,v,"T0","1.5")),T1=stod(arg(c,v,"T1",".08"));mt19937 g(stoi(arg(c,v,"seed","1")));int fm=stoi(arg(c,v,"fm","1"));int maxJ=stoi(arg(c,v,"mj","9"));
 auto t0=chrono::steady_clock::now();auto el=[&]{return chrono::duration<double>(chrono::steady_clock::now()-t0).count();};
 double d=score(S);double cur=d+bytes(S);printf("%.2f + %d = %.2f (E%.1f L%.1f M%.1f) N=%zu %s\n",d,bytes(S),cur,Ks[0],Ks[1],Ks[2],R.size(),shw(S).c_str());if(TL==0)return 0;St best=S;double bc=cur;long it=0,lastp=0;auto U=[&]{return g()/4294967296.0;};
 for(;;it++){double e=el()/TL;if(e>=1)break;double Tm=T0*pow(T1/T0,e);St Q=S;double r=U();int n=Q.p.size();
  if(r<.62||!fm&&r<.9){int m=g()%3;int a=g()%(U()<.85?28:n),b=m==0?a+1:m==1?a+1+g()%4:g()%28;if(b>=n||a==b||a==0||b==0)continue;if(g()&1||m==0)swap(Q.p[a],Q.p[b]);else{int x=Q.p[a];Q.p.erase(Q.p.begin()+a);Q.p.insert(Q.p.begin()+b,x);}}
  else if(r<.75&&fm){int k=g()%Q.f.size();Q.f[k]=g()%NC;}
  else if(r<.81&&fm){int a=g()%Q.f.size(),b=g()%Q.f.size();if(a==b)continue;swap(Q.f[a],Q.f[b]);}
  else if(r<.83&&fm){if((int)Q.f.size()>=maxJ)continue;Q.f.insert(Q.f.begin()+g()%(Q.f.size()+1),g()%NC);}
  else if(r<.85&&fm){if(Q.f.size()<4)continue;Q.f.erase(Q.f.begin()+g()%Q.f.size());}
  else if(r<.90&&fm){Q.h=g()%HF.size();}
  else if(r<.92){Q.V=5+g()%5;}
  else if(r<.925){Q.kt^=1;}
  else if(r<.94){Q.uf=g()%21;}
  else if(r<.96){if(g()%3==0)Q.w0=g()%6;else{int z=g()%3;Q.m0=z==0?0:z==1?T3(Q):T2(Q);}}
  else {static const double M[]={2,2,2,3,1.5};if(g()&1)Q.qf=g()%8;else if(g()&1)Q.ms=g()%5;else {double o=Q.base;Q.base=M[g()%5];Q.m0*=log(o)/log(Q.base);if(Q.m0){Q.m0=(g()&1)?T3(Q):T2(Q);}}}
  double k=bytes(Q),lim=cur-Tm*log(U()+1e-12);double y=score(Q,lim-k)+k;if(y<lim){S=Q;cur=y;if(cur<bc-1e-6){bc=cur;best=S;}}
  if(el()>lastp+20){lastp=el();printf("%5.0fs it=%ld T=%.2f cur=%.2f best=%.2f (%db) %s\n",el(),it,Tm,cur,bc,bytes(best),shw(best).c_str());fflush(stdout);}
 }
 d=score(best);printf("FINAL %.2f + %d = %.2f (E%.1f L%.1f M%.1f) %s\n",d,bytes(best),bc,Ks[0],Ks[1],Ks[2],shw(best).c_str());}
