s=open('ev.cpp').read()
# single-state variant
s=s.replace("int main(","""struct SS:Ev{int zr=0,on=0;double go(const vector<double>&P){static vector<double>C;const double*w=&P[0];C.assign(ncell,P[nc]);double tot=0;double z0=P[nc+1],z1=P[nc+2],o0=P[nc+3],o1=P[nc+4];
 for(int i=0;i<N;i++){double t=0;int*q=&id[i*nc];bool b=D[i].b;for(int k=0;k<nc;k++)if(q[k]>=0)t+=w[k]*log(C[q[k]]);tot+=log2(1+exp(b?-t:t));double p0=1/(1+exp(t));
  for(int k=0;k<nc;k++)if(q[k]>=0){double&c=C[q[k]];if(b){if(on==0)c*=o0+o1*p0;else if(on==1)c=c*o0+o1;else c*=o0+o1/(c+1);}else{if(zr==0)c*=max(.01,1-z0*(1-p0)-z1*.1);else if(zr==1)c/=1+c*z0+z1*.01;else c*=1-z0*.1;}}}
 return tot/log2(142);}};
int main(""",1).replace("Ev e;","SS e;e.zr=stoi(arg(c,v,\"zr\",\"0\"));e.on=stoi(arg(c,v,\"on\",\"0\"));").replace("e.run(P,kE)","e.go(P)").replace("e.run(","e.go(").replace("double kE[3]","double kE[3]={0,0,0}")
open('st.cpp','w').write(s)
