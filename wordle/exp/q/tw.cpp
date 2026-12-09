#include "../m/core.h"
// how much would perfect initial mixer weights save? run twice, keep weights
int main(int argc,char**argv){ NTH=8; load_words(); string Y; State st=load_state(argv[1],Y); build_decisions(Y);
  int n=st.codes.size(); const MP&m=st.m; vector<shared_ptr<Cnt>> C; for(int c:st.codes)C.push_back(CACHE.get_cnt(c));
  static double W[10][64]; for(int s=0;s<10;s++)for(int j=0;j<n;j++)W[s][j]=j/m.w0d;
  double LRS=getenv("LRS")?atof(getenv("LRS")):1;
  for(int pass=0;pass<3;pass++){ double nats=0,r[64]; double dep[5]={};
    for(int i=0;i<N_DEC;i++){ const Dec&d=D[i]; double*w=W[d.sk]; double t=1;
      for(int j=0;j<n;j++){int z=st.Z[j]; r[j]=(C[j]->n0[i]*I_of(m,z)+m.a0)/(C[j]->n1[i]+A1_of(m,z)); t*=pow(r[j],w[j]);}
      t+=1; double p=1/t, c=-log(d.b?p:1-p); nats+=c; dep[d.depth]+=c;
      for(int j=0;j<n;j++) w[j]-=(pass?LRS:1)*(d.b-1/t)*(pow(r[j],m.eps)-1)/(m.lrc+j);}
    printf("pass %d: %.2f  depths",pass,nats*INV_LN2*INV_LOG2_144); for(int a=0;a<5;a++)printf(" %.1f",dep[a]*INV_LN2*INV_LOG2_144); puts("");}
}
