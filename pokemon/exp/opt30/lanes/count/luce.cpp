#include "../sim.h"
struct S{int L,u,p,k;VI s;};vector<S> Q;int nc;vector<int>ctx;vector<int>id;int ncell;int sg=3;
void build(vector<Dec>&D){ // reconstruct symbol decisions: from the L hits and final stops
 for(auto&d:D){if(d.K>=0&&d.b)Q.push_back({d.L,d.u,d.prev,d.K,d.s});else if(d.K<0&&!d.b)Q.push_back({d.L,d.u,d.l,35,d.s});}
 unordered_map<string,int>F;nc=ctx.size();id.assign(Q.size()*36*nc,-1);
 for(size_t i=0;i<Q.size();i++){auto&d=Q[i];int y=d.L;for(int k=d.p+1;k<36;k++)for(int c=0;c<nc;c++){if(k==35&&d.p<0)continue;int j=ctx[c];if(j<100&&j>y)continue;string s=to_string(k<35?k:35+((d.p>>sg)))+"|"+to_string(j==101?-1001-y:j==100?-1000-y:j);
   if(j<100)for(int q=1;q<=j;q++)s+=","+to_string(d.s[y-q]);if(j==102)s+=","+to_string(d.u);if(j==105)s+=","+to_string(d.p);id[(i*36+k)*nc+c]=F.emplace(s,F.size()).first->second;}}
 ncell=F.size();}
int mode=0;
double run(const vector<double>&P,double*br=0){static vector<double>C;double a=P[nc],b=P[nc+1],g=P[nc+2],e=P[nc+3];
 // C: hits, E: exposures(skips)
 static vector<double>X;C.assign(ncell,a);X.assign(ncell,b);double tot=0;double B[3]={0,0,0};
 for(size_t i=0;i<Q.size();i++){auto&d=Q[i];double t[36],z=0;for(int k=d.p+1;k<36;k++){if(k==35&&d.p<0){t[k]=0;continue;}double l=0;int*q=&id[(i*36+k)*nc];for(int c=0;c<nc;c++)if(q[c]>=0)l+=P[c]*log(mode==0?C[q[c]]:C[q[c]]/X[q[c]]);if(k==35)l+=log(e);z+=t[k]=exp(l);}
  double co=-log2(t[d.k]/z);tot+=co;B[d.k==35?1:d.k?2:0]+=co;
  for(int k=d.p+1;k<=d.k;k++){int*q=&id[(i*36+k)*nc];for(int c=0;c<nc;c++)if(q[c]>=0){if(k==d.k)C[q[c]]+=mode==2?1-t[k]/z*g:1;else if(mode==1)X[q[c]]+=g;}}
  if(mode==1)for(int c=0;c<nc;c++){int q=id[(i*36+d.k)*nc+c];if(q>=0)X[q]+=1;}
  if(mode==2)for(int k=d.p+1;k<36;k++)if(k!=d.k){int*q=&id[(i*36+k)*nc];for(int c=0;c<nc;c++)if(q[c]>=0)X[q[c]]+=0;}
 }
 double l=log2(142);if(br)for(int k=0;k<3;k++)br[k]=B[k]/l;return tot/l;}
int main(int c,char**v){auto D=load(arg(c,v,"al","_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2"));{stringstream s(arg(c,v,"ctx","0,2,101,102,1,100,3"));string x;while(getline(s,x,','))ctx.push_back(stoi(x));}sg=stoi(arg(c,v,"sg","3"));mode=stoi(arg(c,v,"mode","0"));
 build(D);printf("%zu syms\n",Q.size());vector<double>P(nc,.35);{stringstream s(arg(c,v,"P",".3,2,.5,1"));string x;while(getline(s,x,','))P.push_back(stod(x));}
 double best=run(P);for(double step=.3;step>.02;){bool im=false;for(size_t k=0;k<P.size();k++)for(int s=-1;s<2;s+=2){auto R=P;if(k<(size_t)nc)R[k]+=s*step*.5;else R[k]*=exp(s*step);double x=run(R);if(x<best-1e-3){best=x;P=R;im=true;}}if(!im)step/=2;}
 double b[3];best=run(P,b);printf("%.2f end=%.1f stop=%.1f let=%.1f",best,b[0],b[1],b[2]);for(double x:P)printf(" %.3f",x);puts("");}
