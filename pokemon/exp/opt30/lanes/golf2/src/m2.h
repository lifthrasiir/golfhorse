#include <bits/stdc++.h>
using namespace std;typedef double D;typedef uint64_t L;
struct Tn{int ch[35];bool end;Tn(){memset(ch,-1,sizeof ch);end=0;}};vector<Tn>tr;int NL;
static vector<string> u8(const string&s){vector<string>r;for(size_t i=0;i<s.size();){int n=(s[i]&0x80)==0?1:(s[i]&0xE0)==0xC0?2:3;r.push_back(s.substr(i,n));i+=n;}return r;}
void loadw(const char*al){auto a=u8(al);NL=a.size();map<string,int>m;for(int i=1;i<NL;i++)m[a[i]]=i;tr.assign(1,Tn());ifstream f("/home/user/w/golf2/pokemon.txt");string s;while(getline(f,s)){if(s.empty())continue;int n=0;for(auto&c:u8(s)){if(!m.count(c)){fprintf(stderr,"char %s\n",c.c_str());exit(1);}int k=m[c];if(tr[n].ch[k]<0){tr[n].ch[k]=tr.size();tr.push_back(Tn());}n=tr[n].ch[k];}tr[n].end=1;}}
struct Cell{L k;float a,b;int g;};static Cell HT[1<<17];static int gen_;
static inline L mix(L x){x^=x>>31;x*=0x9E3779B97F4A7C15ull;x^=x>>29;x*=0xBF58476D1CE4E5B9ull;return x^x>>32;}
struct M{D cost=0;int w[20];
 // ctx(y,A,l,i,&j,&from) ; y=-1 for undefined
 template<class C,class R,class I>void go(int n,int y,D A,bool Au,C&ctx,R&rule,I&init){int nk=0,last=0;bool en=tr[n].end;for(int k=1;k<NL;k++)if(tr[n].ch[k]>=0)last=k;
  for(int l=0;l<NL;l++){bool p=l?tr[n].ch[l]>=0:en;bit(l,p,y,A,Au,l,ctx,init);if(!p)continue;if(l){w[y]=l;go(tr[n].ch[l],y+1,rule(A,Au,l),0,ctx,rule,init);}bool more=last>l;bit(~l|15,more,y,A,Au,l,ctx,init);if(!more)return;}}
 template<class C,class I>void bit(int s,bool b,int y,D A,bool Au,int l,C&ctx,I&init){Cell*cs[12];int nc=0;D t=1;for(int i=0;;i++){D j;int from;int r=ctx(y,A,Au,l,i,j,from);if(r<0)break;if(r==0)continue;L k=mix(s+100+((L)(from<0?0:1)<<40));for(int q=max(0,from);q<y&&from>=0;q++)k=mix(k*31+w[q]+1);L jb;D jj=j+0.;memcpy(&jb,&jj,8);if(jj!=jj)jb=12345;k=mix(k^mix(jb+7));
   L h=k&((1<<17)-1);while(HT[h].g==gen_&&HT[h].k!=k)h=(h+1)&((1<<17)-1);Cell&c=HT[h];if(c.g!=gen_){c.g=gen_;c.k=k;init(y,c.a,c.b);}t*=c.a/c.b;cs[nc++]=&c;}
  for(int i=0;i<nc;i++){if(b)cs[i]->b+=1;else cs[i]->a+=2/(t+1);}cost+=b?log(1+t):log(1+1/t);}
};
static inline int I32(D x){return x!=x||isinf(x)?0:(int)(long long)x;}
template<class C,class R,class I>D eval(C ctx,R rule,I init){gen_++;M m;m.go(0,0,0,1,ctx,rule,init);return m.cost/log(142.);}
