#include "../sim.h"
// cell-count product mixer with experimental priors/updates; coordinate search over parameters
struct Ev{vector<Dec>D;int N,nc;vector<int>id;vector<char>pres;int ncell;vector<char>jv;
 // contexts: list of ints; >=0 order; 100: -y;101: ~y;102: A;103:c1*?; 104: l2 skip;105: prev sibling;106: l1&l3 107 first letter 108 A+order1
 vector<int>ctx;
 void build(){unordered_map<string,int>F;N=D.size();nc=ctx.size();id.assign(N*nc,0);for(int i=0;i<N;i++){auto&d=D[i];int y=d.s.size();for(int k=0;k<nc;k++){int j=ctx[k];string s;auto ap=[&](int x){s+=","+to_string(x);};ap(d.K);
   auto at=[&](int q){return q<=y?d.s[y-q]:-1;};
   if(j<100){if(j>y){id[i*nc+k]=-1;continue;}ap(j);for(int q=1;q<=j;q++)ap(at(q));}
   else if(j==100){ap(-1000-y);}else if(j==101){ap(-1001-y);}else if(j==102){ap(-500);ap(d.u);}else if(j==104){if(y<2){id[i*nc+k]=-1;continue;}ap(-501);ap(at(2));}
   else if(j==105){ap(-502);ap(d.prev);}else if(j==106){if(y<3){id[i*nc+k]=-1;continue;}ap(-503);ap(at(1));ap(at(3));}else if(j==107){ap(-504);ap(y?d.s[0]:-1);}else if(j==108){ap(-505);ap(at(1));ap(d.u);}else if(j==109){ap(-506);ap(at(1));ap(y);}
   id[i*nc+k]=F.emplace(s,F.size()).first->second;}}ncell=F.size();if(dA>=0)for(int i=0;i<N;i++)if(dk==0?D[i].K==0:dk==1?D[i].K<0:D[i].K!=0)id[i*nc+dA]=dB<0?-1:id[i*nc+dB];}int dA=-1,dB=-1,dk=0;
 // params
 int prior=0,upd=0;double run(const vector<double>&P,double*kE=0){ // P: w[nc], a0,a1,i0,i1, x1,x2
  static vector<array<double,2>>C;C.assign(ncell,{-1,0});const double*w=&P[0];double a0=P[nc],a1=P[nc+1],i0=P[nc+2],i1=P[nc+3],x1=P[nc+4],x2=P[nc+5];double tot=0;double kk[3]={0,0,0};
  for(int i=0;i<N;i++){double t=0;int*q=&id[i*nc];bool b=D[i].b;double pr[16];bool nw[16];
   for(int k=0;k<nc;k++){if(q[k]<0)continue;auto&c=C[q[k]];nw[k]=c[0]<0;if(nw[k]){
      if(prior==1){c={a0,a1*exp(x1*min(5.,max(-9.,t)))};}
      else if(prior==2){continue;}
      else if(prior==3){double p=1/(1+exp(-t*x1));c={a0*(1-p)+.01,a0*p+.01};}
      else c={a0,a1};}
     double s;if(upd==5){double n=c[0]+c[1];s=log(c[1]/c[0])*n/(n+x2);}else s=log(c[1]/c[0]);t+=w[k]*s;}
   {double z=prior==30?(double)i/N-.5:prior==31?(D[i].s.size()-5.)/5:prior==32?max(D[i].K,0)/34.:prior==33?(D[i].K==0):prior==34?(D[i].K<0):0;t=t*(1+x1*z)+x2*z;}double co=log2(1+exp(b?-t:t));tot+=co;if(kE)kk[D[i].K==0?0:D[i].K<0?1:2]+=co;double pe=1/(1+exp(b?t:-t)); // prob of wrong
   bool hn=false;for(int k=nc;k--;){if(q[k]<0)continue;auto&c=C[q[k]];if(c[0]<0){double p=1/(1+exp(-t*x1));c={a0*(1-p)+.01,a0*p+.01+a1};}
     double in=b?i1:i0;if(upd==1)in*=(x2+pe);else if(upd==2)in*=pow(pe,x2);else if(upd==6){if(b)in*=pow(pe,x2);}else if(upd==7){if(!b)in*=pow(pe,x2);}
     else if(upd==8)in*=pow(c[!b]/(c[0]+c[1]),x2);else if(upd==9)in*=pow(c[!b]/c[b],x2);else if(upd==10)in*=pow(exp(b?-t:t),x2);else if(upd==11){if(b)in*=pow(c[!b]/(c[0]+c[1]),x2);}else if(upd==12)in*=pow(c[0]+c[1],-x2);else if(upd==13)in*=pow(c[b],-x2);else if(upd==14){if(b)in=x2+i1*pe;}else if(upd==15){in=x2+pe*i1+b*i0;}
     c[b]+=in;if(upd==4)c[!b]*=x2;}
  }
  if(kE)for(int k=0;k<3;k++)kE[k]=kk[k]/log2(142);return tot/log2(142);}
};
int main(int c,char**v){Ev e;e.D=load(arg(c,v,"al","_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2"));{stringstream s(arg(c,v,"ctx","0,2,101,102,1,100,3"));string x;while(getline(s,x,','))e.ctx.push_back(stoi(x));}
 e.dA=stoi(arg(c,v,"dA","-1"));e.dB=stoi(arg(c,v,"dB","-1"));e.dk=stoi(arg(c,v,"dk","0")); e.build();e.prior=stoi(arg(c,v,"prior","0"));e.upd=stoi(arg(c,v,"upd","0"));vector<double>P;for(int k=0;k<e.nc;k++)P.push_back(pow(k,.2)-.8);{stringstream s(arg(c,v,"P","2,1,1,2,.5,.5"));string x;while(getline(s,x,','))P.push_back(stod(x));}
 {stringstream s(arg(c,v,"w",""));string x;int k=0;while(getline(s,x,','))P[k++]=stod(x);}
 string fz=arg(c,v,"fix","");double best=e.run(P);printf("start %.2f\n",best);double step=.2;if(arg(c,v,"opt","1")=="1")for(;step>.01;){bool im=false;for(size_t k=0;k<P.size();k++)for(int s=-1;s<2;s+=2){if(k>=(size_t)e.nc&&fz.size()>k-e.nc&&fz[k-e.nc]=='1')continue;auto Q=P;if(k<(size_t)e.nc)Q[k]+=s*step*.5;else if(k>=(size_t)e.nc+4)Q[k]+=s*step;else Q[k]*=exp(s*step);double x=e.run(Q);if(x<best-1e-3){best=x;P=Q;im=true;}}if(!im)step/=2;}
 double kE[3];best=e.run(P,kE);printf("%.2f E=%.1f M=%.1f L=%.1f w=",best,kE[0],kE[1],kE[2]);for(size_t k=0;k<P.size();k++)printf("%s%.3f",k==(size_t)e.nc?" | ":" ",P[k]);puts("");}
