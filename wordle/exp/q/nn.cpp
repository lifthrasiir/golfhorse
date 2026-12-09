#include "../m/core.h"
#include <random>
// Online MLP predictor as an extra mixer column.
// inputs: one-hot (pos p in 0..3, letter idx 0..26) + c (26) + depth(5) + k0 + q(27)
int H=getenv("H")?atoi(getenv("H")):32; double LR=getenv("LR")?atof(getenv("LR")):0.05, LR2=getenv("LR2")?atof(getenv("LR2")):-1, SC=getenv("SC")?atof(getenv("SC")):0.1;
int MODE=getenv("NM")?atoi(getenv("NM")):0;
int main(int argc,char**argv){
  NTH=8; load_words(); string Y; State st=load_state(argv[1],Y); build_decisions(Y);
  double base=eval_state(st); printf("base %.2f\n",base);
  if(LR2<0)LR2=LR;
  // feature indices
  int NI=4*27+26+5+2+27+26*5;
  mt19937 rng(1); normal_distribution<double> nd(0,1);
  vector<double> A(NI*H), b1(H,0), v(H), A2;
  for(auto&x:A)x=nd(rng)*SC; for(auto&x:v)x=nd(rng)*SC;
  double bo=0; vector<double> uc(26*5,0);
  vector<float> col(N_DEC); double nats=0;
  vector<double> h(H), pre(H); int f[16];
  for(int i=0;i<N_DEC;i++){ const Dec&d=D[i]; int nf=0;
    for(int p=0;p<4;p++) f[nf++]=p*27+d.ex[1+p];
    f[nf++]=108+d.ci; f[nf++]=134+d.depth; f[nf++]=139+d.k0; f[nf++]=141+d.ex[5];
    f[nf++]=168+d.ci*5+d.depth;
    double z=bo+uc[d.ci*5+d.depth];
    for(int j=0;j<H;j++){double s=b1[j]; for(int a=0;a<nf;a++) s+=A[f[a]*H+j]; pre[j]=s; h[j]=tanh(s); z+=v[j]*h[j];}
    // z = logit of P(1); column ly = log odds of 0 = -z
    col[i]=(float)(-z);
    double p=1/(1+exp(-z)); nats-= d.b?log(p):log1p(-p);
    double g=d.b-p; // gradient ascent on loglik
    bo+=LR2*g; uc[d.ci*5+d.depth]+=LR2*g;
    for(int j=0;j<H;j++){ double gh=g*v[j]*(1-h[j]*h[j]); v[j]+=LR*g*h[j]; b1[j]+=LR*gh; for(int a=0;a<nf;a++) A[f[a]*H+j]+=LR*gh; }
  }
  printf("nn alone %.2f B\n", nats/log(2)/log2(144));
  auto lys=get_lys(st); vector<const float*> L; for(auto&p:lys)L.push_back(p->data());
  ZCUR=&st.Z; CCUR=&st.codes;
  double best=1e18;
  for(double s: {0.25,0.5,1.0,2.0}){ vector<float> c2(N_DEC); for(int i=0;i<N_DEC;i++)c2[i]=col[i]*s;
    for(int pos: {0,(int)L.size()}){ auto L2=L; L2.insert(L2.begin()+pos,c2.data());
      vector<int> Z2=st.Z; Z2.insert(Z2.begin()+pos,0); ZCUR=&Z2;
      double r=eval_ly(L2,st.m); printf("scale %.2f pos %d: %.2f (%+.2f)\n",s,pos,r,r-base); best=min(best,r);} }
}
