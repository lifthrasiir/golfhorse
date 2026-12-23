#include "m.h"
static Tr t;static int N,NL;static vector<int> ordr;
struct Col{vector<float> x;};static map<pair<int,int>,vector<float>> C;
struct Tk{string s;int len;int j;function<string(const St&)> f;};static vector<Tk> TK;static vector<vector<float>> CX;
static void mk(){for(auto&k:TK){vector<float> x,y(N);col(t,k.f,x);for(int i=0;i<N;i++)y[i]=t.d[ordr[i]].b?x[ordr[i]]:-x[ordr[i]];CX.push_back(y);}}
static float SP[8193];
static double cost(int a,int b,const float**x,const float*w,int n){static thread_local float z[25000];for(int i=a;i<b;i++)z[i]=0;for(int k=0;k<n;k++){float q=w[k];const float*y=x[k];if(q)for(int i=a;i<b;i++)z[i]+=q*y[i];}double c=0;for(int i=a;i<b;i++){float v=(z[i]+16)*256;v=v<0?0:v>8190?8190:v;int u=(int)v;c+=SP[u]+(v-u)*(SP[u+1]-SP[u]);}return c/LB;}
typedef function<double(int,int)> Fn;struct Ex{string s;Fn f;};
int main(int c,char**v){load();for(int i=0;i<=8192;i++)SP[i]=log1p(exp(i/256.-16));int seed=atoi(v[1]);double secs=atof(v[2]);string al=c>3?v[3]:"oeaiusrylhtnpgwcmkbdqvjfzx";t=trace(al);N=t.d.size();for(int i=0;i<N;i++)if(t.d[i].D>=0)ordr.push_back(i);NL=ordr.size();for(int i=0;i<N;i++)if(t.d[i].D<0)ordr.push_back(i);
 auto LL=[&](const vector<int>&l){int s=0;for(int q:l)s+=TK[q].len;return s;};vector<Ex> P,W,M;auto ds=[](int d){string s=".";s+=char('0'+d);return s;};
 auto a=[&](string n,Fn f){P.push_back({n,f});};
 a("",[](int,int){return 0;});bool AA=getenv("AA");
 for(int j=0;j<=(AA?3:5);j++)TK.push_back({to_string(j),2,j,[j](const St&s){return suf(s.s,j);}});
 if(AA)for(int j=4;j<=6;j++)TK.push_back({to_string(j),2,j,[j](const St&s){return suf(s.a,j);}});
 if(AA)TK.push_back({"9",2,9,[](const St&s){return s.a;}});
 if(!AA){for(int j=1;j<=2;j++)TK.push_back({to_string(-j),3,-j,[j](const St&s){return (int)s.s.size()<=j?string(""):s.s.substr(j);}});
 for(int i=1;i<=2;i++)for(int m=2;m<=3;m++)TK.push_back({to_string(i)+"+z%"+to_string(1<<m)+"/9",8,i,[i,m](const St&s){int z=1;for(size_t i=1;i<s.a.size();i++)z=z*2+(s.a[i]-'0');return suf(s.s,i)+"/"+to_string(z%(1<<m));}});for(int h=0;h<3;h++)TK.push_back({h?"-z>>"+to_string(h):"-z",h?5:3,-50,[h](const St&s){int z=8;for(size_t i=1;i<s.a.size();i++)z=z*2+(s.a[i]-'0');return to_string(z>>h);}});}
 mk();
 auto fam=[&](vector<Ex>&W){auto b=[&](string n,Fn f){W.push_back({n,f});};
  for(int d=1;d<=9;d++){b(ds(d)+"-!j",[d](int j,int k){return d*.1-!j;});b(ds(d)+"-!k",[d](int j,int k){return d*.1-!k;});b("k/"+to_string(d)+"-!j",[d](int j,int k){return k/(double)d-!j;});b("j/"+to_string(d)+"-!j",[d](int j,int k){return j/(double)d-!j;});b("k/"+to_string(d),[d](int j,int k){return k/(double)d;});b("j/"+to_string(d),[d](int j,int k){return j/(double)d;});
   for(int e=1;e<=9;e++){b("k/"+to_string(d)+"-"+ds(e),[d,e](int j,int k){return k/(double)d-e*.1;});b("j/"+to_string(d)+"-"+ds(e),[d,e](int j,int k){return j/(double)d-e*.1;});b(ds(e)+"-k/"+to_string(d),[d,e](int j,int k){return e*.1-k/(double)d;});b(ds(e)+"-j/"+to_string(d),[d,e](int j,int k){return e*.1-j/(double)d;});
    b("k**"+ds(d)+"-"+ds(e),[d,e](int j,int k){return pow(k,d*.1)-e*.1;});b("j**"+ds(d)+"-"+ds(e),[d,e](int j,int k){return j<0?50:pow(j,d*.1)-e*.1;});b("j?"+ds(d)+":-"+ds(e),[d,e](int j,int k){return j?d*.1:-e*.1;});b("k?"+ds(d)+":-"+ds(e),[d,e](int j,int k){return k?d*.1:-e*.1;});}
   for(int m=2;m<=5;m++){b("k%"+to_string(m)+"/"+to_string(d)+"-!j",[d,m](int j,int k){return k%m/(double)d-!j;});b("j%"+to_string(m)+"/"+to_string(d)+"-!j",[d,m](int j,int k){return j%m/(double)d-!j;});b("k%"+to_string(m)+"/"+to_string(d),[d,m](int j,int k){return k%m/(double)d;});b("j%"+to_string(m)+"/"+to_string(d),[d,m](int j,int k){return j%m/(double)d;});}
   b(ds(d),[d](int j,int k){return d*.1;});b("k*k/"+to_string(d*10),[d](int j,int k){return k*k/(d*10.);});b("j*j/"+to_string(d*10),[d](int j,int k){return j*j/(d*10.);});b("k**"+ds(d)+"-1",[d](int j,int k){return pow(k,d*.1)-1;});}};
 fam(W);M=W;auto len=[](const string&s){return (int)s.size();};
 mt19937 r(seed);auto t0=chrono::steady_clock::now();auto el=[&]{return chrono::duration<double>(chrono::steady_clock::now()-t0).count();};double gb=1e9;map<string,double> bestP;long ne=0;
 while(el()<secs){int pi=r()%P.size();int n=5+r()%3;vector<int> l(n);for(int&q:l)q=r()%TK.size();if(find(l.begin(),l.end(),1)==l.end())l[r()%n]=1;{auto h=l;sort(h.begin(),h.end());if(unique(h.begin(),h.end())!=h.end())continue;}
  const float*x[16];float w[16];auto set=[&](const vector<int>&l,int pi){for(size_t k=0;k<l.size();k++)x[k]=CX[l[k]].data();};
  auto cl=[&](const vector<int>&l,const Ex&e,int a,int b){for(size_t k=0;k<l.size();k++)w[k]=e.f(TK[l[k]].j,k);ne++;return cost(a,b,x,w,l.size());};
  int wi=0,mi=-1;double cur=1e9;
  auto rew=[&]{set(l,pi);double bl=1e9;int bi=0;vector<double> LC(W.size()),MC(W.size());for(size_t i=0;i<W.size();i++){LC[i]=cl(l,W[i],0,NL);MC[i]=cl(l,W[i],NL,N);}int bm=0;double bmc=1e9;for(size_t i=0;i<W.size();i++){double s=LC[i]+MC[i]+len(W[i].s);if(s<bl)bl=s,wi=i,mi=-1;if(MC[i]+len(W[i].s)+5<bmc)bmc=MC[i]+len(W[i].s)+5,bm=i;}for(size_t i=0;i<W.size();i++)if(LC[i]+len(W[i].s)+bmc<bl)bl=LC[i]+len(W[i].s)+bmc,wi=i,mi=bm;return bl+LL(l)+len(P[pi].s);};
  auto sc=[&](const vector<int>&l,int pi){int mk=0;for(int q:l){if(mk>>q&1)return 1e9;mk|=1<<q;}if(find(l.begin(),l.end(),1)==l.end())return 1e9;set(l,pi);double s=cl(l,W[wi],0,NL)+cl(l,mi<0?W[wi]:M[mi],NL,N);return s+len(W[wi].s)+(mi<0?0:5+len(M[mi].s))+LL(l)+len(P[pi].s);};
  cur=rew();for(int it=0;it<12;it++){double st=cur;for(bool ch=1;ch;){ch=0;for(size_t k=0;k<l.size();k++)for(int j=0;j<(int)TK.size();j++)if(j!=l[k]){auto q=l;q[k]=j;double s=sc(q,pi);if(s<cur-1e-3)cur=s,l=q,ch=1;}
    for(size_t k=0;k<l.size();k++)for(size_t m=k+1;m<l.size();m++)if(l[k]!=l[m]){auto q=l;swap(q[k],q[m]);double s=sc(q,pi);if(s<cur-1e-3)cur=s,l=q,ch=1;}
    if(l.size()<10)for(size_t k=0;k<=l.size();k++)for(int j=0;j<(int)TK.size();j++){auto q=l;q.insert(q.begin()+k,j);if(q.size()>10)break;double s=sc(q,pi);if(s<cur-1e-3)cur=s,l=q,ch=1;}
    if(l.size()>3)for(size_t k=0;k<l.size()&&l.size()>3;k++){auto q=l;q.erase(q.begin()+k);double s=sc(q,pi);if(s<cur-1e-3)cur=s,l=q,ch=1;}
    for(size_t p=0;p<P.size();p++){double s=sc(l,p);if(s<cur-1e-3)cur=s,pi=p,ch=1;}}
   double s=rew();if(s<cur-1e-3)cur=s;if(st-cur<1e-3)break;}
  string key;for(int q:l)key+=TK[q].s+",";key+=W[wi].s;if(!bestP.count(key)||cur<bestP[key]-1e-3){bestP[key]=cur;printf("%.2f %-9s [",cur,key.c_str());for(size_t k=0;k<l.size();k++)printf("%s%s",k?",":"",TK[l[k]].s.c_str());printf("] L:%s M:%s\n",W[wi].s.c_str(),mi<0?"=":M[mi].s.c_str());fflush(stdout);}}
 fprintf(stderr,"evals %ld\n",ne);}
