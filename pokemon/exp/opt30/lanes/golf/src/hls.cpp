// constrained annealing: alphabets whose first decisions decode from a forced head. args: seed secs TH head target
#include "lrm.h"
typedef long long ll;
static unordered_set<u64> PS;int main(int c,char**v){loadtrie();LM m;mt19937 r(atoi(v[1]));double secs=atof(v[2]),TH=atof(v[3]);string hs=v[4];double target=atof(v[5]);const double LG=log(142.);
 vector<LM::D3> tr;auto t0=chrono::steady_clock::now();auto el=[&]{return chrono::duration<double>(chrono::steady_clock::now()-t0).count();};
 const vector<int> C0=m.ctx,H0=m.sh;int o=0,um=0,MU=142;ll X0;string hd;int hi;
 auto pass=[&]()->bool{tr.clear();m.tr=&tr;m.nl=120;m.run();m.tr=nullptr;m.nl=1<<30;{u64 ph=0;for(int i=0;i<30;i++){u64 w;memcpy(&w,&tr[i].t,8);ph=(ph^w)*0x9E3779B97F4A7C15ull+tr[i].b;}PS.insert(ph);}bool ok=false;function<void(int,ll,int,int,string)> rec=[&](int i,ll X,int rr,int k,string got){for(;;){if(ok||i>=(int)tr.size()-1)return;if(rr<tr[i].n&&X<=TH){if(k==(int)hs.size()){ok=true;X0=X;hd=got;hi=i;return;}
      if(hs[k]!='?'){X=X*MU+(unsigned char)hs[k];got+=hs[k];k++;rr++;continue;}for(char ch:string("$ABCDEFGHIJKLMNOPQRSTUVWXYZ_abcdefghijklmnopqrstuvwxyz"))if(got.find(ch)==string::npos)rec(i,X*MU+(unsigned char)ch,rr+1,k+1,got+ch);return;}
    if(X>2147483647)return;double t=tr[i].t;double q=floor(X/t),e=X-q*t;if((e<1)!=(bool)tr[i].b)return;X=tr[i].b?(ll)q-1:X-(ll)q-1;if(X<0)return;i++;rr=0;}};rec(0,0,0,0,"");return ok;};
 auto mv=[&]{int a=1+r()%34,b=r()%3?a+(int)(r()%9)-4:1+r()%34;if(b<1||b>34||a==b)return;if(r()%2)swap(m.al[a],m.al[b]);else{int t=m.al[a];if(a<b)memmove(m.al+a,m.al+a+1,(b-a)*4);else memmove(m.al+b+1,m.al+b,(a-b)*4);m.al[b]=t;}};
 auto setm=[&]{};string A0=v[6];double spread=atof(v[7]);
 vector<string> AL={A0};
 struct Cfg{vector<int> cx,sh;int v;};vector<Cfg> CF={{{1,2,3,10,11,12,13},{0,0,0,1,2,4,6},0},{{13,3,1,2,12,10,11},{31,0,0,0,0,1,2},1},{{3,2,1,12,10,11,13},{0,0,0,1,1,2,4},2},{{2,1,3,10,11,12,13},{0,0,0,1,2,3,4},3}};{CF[1].sh={31,0,0,0,1,1,2};}
 long tries=0,found=0,bases=0;m.set(A0);double bx=m.run();int ba0[35];memcpy(ba0,m.al,sizeof ba0);unordered_set<u64> seen;while(el()<secs){
  // one step of the wide walk
  memcpy(m.al,ba0,sizeof ba0);m.ctx=CF[0].cx;m.sh=CF[0].sh;{int k=1+r()%2;for(int i=0;i<k;i++)mv();m.lim=1e18;double y=m.run();if(y<bx||(y<target+spread*.6&&r()/4294967296.<exp((bx-y)/1.5)))bx=y,memcpy(ba0,m.al,sizeof ba0);bases++;}
 for(int q=0;q<150;q++){memcpy(m.al,ba0,sizeof ba0);int k=r()%4;for(int i=0;i<k;i++)mv();um=r()%4;m.ctx=CF[um].cx;m.sh=CF[um].sh;MU=141+r()%2;{u64 h=um*2+MU;for(int i=0;i<35;i++)h=h*1000003+m.al[i];if(!seen.insert(h).second)continue;}tries++;m.lim=1e18;if(!pass())continue;m.lim=1e18;double x=m.run();if(x>target+spread)continue;found++;
  // anneal under the constraint
  double t1=el(),L=8,cur=x,best=x;int ba[35];memcpy(ba,m.al,sizeof ba);for(;;){double e=(el()-t1)/L;if(e>1)break;double T=.8*pow(.05,e);int sv[35];memcpy(sv,m.al,sizeof sv);mv();if(!memcmp(sv,m.al,sizeof sv))continue;m.lim=1e18;double th=cur-T*log((r()+1)/4294967297.);if(!pass()){memcpy(m.al,sv,sizeof sv);continue;}m.lim=th*LG;double y=m.run();if(y<th){cur=y;if(y<best)best=y,memcpy(ba,m.al,sizeof ba);}else memcpy(m.al,sv,sizeof sv);if(e>.5&&best>target+3)break;}
  memcpy(m.al,ba,sizeof ba);m.lim=1e18;pass();printf("%.3f\t%s\t%d\t%d\t%d\t%d\t%s\t%lld\n",best,hd.c_str(),MU,o,um,hi,m.get().c_str(),X0);fflush(stdout);}}
 fprintf(stderr,"distinct %zu tr30 ",PS.size());fprintf(stderr,"tries %ld found %ld\n",tries,found);}
