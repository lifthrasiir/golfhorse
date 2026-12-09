#include "../m/core.h"
// hierarchical prior: context j's pseudo-counts depend on the partial mixed odds t (contexts < j)
int PR=getenv("PR")?atoi(getenv("PR")):0; double G=getenv("G")?atof(getenv("G")):1;
static double run(const State&s){
  int n=s.codes.size(); const MP&m=s.m;
  vector<shared_ptr<Cnt>> C; for(int c:s.codes)C.push_back(CACHE.get_cnt(c));
  static double W[10][64]; bool init[10]={}; double nats=0,r[64];
  for(int i=0;i<N_DEC;i++){ const Dec&d=D[i]; double*w=W[d.sk];
    if(!init[d.sk]){init[d.sk]=1; for(int j=0;j<n;j++) w[j]=j/m.w0d;}
    double t=1;
    for(int j=0;j<n;j++){ int z=s.Z[j]; double I=I_of(m,z),a0=m.a0,a1=A1_of(m,z), n0=C[j]->n0[i], n1=C[j]->n1[i];
      double tg=pow(t,G);
      switch(PR){case 1: a0*=tg; break; case 2: a1/=tg; break; case 3: a0*=sqrt(tg); a1/=sqrt(tg); break;
        case 4: a0*=tg/(1+tg)*2; a1*=2/(1+tg); break; }
      r[j]=(n0*I+a0)/(n1+a1); t*=pow(r[j],w[j]); }
    t+=1; double p=1/t; nats-=log(d.b?p:1-p);
    for(int j=0;j<n;j++) w[j]-=(d.b-1/t)*(pow(r[j],m.eps)-1)/(m.lrc+j);
  }
  return nats*INV_LN2*INV_LOG2_144;
}
int main(int argc,char**argv){ NTH=8; load_words(); string Y; State st=load_state(argv[1],Y); build_decisions(Y);
  printf("PR=%d G=%g: %.3f\n",PR,G,run(st)); }
