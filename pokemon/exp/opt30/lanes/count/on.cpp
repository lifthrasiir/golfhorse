#include "../sim.h"
// online multiplicative odds. contexts as strings with JS-like key; equal rate
struct Tr{vector<vector<int>>ch;}; 
struct On{vector<Dec>D;int N;map<string,vector<int>>cc;
 const vector<int>&ctx(const string&n){auto it=cc.find(n);if(it!=cc.end())return it->second;vector<int>r(N,-1);unordered_map<string,int>F;string b=n;size_t st=n.find('#');if(st!=string::npos)b=n.substr(0,st);
  for(int i=0;i<N;i++){auto&d=D[i];int y=d.s.size();auto at=[&](int q){return q<=y&&q>0?d.s[y-q]:-1;};string s=to_string(d.K);auto ap=[&](int x){s+=","+to_string(x);};
   if(isdigit(b[0])){int j=stoi(b);if(j>y)continue;for(int q=1;q<=j;q++)ap(at(q));}
   else if(b=="y")ap(y);else if(b=="A")ap(d.u);else if(b=="p")ap(d.prev);else if(b=="f")ap(y?d.s[0]:-1);else if(b=="s2"){if(y<2)continue;ap(at(2));}else if(b=="s3"){if(y<3)continue;ap(at(3));}else if(b=="13"){if(y<3)continue;ap(at(1));ap(at(3));}
   else if(b=="A1"){ap(d.u);ap(at(1));}else if(b=="Ay"){ap(d.u);ap(y);}else if(b=="1y"){ap(at(1));ap(y);}else if(b=="p1"){ap(d.prev);ap(at(1));}else if(b=="pA"){ap(d.prev);ap(d.u);}else if(b=="py"){ap(d.prev);ap(y);}
   else if(b=="yy")ap(y/2);else if(b=="y3")ap(y/3);else if(b=="yh")ap((y+1)/2);else if(b=="A2"){ap(d.u);ap(at(1));ap(at(2));}else if(b=="b")ap(y?at(1)<7:-1);else if(b=="Y"){ap(y+1);s+="~";}else {fprintf(stderr,"? %s\n",b.c_str());exit(1);}
   r[i]=F.emplace(s,F.size()).first->second;}
  return cc[n]=r;}
 // P: eta,init,asym, gamma
 double run(const vector<string>&C,const vector<double>&P,const vector<double>&w){vector<const int*>q;for(auto&n:C)q.push_back(ctx(n).data());int nc=C.size();static vector<vector<double>>S;S.resize(nc);for(int k=0;k<nc;k++)S[k].assign(N,P[1]*w[k]);double tot=0;
  double e0=P[0],e1=P[0]*P[2];for(int i=0;i<N;i++){double t=0;for(int k=0;k<nc;k++)if(q[k][i]>=0)t+=S[k][q[k][i]];bool b=D[i].b;double ex=exp(t);tot+=log2(1+(b?1/ex:ex));double p0=1/(1+ex);double g=P[3]?pow(1+i,-P[3]):1;
   for(int k=0;k<nc;k++)if(q[k][i]>=0)S[k][q[k][i]]+=log(max(.01,b?1+e1*p0*g*w[k]:1-e0*g*w[k]*(1-p0)));}
  return tot/log2(142);}
 double opt(const vector<string>&C,vector<double>&P,vector<double>&w,bool fw,string fix="0000",double s0=.2,double s1=.03){double best=run(C,P,w);for(double st=s0;st>s1;){bool im=false;for(size_t k=0;k<P.size()+(fw?w.size():0);k++)for(int s=-1;s<2;s+=2){if(k<4&&fix[k]=='1')continue;auto Q=P;auto v=w;if(k==1||k==3)Q[k]+=s*st*.5;else if(k<4)Q[k]*=exp(s*st);else v[k-4]*=exp(s*st);double x=run(C,Q,v);if(x<best-1e-3){best=x;P=Q;w=v;im=true;}}if(!im)st/=2;}return best;}
};
static vector<string> sp(string s){vector<string>r;stringstream f(s);string x;while(getline(f,x,','))r.push_back(x);return r;}
#ifndef NOMAIN
int main(int c,char**v){On o;o.D=load(arg(c,v,"al","_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2"));o.N=o.D.size();auto C=sp(arg(c,v,"ctx","2,Y,A,1,y,3"));string fix=arg(c,v,"fix","0011");bool fw=arg(c,v,"fw","0")=="1";
 vector<double>P;for(auto&x:sp(arg(c,v,"P",".33,-.3,1,0")))P.push_back(stod(x));vector<double>w(C.size(),1);double b=o.opt(C,P,w,fw,fix);
 auto pr=[&](){printf("%.2f",b);for(auto&x:C)printf(" %s",x.c_str());for(double x:P)printf(" %.3f",x);if(fw)for(double x:w)printf(" w%.2f",x);puts("");fflush(stdout);};pr();
 if(arg(c,v,"gr","0")=="1"){auto all=sp("0,1,2,3,4,5,y,Y,A,p,f,s2,s3,13,A1,Ay,1y,p1,pA,py,yy,y3,yh,A2,b,1#,2#,3#,A#,y#");for(;;){double bb=b;auto bC=C;auto bP=P;for(auto&a:all){if(find(C.begin(),C.end(),a)!=C.end())continue;auto E=C;E.push_back(a);auto Q=P;vector<double>u(E.size(),1);double x=o.opt(E,Q,u,false,fix,.1,.06);printf("  +%s %.2f\n",a.c_str(),x);if(x<bb){bb=x;bC=E;bP=Q;}}
  for(size_t k=0;k<C.size();k++){auto E=C;E.erase(E.begin()+k);auto Q=P;vector<double>u(E.size(),1);double x=o.opt(E,Q,u,false,fix,.1,.06);printf("  -%s %.2f\n",C[k].c_str(),x);if(x<bb+.5){bb=x;bC=E;bP=Q;}}
  if(bC==C)break;b=bb;C=bC;P=bP;pr();}}}
#endif
