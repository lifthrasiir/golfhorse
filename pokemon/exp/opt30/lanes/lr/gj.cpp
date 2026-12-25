#include "js.h"
int main(int c,char**v){Cfg C;C.al=arg(c,v,"al","_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2");C.uf=stoi(arg(c,v,"uf","0"));bool gd=stoi(arg(c,v,"g","1"));double lam=stod(arg(c,v,"lam","1")),TL=stod(arg(c,v,"tl","50"));GM=stoi(arg(c,v,"gm","0"));
 auto f=pn(arg(c,v,"f","0:0 2:0 1:0 -y:0 A-20:0 3:0"));Data D;build(C,D);ctxs(D,gd);auto T0=chrono::steady_clock::now();auto el=[&]{return chrono::duration<double>(chrono::steady_clock::now()-T0).count();};
 int n=CX.size()*SH.size();vector<vector<int>>FV(n);auto ix=[&](F1 x){int h=find(SH.begin(),SH.end(),x.h)-SH.begin();return x.c*(int)SH.size()+h;};for(int i=0;i<n;i++)mkf(D,{i/(int)SH.size(),SH[i%SH.size()]},FV[i]);
 Par P;P.sc=log(stod(arg(c,v,"base","2")));auto pv=[&](const vector<F1>&f){vector<const vector<int>*>p;for(auto&x:f)p.push_back(&FV[ix(x)]);return p;};
 auto cost=[&](const vector<F1>&f){double s=0;for(auto&x:f)s+=CX[x.c].c+1;return s*lam;};
 auto tune=[&](const vector<F1>&f,Par&P,double cur){auto p=pv(f);double s1=1.3,s2=.4,s3=.1;while(s1>1.03||s2>.05){bool ok=false;for(double m:{s1,1/s1}){Par x=P;x.q0*=m;double y=sco(D,p,x,cur);if(y<cur-1e-3){cur=y;P=x;ok=true;break;}}if(!ok)s1=sqrt(s1);ok=false;for(double m:{s2,-s2}){Par x=P;x.m0+=m;double y=sco(D,p,x,cur);if(y<cur-1e-3){cur=y;P=x;ok=true;break;}}if(!ok)s2/=2;}return cur;};
 double cur=tune(f,P,sco(D,pv(f),P));auto show=[&]{sco(D,pv(f),P);printf("%.2f (E%.0f L%.0f M%.0f) +%.0f q0=%.3g m0=%.3g n=%zu %s (%.0fs)\n",cur,Ks[0],Ks[1],Ks[2],cost(f)/lam,P.q0,P.m0,f.size(),nm(f).c_str(),el());fflush(stdout);};show();
 while(el()<TL){double bb=cur+cost(f)-.1;vector<pair<double,vector<F1>>>R;
  for(int i=0;i<n;i++){F1 x{i/(int)SH.size(),SH[i%SH.size()]};bool dup=false;for(auto&y:f)dup|=y.c==x.c&&y.h==x.h;if(dup)continue;for(int j=0;j<=(int)f.size();j++){auto g=f;if(j<(int)f.size())g[j]=x;else g.push_back(x);double k=cost(g),y=sco(D,pv(g),P,bb+1.5-k)+k;if(y<bb+1.5)R.push_back({y,g});bb=min(bb,y);}}
  for(int j=0;j<(int)f.size();j++){auto g=f;g.erase(g.begin()+j);double k=cost(g),y=sco(D,pv(g),P,bb+1.5-k)+k;if(y<bb+1.5)R.push_back({y,g});}
  sort(R.begin(),R.end(),[](auto&a,auto&b){return a.first<b.first;});bool ch=false;double b0=cur+cost(f)-.1;Par bp;vector<F1>bf;double bc=0;for(size_t i=0;i<R.size()&&i<4;i++){Par q=P;double y=tune(R[i].second,q,sco(D,pv(R[i].second),q));if(y+cost(R[i].second)<b0){b0=y+cost(R[i].second);bp=q;bf=R[i].second;bc=y;ch=true;}}
  if(!ch)break;f=bf;P=bp;cur=bc;show();}
}
