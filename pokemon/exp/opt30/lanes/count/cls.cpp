#include "fast3.h"
// class-rule search: a*A%m op term
struct Ru{int a,m,op,tk,c;string s()const{char b[99];string t=tk==0?"l<"+to_string(c):tk==1?"l/"+to_string(c):tk==2?"l%"+to_string(c):"(l+"+to_string(c)+")/9";sprintf(b,"%d*A%%%d%c%s",a,m,op?'|':'^',t.c_str());return b;}};
static bool st(Fast&f,const Ru&r){for(int u=0;u<256;u++)for(int l=0;l<35;l++){int q=r.a*u%r.m,t=r.tk==0?l<r.c:r.tk==1?l/r.c:r.tk==2?l%r.c:0;int v=r.op?q|t:q^t;if(v>120)return false;f.nx[u][l]=v;}return true;}
static double sa(Fast&f,vector<string>&sy,double secs,double T0,mt19937&r,string&ba){double cur=f.run(),best=cur;ba=getal(f,sy);auto t0=chrono::steady_clock::now();auto U=[&](){return r()/4294967296.;};
 for(;;){double el=chrono::duration<double>(chrono::steady_clock::now()-t0).count()/secs;if(el>1)break;double T=T0*pow(.02,el);int sv[35];memcpy(sv,f.al,sizeof sv);int a=1+r()%34,b;if(U()<.7)b=a+(int)(r()%9)-4;else b=1+r()%34;if(b<1||b>34||a==b)continue;
  if(U()<.5)swap(f.al[a],f.al[b]);else{int t=f.al[a];if(a<b)memmove(f.al+a,f.al+a+1,(b-a)*sizeof(int));else memmove(f.al+b+1,f.al+b,(a-b)*sizeof(int));f.al[b]=t;}
  double x=f.run();if(x<cur||U()<exp((cur-x)/T)){cur=x;if(x<best-1e-6){best=x;ba=getal(f,sy);}}else memcpy(f.al,sv,sizeof sv);}return best;}
#ifndef NOMAIN
int main(int c,char**v){for(int i=1;i<c;i++){string s=v[i];auto e=s.find('=');A[s.substr(0,e)]=s.substr(e+1);}static Fast f;vector<string>sy;initf(f,sy);string al0=g("alpha","_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2");
 f.ctx={0,2,102,100,1,101,3};for(int k=0;k<7;k++)f.w.push_back(pow(k,.2)-.8);mt19937 r(1);setal(f,sy,al0);Ru b{3,9,0,0,7};st(f,b);auto t0=clock();printf("base %.3f",f.run());printf(" %.1f ms\n",(clock()-t0)/1e3);
 vector<pair<double,Ru>>R;for(int a=1;a<=9;a++)for(int m=2;m<=32;m++)for(int op=0;op<2;op++)for(int tk=0;tk<3;tk++)for(int cc=(tk==1?4:tk==2?2:5);cc<=(tk==1?12:tk==2?4:9);cc++){Ru q{a,m,op,tk,cc};if(!st(f,q))continue;R.push_back({f.run(),q});}
 sort(R.begin(),R.end(),[](auto&a,auto&b){return a.first<b.first;});printf("%zu rules\n",R.size());set<string>seen;int n=0;double secs=stod(g("secs","8"));set<double>vals;map<int,int>per;
 for(auto&x:R){if(vals.count(x.first))continue;vals.insert(x.first);if(per[x.second.tk]++>=stoi(g("top","25")))continue;st(f,x.second);setal(f,sy,al0);string ba;double y=sa(f,sy,secs,1.5,r,ba);printf("%s %.2f -> %.2f %s\n",x.second.s().c_str(),x.first,y,ba.c_str());fflush(stdout);}}
#endif
