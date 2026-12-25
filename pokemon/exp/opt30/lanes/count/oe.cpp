#define NOMAIN
#include "on.cpp"
// observed/expected cells. P: a0,a1,i0,i1,g
int form=0;
struct OE:On{double go(const vector<string>&C,const vector<double>&P){int nc=C.size();vector<const int*>q;for(auto&n:C)q.push_back(ctx(n).data());static vector<vector<array<double,2>>>S;S.resize(nc);for(auto&s:S)s.assign(N,{P[0],P[1]});double tot=0;double i0=P[2],i1=P[3],g=P[4],h=P[5];
  for(int i=0;i<N;i++){double l=0;bool b=D[i].b;double w[32];for(int k=0;k<nc;k++){int x=q[k][i];if(x<0)continue;auto&c=S[k][x];l+=log(c[1]/c[0])*(g*pow(k+1,h)+(P.size()>6?P[6+k]:0));}
   tot+=log2(1+exp(b?-l:l));double p=1/(1+exp(-l));for(int k=0;k<nc;k++){int x=q[k][i];if(x<0)continue;auto&c=S[k][x];
     if(form==0){c[1]+=b*i1;c[0]+=p*i0;}else if(form==1){if(b)c[1]+=i1*(1-p);else c[0]+=i0*p;}else if(form==2){if(b)c[1]+=i1;else c[0]+=i0*p;}else if(form==3){if(b)c[1]+=i1*(1-p);else c[0]+=i0;}
     else if(form==4){if(b)c[1]+=i1*(1-p)/p*c[1];else c[0]+=i0*p/(1-p)*c[0];}}}
  return tot/log2(142);}
 double op(const vector<string>&C,vector<double>&P,double s0,double s1,bool h=false){double best=go(C,P);if(!(best<1e9))best=1e9;for(double st=s0;st>s1;){bool im=false;for(size_t k=0;k<P.size();k++)for(int s=-1;s<2;s+=2){auto Q=P;if(k==1)continue;if(k>=5){if(k==5&&!h)continue;Q[k]+=s*st*.5;}else Q[k]*=exp(s*st);double x=go(C,Q);if(x<best-1e-3){best=x;P=Q;im=true;}}if(!im)st/=2;}return best;}};
int main(int c,char**v){OE o;o.D=load(arg(c,v,"al","_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2"));o.N=o.D.size();auto C=sp(arg(c,v,"ctx","2,Y,A,1,y,3"));form=stoi(arg(c,v,"form","0"));vector<double>P;for(auto&x:sp(arg(c,v,"P","1.2,1,.5,.5,1,0")))P.push_back(stod(x));bool h=arg(c,v,"h","0")=="1";
 if(arg(c,v,"fw","0")=="1")P.resize(6+C.size(),0);
 if(arg(c,v,"ev","0")=="1"){printf("%.2f\n",o.go(C,P));return 0;} double b=o.op(C,P,.4,.03,h);auto pr=[&](){printf("f%d %.2f",form,b);for(auto&x:C)printf(" %s",x.c_str());for(double x:P)printf(" %.3f",x);puts("");fflush(stdout);};pr();
 if(arg(c,v,"gr","0")=="1"){auto all=sp("0,1,2,3,4,5,y,Y,A,p,f,s2,s3,13,A1,Ay,1y,p1,pA,py,yy,y3,A2,b,1#,2#,3#,A#,y#");for(;;){double bb=b;auto bC=C;auto bP=P;string log;for(auto&a:all){if(find(C.begin(),C.end(),a)!=C.end())continue;auto E=C;E.push_back(a);auto Q=P;double x=o.op(E,Q,.12,.1);log+=" "+a+":"+to_string(x-b).substr(0,5);if(x<bb-.3){bb=x;bC=E;bP=Q;}}puts(log.c_str());if(bC==C)break;b=o.op(bC,bP,.1,.03);C=bC;P=bP;pr();}}}
