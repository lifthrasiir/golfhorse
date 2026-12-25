// alphabets near the optimum whose first decisions decode from a forced head. args: seed secs LIM(ideal) TH head [alphabet]
#include "m.h"
int main(int c,char**v){loadtrie();M m;mt19937 r(atoi(v[1]));double secs=atof(v[2]),LIM=atof(v[3]),TH=atof(v[4]);string hs=v[5];if(c>6)m.set(v[6]);vector<int> MUS={141,142,143};
 vector<M::D3> tr;unordered_set<u64> seen,pre;auto t0=time(0);long n=0,np=0,hits=0;const double LG=log(142.);int cur[35];memcpy(cur,m.al,sizeof cur);double cb=m.run();
 while(time(0)-t0<secs){memcpy(m.al,cur,sizeof cur);int k=1+r()%3;for(int i=0;i<k;i++){int a=1+r()%34,b=r()%4?a+(int)(r()%7)-3:1+r()%34;if(b<1||b>34||a==b)continue;if(r()%2)swap(m.al[a],m.al[b]);else{int t=m.al[a];if(a<b)memmove(m.al+a,m.al+a+1,(b-a)*4);else memmove(m.al+b+1,m.al+b,(a-b)*4);m.al[b]=t;}}
  u64 h=0;for(int i=0;i<35;i++)h=h*1000003+m.al[i];if(!seen.insert(h).second)continue;n++;tr.clear();m.tr=&tr;m.lim=LIM*LG;double x=m.run();m.tr=nullptr;if(m.bits>m.lim)continue;if(x<cb+.3||r()%20==0)memcpy(cur,m.al,sizeof cur),cb=x;
  u64 ph=0;for(int i=0;i<40;i++){u64 w;memcpy(&w,&tr[i].t,8);ph=(ph^w^tr[i].b)*0x9E3779B97F4A7C15ull;ph^=ph>>29;}if(!pre.insert(ph).second)continue;np++;
  for(int MU:MUS){function<void(int,long long,int,int,string)> rec=[&](int i,long long X,int rr,int k,string got){for(;;){if(i>300)return;if(rr<tr[i].n&&X<=TH){if(k==(int)hs.size()){hits++;printf("%.3f\t%s\t%d\t%d\t%s\t%lld\n",x,got.c_str(),MU,i,m.get().c_str(),X);fflush(stdout);return;}
      if(hs[k]!='?'){X=X*MU+(unsigned char)hs[k];got+=hs[k];k++;rr++;continue;}for(char ch:string("$ABCDEFGHIJKLMNOPQRSTUVWXYZ_abcdefghijklmnopqrstuvwxyz"))if(got.find(ch)==string::npos)rec(i,X*MU+(unsigned char)ch,rr+1,k+1,got+ch);return;}
    if(X>2147483647)return;double t=1+exp(tr[i].t);double q=floor(X/t),e=X-q*t;if((e<1)!=(bool)tr[i].b)return;X=tr[i].b?(long long)q-1:X-(long long)q-1;if(X<0)return;i++;rr=0;}};rec(0,0,0,0,"");}}
 fprintf(stderr,"n %ld prefixes %ld hits %ld cur %.3f\n",n,np,hits,cb);}
