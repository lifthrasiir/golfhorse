#include <array>
#include "fast2.h"
int main(int c,char**v){for(int i=1;i<c;i++){string s=v[i];auto e=s.find('=');A[s.substr(0,e)]=s.substr(e+1);}
 static Fast f;vector<string>sy;initf(f,sy);setal(f,sy,g("alpha","_oyiaeulrhntdsbkpfgmcwzxvqj- .é♂'2♀"));
 f.ctx=parse_ctx(g("ctx","0,~,2,u,1,3,-"));f.uo=stoi(g("uo","20"));f.vT=stoi(g("vT","7"));f.ms=stoi(g("ms","3"));f.p0=stoi(g("p0","2"));f.p1=stoi(g("p1","1"));f.i0=stoi(g("i0","1"));f.i1=stoi(g("i1","2"));
 f.um=stoi(g("um","1"));f.pr=stoi(g("pr","5"));f.bias=log(stod(g("bias","1")));int cons=stoi(g("cons","1"));auto run=[&](){double x=f.run();if(cons&&f.lo>.333)x+=1+20*(f.lo-.333);return x;};double D=stod(g("div","8")),C=stod(g("c","-.7"));string form=g("form","kc");
 f.geo=form=="geo";f.ga=D;f.gx=C;f.kb=stod(g("kb","0"));f.kf=stoi(g("kf","0"));auto sw=[&](){f.w.resize(f.ctx.size());for(size_t k=0;k<f.w.size();k++)f.w[k]=form=="pow"?pow(k,D)-C:form=="lin"?k*D+C:form=="rat"?C-D/(k+1):form=="eq"?(f.ctx[k]?D:C):k?k/D:C;};sw();
 double cur=run(),best=cur;if(g("perm","0")=="1"){auto bc=f.ctx;bool im=true;while(im){im=false;for(int a=0;a<(int)bc.size();a++)for(int b=0;b<(int)bc.size();b++)if(a!=b){auto q=bc;int t=q[a];q.erase(q.begin()+a);q.insert(q.begin()+b,t);f.ctx=q;sw();double x=run();if(x<best-1e-6){best=x;bc=q;im=true;}}}f.ctx=bc;sw();cur=best=run();for(int x:bc)printf("%d,",x);}string ba=getal(f,sy);printf("start %.3f lo=%.4f\n",cur,f.lo);if(g("one","0")=="1")return 0;
 mt19937 r(stoi(g("seed","1")));double T0=stod(g("T","0.6")),secs=stod(g("secs","50"));auto t0=chrono::steady_clock::now();long n=0;auto U=[&](){return r()/4294967296.;};
 for(;;n++){double el=chrono::duration<double>(chrono::steady_clock::now()-t0).count()/secs;if(el>1)break;double T=T0*pow(.02,el);int sv[35];memcpy(sv,f.al,sizeof sv);
  int a=1+r()%34,b;if(U()<.7){b=a+(int)(r()%9)-4;}else b=1+r()%34;if(b<1||b>34||a==b)continue;
  if(U()<.5)swap(f.al[a],f.al[b]);else{int t=f.al[a];if(a<b)memmove(f.al+a,f.al+a+1,(b-a)*sizeof(int));else memmove(f.al+b+1,f.al+b,(a-b)*sizeof(int));f.al[b]=t;}
  double x=run();if(x<cur||U()<exp((cur-x)/T)){cur=x;if(x<best-1e-6){best=x;ba=getal(f,sy);}}else memcpy(f.al,sv,sizeof sv);}
 printf("%.3f %s n=%ld %s\n",best,ba.c_str(),n,g("tag","").c_str());}
