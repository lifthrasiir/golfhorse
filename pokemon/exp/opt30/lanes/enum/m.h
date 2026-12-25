// general evaluator: JS-expression interpreter + exact cell keys (string poly hash)
#include <bits/stdc++.h>
using namespace std; typedef uint64_t u64; typedef double D;
enum{V_b,V_t,V_k,V_y,V_A,V_l,V_s,V_j,V_p,V_q,V_r,V_u,NV}; // p=c[0] q=c[1] r=c[0]/c[1], u = T of the opposite polarity (t/(t-1))
static const char*VN="btkyAlsjpqru";
static inline int32_t I32(D x){if(!(fabs(x)<2147483648.)){if(!isfinite(x))return 0;return (int32_t)(uint32_t)(int64_t)fmod(trunc(x),4294967296.);}return (int32_t)x;}
struct Ex{struct Op{char o;D v;};vector<Op> c;bool boo=false;unsigned mask=0;string src;
 const char*s;void err(){throw 1;}
 static int prec(const char*s,char&o,int&len){len=1;switch(*s){case'|':if(s[1]=='|')return 0;o='|';return 1;case'^':o='^';return 2;case'&':if(s[1]=='&')return 0;o='&';return 3;case'<':if(s[1]=='<'){len=2;o='L';return 6;}o='<';return 5;case'>':if(s[1]=='>'){len=2;o='R';return 6;}o='>';return 5;case'+':o='+';return 7;case'-':o='-';return 7;case'*':if(s[1]=='*'){len=2;o='P';return 9;}o='*';return 8;case'/':o='/';return 8;case'%':o='%';return 8;}return 0;}
 char un(){if(*s=='-'||*s=='~'||*s=='!'||*s=='+'){char o=*s++;un();if(o!='+')c.push_back({o=='-'?'n':o,0});return o;}
  if(*s=='('){s++;tern();if(*s++!=')')err();}else if(isdigit(*s)||*s=='.'){char*e;string tmp;const char*q=s;while(isdigit(*q)||*q=='.'||(*q=='e'&&isdigit(q[1])))q++;tmp.assign(s,q);if(count(tmp.begin(),tmp.end(),'.')>1||tmp=="."||(tmp.size()>1&&tmp[0]=='0'))err();D v=stod(tmp);s=q;c.push_back({'#',v});}
  else{const char*p=strchr(VN,*s);if(!p||!*s)err();mask|=1u<<(p-VN);c.push_back({'v',(D)(p-VN)});s++;}
  return 0;}
 char bin(int mp){char top=un();if(top&&*s=='*'&&s[1]=='*')err();for(;;){char o;int len;int p=prec(s,o,len);if(!p||p<mp)return top;s+=len;bin(o=='P'?p:p+1);c.push_back({o,0});top=o;}}
 char land(){char t=bin(1);while(*s=='&'&&s[1]=='&'){s+=2;bin(1);c.push_back({'N',0});t='N';}return t;}
 char tern(){char t=land();while(*s=='|'&&s[1]=='|'){s+=2;land();c.push_back({'O',0});t='O';}if(*s=='?'){s++;tern();if(*s++!=':')err();tern();c.push_back({'?',0});t='?';}return t;}
 Ex(){} Ex(const string&z){src=z;if(z.find("--")!=string::npos||z.find("++")!=string::npos)err();s=src.c_str();char t=tern();if(*s)err();if(c.size()>14)err();boo=t=='<'||t=='>'||t=='!';if(boo&&(c.back().o!=t))boo=false;}
 inline D operator()(const D*V)const{D st[16];int n=0;for(auto&x:c)switch(x.o){case'#':st[n++]=x.v;break;case'v':st[n++]=V[(int)x.v];break;case'n':st[n-1]=-st[n-1];break;case'~':st[n-1]=~I32(st[n-1]);break;case'!':st[n-1]=(st[n-1]==0||st[n-1]!=st[n-1]);break;
  case'|':n--;st[n-1]=I32(st[n-1])|I32(st[n]);break;case'^':n--;st[n-1]=I32(st[n-1])^I32(st[n]);break;case'&':n--;st[n-1]=I32(st[n-1])&I32(st[n]);break;
  case'<':n--;st[n-1]=st[n-1]<st[n];break;case'>':n--;st[n-1]=st[n-1]>st[n];break;case'L':n--;st[n-1]=(int32_t)((uint32_t)I32(st[n-1])<<(I32(st[n])&31));break;case'R':n--;st[n-1]=I32(st[n-1])>>(I32(st[n])&31);break;
  case'+':n--;st[n-1]+=st[n];break;case'-':n--;st[n-1]-=st[n];break;case'*':n--;st[n-1]*=st[n];break;case'/':n--;st[n-1]/=st[n];break;case'%':n--;st[n-1]=fmod(st[n-1],st[n]);break;case'P':n--;st[n-1]=pow(st[n-1],st[n]);break;
  case'O':n--;if(!(st[n-1]!=0&&st[n-1]==st[n-1]))st[n-1]=st[n];break;case'N':n--;if(st[n-1]!=0&&st[n-1]==st[n-1])st[n-1]=st[n];break;case'?':n-=2;st[n-1]=(st[n-1]!=0&&st[n-1]==st[n-1])?st[n]:st[n+1];break;}return st[0];}
};
static const u64 B=0x9E3779B97F4A7C15ull|1;static u64 PW[64];
static u64 hs(const string&s,int*len){u64 h=0;for(unsigned char c:s)h=h*B+c+1;*len=s.size();return h;}
static string jsnum(D x,bool boo,bool isv){if(boo)return x?"true":"false";if(x!=x)return isv?"undefined":"NaN";if(x==0)return"0";if(isinf(x))return x>0?"Infinity":"-Infinity";char b[40];if(x==(long long)x){snprintf(b,40,"%lld",(long long)x);return b;}for(int p=1;p<18;p++){snprintf(b,40,"%.*g",p,x);if(strtod(b,0)==x)break;}return b;}
struct Sy{vector<string> al;vector<uint32_t> cc;};
struct Trie{struct N{int ch[35];bool w=false;N(){memset(ch,-1,sizeof ch);}};vector<N> v;vector<uint32_t> cc;vector<string> nm; // symbol ids by first appearance in ref alphabet
 static vector<string> u8(const string&s){vector<string> o;for(size_t i=0;i<s.size();){unsigned char c=s[i];int L=c<0x80?1:(c&0xE0)==0xC0?2:3;o.push_back(s.substr(i,L));i+=L;}return o;}
 void load(){for(int i=0;i<64;i++)PW[i]=i?PW[i-1]*B:1;nm=u8("_oyiaeulrhntdsbkpfgmcwzxvqj- .é♂'2♀");for(auto&s:nm){unsigned char c=s[0];cc.push_back(c<0x80?c:s.size()==2?((c&31)<<6|(s[1]&63)):((c&15)<<12|(s[1]&63)<<6|(s[2]&63)));}
  v.emplace_back();ifstream f("/home/user/w/enum/pokemon.txt");string l;while(getline(f,l)){if(l.empty())continue;int n=0;for(auto&c:u8(l)){int i=find(nm.begin(),nm.end(),c)-nm.begin();if(v[n].ch[i]<0){v[n].ch[i]=v.size();v.emplace_back();}n=v[n].ch[i];}v[n].w=true;}}
 vector<int> parse(const string&a){auto x=u8(a);vector<int> r;for(auto&c:x)r.push_back(find(nm.begin(),nm.end(),c)-nm.begin());return r;}
 string str(const vector<int>&a){string r;for(int i:a)r+=nm[i];return r;}
};
struct Rows{int n=0;vector<D> y,A,l,s;vector<uint8_t> b;vector<int> node;vector<array<u64,16>> ph;vector<int> nl; // path prefix hashes
 vector<int> al;Trie*T;Ex cls,mk;
 void F(int nd,D Y,D A_,int depth){int me=nl.size();nl.push_back(depth);if(me==0)ph.push_back({});array<u64,16> cur=ph[me];auto&N=T->v[nd];int last=-1;for(int q=34;q>0;q--)if(N.ch[al[q]]>=0){last=q;break;}
  for(int L=0;;L++){D l_=L?L:NAN;bool bb=L?N.ch[al[L]]>=0:N.w;push(Y,A_,l_,l_,bb,me);if(bb){D V[NV];V[V_l]=l_;V[V_A]=A_;V[V_y]=Y;if(L){auto c2=cur;c2[depth+1]=cur[depth]*B+T->cc[al[L]]+1;ph.push_back(c2);F(N.ch[al[L]],Y!=Y?1:Y+1,cls(V),depth+1);}push(Y,A_,l_,mk(V),L<last,me);if(L>=last)return;}}}
 void push(D a,D c,D d,D e,bool bb,int m){y.push_back(a);A.push_back(c);l.push_back(d);s.push_back(e);b.push_back(bb);node.push_back(m);}
 void build(Trie&t,const vector<int>&a,const Ex&c,const Ex&m){T=&t;al=a;cls=c;mk=m;y.clear();A.clear();l.clear();s.clear();b.clear();node.clear();ph.clear();nl.clear();F(0,NAN,NAN,0);n=y.size();}
};
struct Ids{ // global cell ids for one Rows
 static const int HS=1<<19;vector<u64> hk;vector<int> hv;int m=0;Ids():hk(HS,0),hv(HS){}void clear(){fill(hk.begin(),hk.end(),0);m=0;}
 int get(u64 k){k=(k*0x9FB21C651E98DF25ull);k^=k>>29;if(!k)k=1;u64 h=(k*0xD6E8FEB86659FD93ull)>>45;for(;;h=(h+1)&(HS-1)){if(hk[h]==k)return hv[h];if(!hk[h]){hk[h]=k;return hv[h]=m++;}}}
 unordered_map<D,pair<u64,int>> js[3];
 void ctx(const Rows&R,const Ex&je,const Ex*guard,const Ex*ks,int kk,vector<int>&o,vector<float>&J){o.resize(R.n);J.resize(R.n);bool isv=je.c.size()==1&&je.c[0].o=='v';auto&jm=js[je.boo?1:isv?2:0];static int sl[80];static u64 sh[80];static bool in=false;if(!in){in=true;for(int i=0;i<80;i++)sh[i]=hs(to_string(i-40),&sl[i]);}
  int ul;u64 uh=hs("undefined",&ul);D V[NV];D pj=1e300;pair<u64,int> pp;
  for(int e=0;e<R.n;e++){V[V_y]=R.y[e];V[V_A]=R.A[e];V[V_l]=R.l[e];V[V_s]=R.s[e];V[V_k]=kk;V[V_b]=e?R.b[e-1]:0;D j=je(V);V[V_j]=j;J[e]=j;if(guard&&(*guard)(V)){o[e]=-1;continue;}
   if(j!=pj||j==0){if(j!=j){static int nlz;pp.first=hs(jsnum(j,false,isv),&nlz);pp.second=nlz;}else if(!je.boo&&!isv&&j==(int)j&&j>-40&&j<40){pp={sh[(int)j+40],sl[(int)j+40]};}else{auto it=jm.find(j);if(it==jm.end()){int q;u64 h=hs(jsnum(j,je.boo,isv),&q);it=jm.emplace(j,make_pair(h,q)).first;}pp=it->second;}pj=j;}
   int nd=R.node[e],len=R.nl[nd];D st=trunc(R.y[e]-j);int a=st!=st?0:st<0?max(0,(int)max(-99.,len+st)):min((D)len,st);auto&H=R.ph[nd];u64 h=H[len]-H[a]*PW[len-a];
   bool sb=R.mk.boo;D s=R.s[e];if(ks){s=(*ks)(V);sb=ks->boo;}if(s!=s)h=h*PW[ul]+uh;else if(s<-30||s>39||s!=(int)s||sb){int q;u64 z=hs(jsnum(s,sb,0),&q);h=h*PW[q]+z;}else{int q=(int)s+40;h=h*PW[sl[q]]+sh[q];}h=h*PW[pp.second]+pp.first;o[e]=get(h);}}
};
struct Cell{float p,q,lr;int st;};static float LT[4096];static struct LI{LI(){for(int i=0;i<4096;i++)LT[i]=log((D)i);}}li_;
static inline float lrat(float p,float q){int a=(int)p,b=(int)q;if(a==p&&b==q&&a>0&&b>0&&a<4096&&b<4096)return LT[a]-LT[b];return logf(p/q);}
struct Spec{vector<string> cx;string i0="2",i1="1",W="^k**.2-.8",U="-~b",cls="3*A%9^l<7",mk="~l>>3",guard="j>y",T0="1",fin="",ks="s",tag;};
static Ex parseE(const string&s){static unordered_map<string,Ex> m;auto it=m.find(s);if(it==m.end()){if(m.size()>50000)m.clear();it=m.emplace(s,Ex(s)).first;}return it->second;}
// evaluates; ids per ctx
struct Eval{vector<Cell> c;int stamp=0;D lo;vector<D> bz,b2;bool rec=false;D mar=10*log(142.);
 D run(const Rows&R,int m,const vector<const int*>&id,const vector<const float*>&J,const Spec&S,D lim){if((int)c.size()<m)c.assign(m+100000,Cell{0,0,0,-1});stamp++;int K=id.size();lim*=log(142.);
  Ex i0=parseE(S.i0),i1=parseE(S.i1),W=parseE(S.W.substr(1)),U=parseE(S.U),T0=parseE(S.T0);bool pw=S.W[0]=='^';D V[NV];for(auto&x:V)x=0;D ew[16];const unsigned kk=1u<<V_k;bool ke=pw&&!(W.mask&~kk);if(ke)for(int k=0;k<K;k++){V[V_k]=k;ew[k]=W(V);}
  bool ci=!(i0.mask|i1.mask);D ip=0,iq=0,il=0;if(ci)ip=i0(V),iq=i1(V),il=log(ip/iq);bool it=((i0.mask|i1.mask)>>V_t)&1;bool uc=U.mask&~((1u<<V_b)|(1u<<V_t)|(1u<<V_u)|(1u<<V_s)|(1u<<V_y)|(1u<<V_A)|(1u<<V_l));bool wt=(W.mask>>V_t)&1;bool wp=W.mask&((1u<<V_p)|(1u<<V_q)|(1u<<V_r));
  bool ub=!(U.mask&~(1u<<V_b));D ubv[2];if(ub)for(int b=0;b<2;b++){V[V_b]=b;ubv[b]=U(V);}bool fin=!S.fin.empty();Ex FE;if(fin)FE=parseE(S.fin);
  D z=0,lt0=log(T0(V));lo=0;D wd=1;
  for(int e=0;e<R.n;e++){V[V_y]=R.y[e];V[V_A]=R.A[e];V[V_l]=R.l[e];V[V_s]=R.s[e];int b=R.b[e];D x=lt0,t=1;if(!pw)t=exp(lt0);Cell*cp[16];
   for(int k=0;k<K;k++){int i=id[k][e];if(i<0){cp[k]=0;continue;}Cell&C=c[i];cp[k]=&C;V[V_k]=k;V[V_j]=J[k][e];if(C.st!=stamp){C.st=stamp;if(ci)C.p=ip,C.q=iq,C.lr=il;else{if(it)V[V_t]=pw?exp(x):t;C.p=i0(V);C.q=i1(V);C.lr=log(C.p/C.q);}}
    if(ke)x+=ew[k]*C.lr;else{if(wp)V[V_p]=C.p,V[V_q]=C.q,V[V_r]=C.p/C.q;if(pw){if(wt)V[V_t]=exp(x);x+=W(V)*C.lr;}else{V[V_t]=t;t=W(V);}}}
   if(!pw)x=log(t);if(fin){V[V_t]=exp(x);x=log(FE(V));}
   if(e<70){D q=wd/(1+exp(x));if(b)wd=q;else lo+=q,wd-=q;}
   D T=1+exp(x);z+=b?log(T):log(T)-x;if(!(z<lim))return z==z?1e9:NAN;if(!(e&2047)){if(e==0)b2.clear();b2.push_back(z);if(!rec&&(size_t)(e>>11)<bz.size()&&z>bz[e>>11]+mar*(.4+e*.6/R.n))return 1e9;}V[V_b]=b;V[V_t]=T;V[V_u]=T/(T-1);D v=ub?ubv[b]:uc?0:U(V);
   for(int k=0;k<K;k++)if(cp[k]){Cell&C=*cp[k];if(uc){V[V_k]=k;V[V_j]=J[k][e];V[V_p]=C.p;V[V_q]=C.q;V[V_r]=C.p/C.q;v=U(V);}(b?C.q:C.p)+=v;C.lr=lrat(C.p,C.q);}
  }if(rec)bz=b2;return z/log(142.);}
};
static vector<string> split(const string&s,char d){vector<string> o;string t;for(char c:s)if(c==d)o.push_back(t),t="";else t+=c;o.push_back(t);return o;}
static Spec spec(const string&line){Spec S;S.cx=split("0,2,~y,A-20,1,-y,3",',');for(auto&f:split(line,'\t')){auto e=f.find(':');if(e==string::npos)continue;string k=f.substr(0,e),v=f.substr(e+1);if(k=="cx")S.cx=split(v,',');else if(k=="i0")S.i0=v;else if(k=="i1")S.i1=v;else if(k=="W")S.W=v;else if(k=="U")S.U=v;else if(k=="cls")S.cls=v;else if(k=="mk")S.mk=v;else if(k=="ks")S.ks=v;else if(k=="g")S.guard=v;else if(k=="T0")S.T0=v;else if(k=="fin")S.fin=v;else if(k=="tag")S.tag=v;}return S;}
