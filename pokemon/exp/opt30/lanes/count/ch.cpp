#define NOMAIN
#include "on.cpp"
// chain recurrences through ordered contexts. P: a0(prior on 0), a1, i0,i1, alpha, t0
int form=0;
struct Ch:On{double go(const vector<string>&C,const vector<double>&P){int nc=C.size();vector<const int*>q;for(auto&n:C)q.push_back(ctx(n).data());static vector<vector<array<double,2>>>S;S.resize(nc);for(auto&s:S)s.assign(N,{0,0});double tot=0;
  double d=P[0],i0=P[1],i1=P[2],al=P[3],t0=P[4],be=P[5];
  for(int i=0;i<N;i++){double t=t0;bool b=D[i].b;for(int k=0;k<nc;k++){int x=q[k][i];if(x<0)continue;auto&c=S[k][x];
     if(form==0)t=(c[1]+d*t)/(c[0]+d);           // odds chain
     else if(form==1){double p=t/(1+t);p=(c[1]+d*p)/(c[0]+c[1]+d);t=p/(1-p);} // PY/Dirichlet chain
     else if(form==2){t=pow(t,al)*pow((c[1]+be)/(c[0]+d),1);} 
     else if(form==3){t=pow(t,al)*pow((c[1]+be*t)/(c[0]+d),1-al);}
     else if(form==4){t=pow((c[1]+d*t)/(c[0]+d),al);}
     else if(form==5){t*=pow((c[1]+be)/(c[0]+d),al*(k?1:be));}
     else if(form==6){double n=c[0]+c[1];double l=log((c[1]+be)/(c[0]+d))-log(be/d);t*=exp(al*l);}
    }
   t=max(t,1e-7);tot+=log2(1+(b?1/t:t));for(int k=0;k<nc;k++){int x=q[k][i];if(x>=0)S[k][x][b]+=b?i1:i0;}}
  return tot/log2(142);}
 double op(const vector<string>&C,vector<double>&P,double s0,double s1){double best=go(C,P);if(best!=best)best=1e9;for(double st=s0;st>s1;){bool im=false;for(size_t k=0;k<P.size();k++)for(int s=-1;s<2;s+=2){auto Q=P;Q[k]*=exp(s*st);double x=go(C,Q);if(x<best-1e-3){best=x;P=Q;im=true;}}if(!im)st/=2;}return best;}};
int main(int c,char**v){Ch o;o.D=load(arg(c,v,"al","_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2"));o.N=o.D.size();auto C=sp(arg(c,v,"ctx","0,Y,y,A,1,2,3"));form=stoi(arg(c,v,"form","0"));vector<double>P;for(auto&x:sp(arg(c,v,"P","1,1,1,.7,.1,.5")))P.push_back(stod(x));
 double b=o.op(C,P,.3,.03);auto pr=[&](){printf("f%d %.2f",form,b);for(auto&x:C)printf(" %s",x.c_str());for(double x:P)printf(" %.3f",x);puts("");fflush(stdout);};pr();
 for(bool im=true;im;){im=false;for(size_t a=0;a<C.size();a++)for(size_t z=0;z<C.size();z++)if(a!=z){auto E=C;auto s=E[a];E.erase(E.begin()+a);E.insert(E.begin()+z,s);auto Q=P;double x=o.op(E,Q,.1,.09);if(x<b-.01){b=x;C=E;P=Q;im=true;}}b=o.op(C,P,.2,.03);pr();}}
