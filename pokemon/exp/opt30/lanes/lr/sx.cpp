// SA for the numeric-history variant: A=A/D+l (letter indices), contexts are JS values, key [ctx,s>>H(k),k]
#include "../sim.h"
#include <random>
#include <functional>
typedef vector<string> VS;
struct Hf{string n;int s[16];};static vector<Hf> HF;
static void mkH(){auto add=[&](string n,function<double(int)>f){Hf h;h.n=n;for(int k=0;k<16;k++){double x=trunc(f(k));h.s[k]=((long)x%32+32)%32;}HF.push_back(h);};
 for(int a=1;a<10;a++){string s=to_string(a);if(a>1)add("k/"+s,[=](int k){return k/(double)a;});add("k-"+s,[=](int k){return k-a;});add(s+"-k",[=](int k){return a-k;});add("k*k/"+s,[=](int k){return k*k/(double)a;});add("2**k/"+s,[=](int k){return pow(2,k)/a;});if(a>1)add("k%"+s,[=](int k){return k%a;});for(int b=2;b<10;b++){string t=to_string(b);if(a>1)add("k%"+s+"*"+t,[=](int k){return k%a*b;});add("k*"+t+"%"+s,[=](int k){return k*b%a;});add("k/"+s+"*"+t,[=](int k){return k/(double)a*b;});}}}
// multipliers
struct Mu{const char*n;double m;int c;};
static const Mu MU[]={{"A>>4",1/16.,4},{"A>>3",1/8.,4},{"A>>2",1/4.,4},{"A>>1",.5,4},{"A/6|0",1/6.,5},{"A/7|0",1/7.,5},{"A/9|0",1/9.,5},{"A|0",1,3},{"A*2|0",2,5},{"A*3|0",3,5},{"A*4|0",4,5},{"A*5|0",5,5},{"A*6|0",6,5},{"A*7|0",7,5},{"A*8|0",8,5},{"A*9|0",9,5},{"A*20|0",20,6},{"A*36|0",36,6},{"A*50|0",50,6},{"A*70|0",70,6},{"A*99|0",99,6},{"A*2e2|0",200,7},{"A*3e2|0",300,7},{"A*5e2|0",500,7},{"A*7e2|0",700,7},{"A*1e3|0",1e3,7},{"A*2e3|0",2e3,7},{"A*4e3|0",4e3,7},{"A*7e3|0",7e3,7},{"A*1e4|0",1e4,7},{"A*2e4|0",2e4,7},{"A*5e4|0",5e4,7},{"A*1e5|0",1e5,7},{"A*4e5|0",4e5,7},{"A*2e6|0",2e6,7}};
static const int NM=sizeof(MU)/sizeof(*MU);
static const char*TN[]={"@","0","b","y","b/2+y","l","[l,@]","[l,y]","[l,b]","[y,@]","[b,@]","A%1*N|0","[A>>3,A%1*N|0]","[l,A%1*N|0]","[y,b,@]","[l,y,b]","[l,b,@]","[A|0,A%1*N|0]","u","l+u/9","u/9+y","A%1*36%1*N|0"};static const int TC[]={0,1,1,1,5,1,4,5,5,4,4,0,0,0,6,7,6,0,1,5,5,0};static const int NT_=22;
struct Cx{int t,m;};
static int ccost(Cx c){const Mu&M=MU[c.m];int mc=M.m<1?M.c+1:M.c-3;/* N digits */int a1=M.m>=1?6+(M.m>=1e3||M.m>=200?3:M.m>=10?2:1):7;switch(c.t){case 11:return a1;case 12:return a1+7;case 13:return a1+4;case 17:return a1+6;case 21:return a1+5;}return TC[c.t]+(strchr(TN[c.t],'@')?M.c:0);}
static string cname(Cx c){string s=TN[c.t];auto p=s.find('@');if(p!=string::npos)s.replace(p,1,MU[c.m].n);p=s.find('N');if(p!=string::npos){char b[20];sprintf(b,"%.3g",MU[c.m].m);s.replace(p,1,b);}return s;}
struct St{VI p;vector<Cx>f;int h,ms=3,qf=0,w0=1,us=0;double D=36,base=2;};
static VS SY;static vector<VI> W;
static struct Nd{int c[36];int n;}T[4200];static int NT,LB,NDC;
struct Rec{int K,l,y,b0,b,nd,u;double A;};static vector<Rec> R;static bool useU;
static const double WV[]={1,.9,.8,.7,.6,1.1};static const char*QN[]={"1","2","k+1","9-k","7/-~k","k/3+1","k/2+1","3"};static const int QB[]={0,0,2,2,4,4,4,0};
static double qv(int f,int k){switch(f){case 0:return 1;case 1:return 2;case 2:return k+1;case 3:return 9-k;case 4:return 7./(k+1);case 5:return k/3.+1;case 6:return k/2.+1;case 7:return 3;}return 1;}
static const int MB[]={-3,0,0,0,0};
static void wlk(int t,int y,double A,int u,const St&S){int l=-1,left=T[t].n,nd=NDC++;
  auto rec=[&](int K,int bit){R.push_back({K,l,y,LB,bit,nd,u,A});LB=bit;};
  for(;;){l++;int ch=l<(int)S.p.size()?T[t].c[l]:0;rec(l,ch!=0);if(!ch)continue;if(l)wlk(ch,y+1,A/S.D+l,(3*u%9)^(l<7),S);left--;rec((~l)>>S.ms,left>0);if(!left)break;}}
static void build(const St&S){static int inv[40];for(size_t i=0;i<S.p.size();i++)inv[S.p[i]]=i;NT=1;memset(&T[0],0,sizeof(Nd));for(auto&w:W){int t=0;for(int x:w){int k=inv[x];if(!T[t].c[k]){memset(&T[NT],0,sizeof(Nd));T[t].c[k]=NT++;T[t].n++;}t=T[t].c[k];}T[t].c[0]=1;T[t].n++;}
  R.clear();LB=2;NDC=0;wlk(0,0,0,0,S);}
struct HM{struct E{unsigned long k;array<float,2>v;};vector<E>e;vector<int>used;HM():e(1<<17,E{0,{0,0}}){}array<float,2>*get(unsigned long x,float q,float w){unsigned long h=(x*0x9E3779B97F4A7C15ul)>>47;while(e[h].k){if(e[h].k==x)return &e[h].v;h=(h+1)&((1<<17)-1);}e[h].k=x;e[h].v={w,q};used.push_back(h);return &e[h].v;}void clr(){for(int h:used)e[h].k=0;used.clear();}};
static double Ks[3];static const double B142=log(142);
static double score(const St&S,double ab=1e9){static HM H;H.clr();build(S);int J=S.f.size();double tot=0,lim=ab*B142;float sc=log(S.base),W0=log(WV[S.w0])/sc;float Q0[16];for(int j=0;j<J;j++)Q0[j]=qv(S.qf,j);Ks[0]=Ks[1]=Ks[2]=0;
  long nc[16];double pa[16];int last=-1;
  for(auto&r:R){array<float,2>*p[16];float t=0;if(r.nd!=last){last=r.nd;for(int j=0;j<J;j++){double m=MU[S.f[j].m].m;switch(S.f[j].t){case 11:case 12:case 13:case 17:{double f=fmod(r.A,1)*m;nc[j]=(long)f;if(S.f[j].t==12)nc[j]+=((long)(r.A/8)+1)*10000000;if(S.f[j].t==17)nc[j]+=((long)(r.A)+1)*10000000;}break;case 21:nc[j]=(long)(fmod(fmod(r.A,1)*36,1)*m);break;default:nc[j]=(long)(r.A*m);}}}
   for(int j=0;j<J;j++){long c=0;int y=r.y,b=r.b0,l=r.l;switch(S.f[j].t){case 0:case 11:case 12:case 17:case 21:c=nc[j];break;case 1:c=0;break;case 2:c=b;break;case 3:c=y;break;case 4:c=y*2+(b==2?2:b);break;case 5:c=l;break;case 6:case 13:c=nc[j]*64+l;break;case 7:c=y*64+l;break;case 8:c=b*64+l;break;case 9:c=nc[j]*64+y;break;case 10:c=nc[j]*4+b;break;case 14:c=(nc[j]*64+y)*4+b;break;case 15:c=(l*64+y)*4+b;break;case 16:c=(nc[j]*64+l)*4+b;break;case 18:c=r.u;break;case 19:c=r.u*64+l;break;case 20:c=r.u*64+y;break;}
     int s=r.K>>HF[S.h].s[j];p[j]=H.get((((unsigned long)c<<7)+(s+40)+1)<<4|j,Q0[j],W0);t+=(*p[j])[0];}
   float P=1/(1+expf(-sc*t));double co=-logf(r.b?P:1-P);tot+=co;Ks[r.K<0?2:r.K?1:0]+=co/B142;if(tot>lim||H.used.size()>110000)return 1e9;float g=r.b-P,h=g*g;for(int j=0;j<J;j++){float&q=(*p[j])[1];q+=h;(*p[j])[0]+=g/q;}}
  return tot/B142;}
// cost: comparable to sg.cpp "objective" (TOTAL=355+obj): key -14, rule A/36+l 6 instead, A=0 +2
static int bytes(const St&S){int c=0;bool u=false;for(auto&x:S.f)c+=ccost(x)+1,u|=x.t>=18&&x.t<=20;return c+(u?17:0)+HF[S.h].n.size()+QB[S.qf]+MB[S.ms]+(S.w0?1:0)-2-3 +2 -14 +(S.D==(int)S.D&&S.D<10?5:6)+2;}
static string shw(const St&S){string a,f;for(int x:S.p)a+=SY[x];for(auto x:S.f)f+=(f.size()?"; ":"")+cname(x);char b[200];sprintf(b," D=%g ms=%d qf=%d(%s) w0=%d base=%g",S.D,S.ms,S.qf,QN[S.qf],S.w0,S.base);return "al="+a+" f="+f+" h="+HF[S.h].n+b;}
int main(int c,char**v){mkH();string al=arg(c,v,"al","_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2");SY=cps(al);map<string,int>id;for(size_t i=0;i<SY.size();i++)id[SY[i]]=i;{ifstream f("/home/user/entry2/pokemon/pokemon.txt");string w;while(getline(f,w))if(w.size()){VI x;for(auto&q:cps(w))x.push_back(id.at(q));W.push_back(x);}}
 St S;for(size_t i=0;i<SY.size();i++)S.p.push_back(i);S.D=stod(arg(c,v,"D","36"));
 auto ps=[&](string t)->Cx{for(int a=0;a<NT_;a++)for(int m=0;m<NM;m++)if(cname({a,m})==t)return{a,m};fprintf(stderr,"bad %s\n",t.c_str());exit(1);};
 {stringstream ss(arg(c,v,"f","A|0;A*36|0;A*1e3|0;b/2+y;[l,A>>3];y;b/2+y;A*4|0"));string t;while(getline(ss,t,';')){while(t[0]==' ')t=t.substr(1);S.f.push_back(ps(t));}}
 string hn=arg(c,v,"h","k*k/8");S.h=-1;for(size_t i=0;i<HF.size();i++)if(HF[i].n==hn)S.h=i;if(S.h<0){puts("bad h");return 1;}
 double TL=stod(arg(c,v,"tl","0")),T0=stod(arg(c,v,"T0","1.5")),T1=stod(arg(c,v,"T1",".08"));mt19937 g(stoi(arg(c,v,"seed","1")));int maxJ=stoi(arg(c,v,"mj","10"));bool nu=stoi(arg(c,v,"nu","1"));
 auto t0=chrono::steady_clock::now();auto el=[&]{return chrono::duration<double>(chrono::steady_clock::now()-t0).count();};
 double d=score(S);double cur=d+bytes(S);printf("%.2f + %d = %.2f (E%.1f L%.1f M%.1f) N=%zu %s\n",d,bytes(S),cur,Ks[0],Ks[1],Ks[2],R.size(),shw(S).c_str());fflush(stdout);if(TL==0)return 0;St best=S;double bc=cur;long it=0,lastp=0;auto U=[&]{return g()/4294967296.0;};
 auto rc=[&]()->Cx{int t=U()<.4?0:g()%NT_;if(nu&&t>=18&&t<=20)t=0;return{t,(int)(g()%NM)};};
 for(;;it++){double e=el()/TL;if(e>=1)break;double Tm=T0*pow(T1/T0,e);St Q=S;double r=U();int n=Q.p.size();
  if(r<.50){int m=g()%3;int a=g()%(U()<.85?28:n),b=m==0?a+1:m==1?a+1+g()%4:g()%28;if(b>=n||a==b||a==0||b==0)continue;if(g()&1||m==0)swap(Q.p[a],Q.p[b]);else{int x=Q.p[a];Q.p.erase(Q.p.begin()+a);Q.p.insert(Q.p.begin()+b,x);}}
  else if(r<.62){Q.f[g()%Q.f.size()]=rc();}
  else if(r<.72){auto&x=Q.f[g()%Q.f.size()];int z=x.m+(g()%5)-2;if(z<0||z>=NM)continue;x.m=z;}
  else if(r<.80){int a=g()%Q.f.size(),b=g()%Q.f.size();if(a==b)continue;swap(Q.f[a],Q.f[b]);}
  else if(r<.84){if((int)Q.f.size()>=maxJ)continue;Q.f.insert(Q.f.begin()+g()%(Q.f.size()+1),rc());}
  else if(r<.87){if(Q.f.size()<4)continue;Q.f.erase(Q.f.begin()+g()%Q.f.size());}
  else if(r<.93)Q.h=g()%HF.size();
  else if(r<.95){static const double DD[]={36,35,40,32,30,50,48,99,64,28};Q.D=DD[g()%10];}
  else if(r<.965)Q.w0=g()%6;else if(r<.98)Q.qf=g()%8;else if(r<.99)Q.ms=g()%5;else Q.base=2+g()%2;
  double k=bytes(Q),lim=cur-Tm*log(U()+1e-12);double y=score(Q,lim-k)+k;if(y<lim){S=Q;cur=y;if(cur<bc-1e-6){bc=cur;best=S;}}
  if(el()>lastp+20){lastp=el();printf("%5.0fs it=%ld T=%.2f cur=%.2f best=%.2f (%db) %s\n",el(),it,Tm,cur,bc,bytes(best),shw(best).c_str());fflush(stdout);}}
 d=score(best);printf("FINAL %.2f + %d = %.2f (E%.1f L%.1f M%.1f) %s\n",d,bytes(best),bc,Ks[0],Ks[1],Ks[2],shw(best).c_str());}
