// constrained annealing: alphabets whose first decisions decode from a forced head. args: seed secs TH head target
#include "m.h"
typedef long long ll;
int main(int c,char**v){loadtrie();M m;mt19937 r(atoi(v[1]));double secs=atof(v[2]),TH=atof(v[3]);string hs=v[4];double target=atof(v[5]);const double LG=log(142.);
 vector<M::D3> tr;auto t0=chrono::steady_clock::now();auto el=[&]{return chrono::duration<double>(chrono::steady_clock::now()-t0).count();};
 vector<vector<int>> OR={{0,2,102,100,1,101,3},{0,2,102,1,100,101,3},{0,2,102,100,1,3,101},{0,2,102,1,100,3,101}};int o=0,um=0,MU=142;ll X0;string hd;int hi;
 auto pass=[&]()->bool{tr.clear();m.tr=&tr;m.nl=120;m.run();m.tr=nullptr;m.nl=1<<30;bool ok=false;function<void(int,ll,int,int,string)> rec=[&](int i,ll X,int rr,int k,string got){for(;;){if(ok||i>=(int)tr.size()-1)return;if(rr<tr[i].n&&X<=TH){if(k==(int)hs.size()){ok=true;X0=X;hd=got;hi=i;return;}
      if(hs[k]!='?'){X=X*MU+(unsigned char)hs[k];got+=hs[k];k++;rr++;continue;}for(char ch:string("$ABCDEFGHIJKLMNOPQRSTUVWXYZ_abcdefghijklmnopqrstuvwxyz"))if(got.find(ch)==string::npos)rec(i,X*MU+(unsigned char)ch,rr+1,k+1,got+ch);return;}
    if(X>2147483647)return;double t=1+exp(tr[i].t);double q=floor(X/t),e=X-q*t;if((e<1)!=(bool)tr[i].b)return;X=tr[i].b?(ll)q-1:X-(ll)q-1;if(X<0)return;i++;rr=0;}};rec(0,0,0,0,"");return ok;};
 auto mv=[&]{int a=1+r()%34,b=r()%3?a+(int)(r()%9)-4:1+r()%34;if(b<1||b>34||a==b)return;if(r()%2)swap(m.al[a],m.al[b]);else{int t=m.al[a];if(a<b)memmove(m.al+a,m.al+a+1,(b-a)*4);else memmove(m.al+b+1,m.al+b,(a-b)*4);m.al[b]=t;}};
 auto setm=[&]{m.ctx=OR[o];int U=um;m.nx=[U](int A,bool u,int l){return U?(A%3*3)^(int)(l<7):((3*A)%9)^(int)(l<7);};};
 vector<string> AL={"_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2","_oiaeuylrntdsgbkhfmpcwzvxqjé- .♀'2♂","_oiyaeulrntdsgbkhfmpcwzvxqjé- .♀2♂'","_yoiaeulrngtdsbkhfmpcwzvxqj- .é♂'♀2","_oyiaeulrhntsgbkfdmpcwzvxqjé- .♂2'♀","_yaeioulrngtdsbkhfmpcwzvxqjé .-♂2♀'","_oiayeulrntdsgbkhfmpczwvxqjé- .♂'♀2","_yoieaulrngtdsbkhfpczmwxvqj- é.♂2'♀"};
 long tries=0,found=0;while(el()<secs){m.set(AL[r()%AL.size()]);int k=r()%7;for(int i=0;i<k;i++)mv();o=r()%4;um=r()%2;MU=141+r()%2;setm();tries++;m.lim=1e18;if(!pass())continue;m.lim=1e18;double x=m.run();if(x>target+12)continue;found++;
  // anneal under the constraint
  double t1=el(),L=4,cur=x,best=x;int ba[35];memcpy(ba,m.al,sizeof ba);for(;;){double e=(el()-t1)/L;if(e>1)break;double T=.8*pow(.05,e);int sv[35];memcpy(sv,m.al,sizeof sv);mv();if(!memcmp(sv,m.al,sizeof sv))continue;m.lim=1e18;double th=cur-T*log((r()+1)/4294967297.);if(!pass()){memcpy(m.al,sv,sizeof sv);continue;}m.lim=th*LG;double y=m.run();if(y<th){cur=y;if(y<best)best=y,memcpy(ba,m.al,sizeof ba);}else memcpy(m.al,sv,sizeof sv);if(e>.5&&best>target+3)break;}
  memcpy(m.al,ba,sizeof ba);m.lim=1e18;pass();printf("%.3f\t%s\t%d\t%d\t%d\t%d\t%s\t%lld\n",best,hd.c_str(),MU,o,um,hi,m.get().c_str(),X0);fflush(stdout);}
 fprintf(stderr,"tries %ld found %ld\n",tries,found);}
