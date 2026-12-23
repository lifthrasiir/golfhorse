#include "fx.h"
// lot A alpha secs seed margin : lottery, code sizes 354 (old reader) / 352 (new reader)
typedef unsigned char u8;static const double PRR=envd("PR",3);static double Aw,MD;
struct Ev{double E;char b;double I;};
static void exact(const string&al,vector<Ev>&ev,double&ideal){ // exact doubles, string keys via hashing of semantic ids
 static unordered_map<string,int> id;static vector<array<double,2>> c;id.clear();c.clear();int ord[27];for(int i=0;i<26;i++)ord[i+1]=al[i]-'a';ev.clear();double bits=0;
 struct Q{int nd;string s;int z;};vector<Q> q;q.push_back({0,"",4});double wl[2]={Aw-0.,Aw-1.};
 auto dec=[&](const Q&n,int D,bool b){double V=1;int h[5];string ds=to_string(D);for(int k=0;k<5;k++){int j=k<3?3-k:k==3?0:-n.z;string key=(k<3?suf(n.s,j):k==3?n.s:string());key+=to_string(j)+ds;auto r=id.emplace(key,(int)c.size());if(r.second)c.push_back({(double)n.z,n.z/PRR});h[k]=r.first->second;V*=pow(c[h[k]][0]/c[h[k]][1],D<0?k/MD:wl[j==0]);}for(int k=0;k<5;k++)c[h[k]][b]+=n.z;ev.push_back({V+1,(char)b,1/(V+1)});bits+=log(b?V+1:(V+1)/V);};
 for(size_t i=0;i<q.size();i++){Q n=q[i];int last=0;for(int l=26;l>0;l--)if(T[n.nd].ch[ord[l]]>=0){last=l;break;}for(int l=0;;l++){if(l==27){dec(n,27,0);break;}bool b=l?T[n.nd].ch[ord[l]]>=0:T[n.nd].w;dec(n,l,b);if(!b)continue;if(l)q.push_back({T[n.nd].ch[ord[l]],n.s+char('a'+ord[l]),n.z*2|(l>5)});dec(n,~l>>3,l<last);if(l>=last)break;}}ideal=bits/LB;}
static int pack(const vector<u8>&d,int n,bool nw,int mx){static int f[4000];const int o=nw?0:1,s=nw?14:15;f[0]=0;for(int k=1;k<=n;k++){int b=1<<20;if(d[k-1]>=14)b=f[k-1]+1;if(k>1&&(!nw||d[k-1])){int v=(d[k-1]+o)*142+d[k-2]+o-s;int c=f[k-2]+(v<2048?2:3);if(c<b)b=c;}
  if(k>2&&(!nw||d[k-1])){int v=((d[k-1]+o)*142+d[k-2]+o)*142+d[k-3]+o-s;if(v<65536&&(v<0xd800||v>0xdfff))b=min(b,f[k-3]+3);}
  if(k>5&&d[k-1]<4&&d[k-4]<4&&(!nw||d[k-1]&&d[k-4])){int l=((d[k-1]+o)*142+d[k-2]+o)*142+d[k-3]+o-s,h=((d[k-4]+o)*142+d[k-5]+o)*142+d[k-6]+o-s;if(h>=0xd800&&h<0xdc00&&l>=0xdc00&&l<0xe000)b=min(b,f[k-6]+4);}
  f[k]=b;if(b>mx+60)if(k>1&&f[k-1]>mx+60)return 1<<20;}
 for(int k=0;k+1<n;k++)if(d[k]==56&&d[k+1]==61)return 1<<20;if(d[n-1]==56)return 1<<20;return f[n];}
int main(int c,char**v){load();Aw=atof(v[1]);string cur=v[2];double secs=atof(v[3]);mt19937 r(atoi(v[4]));double margin=atof(v[5]);MD=envd("MD",6);
 FX f;f.pr=PRR;f.z0=4;f.init({"$3","$2","$1","$0","z"});for(int k=0;k<5;k++)f.wl.push_back(k==3?Aw-1:Aw),f.wm.push_back(k/MD);double e=f.run(cur),b0=e;vector<int> TH;if(getenv("T99"))for(int k=60;k<100;k++)TH.push_back(k);else for(int m:{1000,10000,100000,1000000})for(int k=1;k<10;k++)if(m>1000||k>5)TH.push_back(m*k);
 if(getenv("LOSS")){vector<Ev> ev;double id;exact(cur,ev,id);for(int th:{50,99,142,300,999,3000,7000,90000,900000})for(int rm:{0,1,2,3,5,7,12}){double R=4,b=0;long r=4;bool ok=1;int D=0;for(auto&q:ev){for(int z=0;z<5&&r<th;z++)r*=142,D++;double g=r/q.E;long y=rm<10?(long)g|rm:(long)g^(rm-9);if(y<1||y>=r){ok=0;break;}if(q.b)r=y;else r-=y;}printf("th %d rm %d %s len %.3f ideal %.3f\n",th,rm,ok?"":"FAIL",D+log(4)/LB-log((double)r)/LB,id);}return 0;}
 const char*tails[2]={"*/[3,2,","*/[2,3,"};auto t0=chrono::steady_clock::now();set<string> seen;int best=1<<30;long nm=0,ne=0;vector<Ev> ev;vector<u8> dg,d2;map<int,int> hist[2];
 while(chrono::duration<double>(chrono::steady_clock::now()-t0).count()<secs){string s=cur;if(nm){int n=1+r()%2;for(int q=0;q<n;q++){int a=r()%26,d=r()%4?a+(int)(r()%5)-2:r()%26;if(d<0||d>25||a==d)continue;if(r()%2)swap(s[a],s[d]);else{char ch=s[a];s.erase(a,1);s.insert(d,1,ch);}}}if(!seen.insert(s).second)continue;double x=f.run(s);if(x>b0+margin)continue;if(x<b0)b0=x;if(x<e+.2||r()%6==0)cur=s,e=x;nm++;
  double id;exact(s,ev,id);if(nm==1)printf("exact ideal %.3f fx %.3f\n",id,x);
  for(int th:TH)for(int rm=0;rm<(TH[0]<100?4:19);rm++){dg.clear();long R=4;bool ok=true;auto add=[&](long a){int k=dg.size()-1;while(a>0){if(k<0){ok=false;return;}long q=dg[k]+a;dg[k]=q%142;a=q/142;k--;}};
   for(auto&q:ev){for(int z=0;z<5&&R<th;z++)R*=142,dg.push_back(0);double g=R*q.I;int y=(int)g;double fr=g-y;if(fr<1e-8*(g+1)||fr>1-1e-8*(g+1)){ok=false;break;}y=rm<10?y|rm:y^(rm-9);if(q.b){if(y<1||y>R){ok=false;break;}}else if(y>=R){ok=false;break;}if(q.b)R=y;else{add(y);if(!ok)break;R-=y;}}
   if(!ok)continue;ne++;int D=dg.size();
   for(int tv=0;tv<1;tv++)for(int tl=6;tl>=0;tl--){__int128 M=1,low=0,t=0;for(int k=0;k<tl;k++)M*=142,low=low*142+dg[D-tl+k],t=t*142+(u8)tails[tv][k]+14;long ca=(long)(((t-low)%M+M)%M);if(ca>=R)continue;d2=dg;long a=ca;int k=D-1;while(a>0&&k>=0){long q=d2[k]+a;d2[k]=q%142;a=q/142;k--;}
     for(int nw=0;nw<1;nw++){int p=pack(d2,D-tl,nw,1600);if(p>1<<19)continue;int tot=p+(nw?352:354-(th<100));hist[nw][tot]++;if(tot<best){best=tot;printf("HIT %d nw=%d th=%d rm=%d tl=%d D=%d id=%.3f %s\n",tot,nw,th,rm,tl,D,id,s.c_str());fflush(stdout);}}}}}
 printf("models %ld enc %ld best ideal %.3f\n",nm,ne,b0);for(int w=0;w<2;w++){for(auto&q:hist[w])if(q.first<best+8)printf(" %d:%d",q.first,q.second);puts("");}}
