#include "../sim.h"
// node-batched net. outputs 0..34 letters (z), 35..39 M decisions (key (~l)>>3 -> -K-1)
// h=act(sum_j Emb_j[c_j]); z=W h + sum_j Skip_j[c_j]; mode soft: hazard from softmax over k>=prev+1; else sigmoid
typedef float F;const int Z=40,A=35;
struct Ev{int k,a,b,i;}; // sym event: letter decisions a..k, child k (soft) ; or M event k>=35
struct Nd{VI s;vector<int>c,sk;vector<Ev>e;int n=0;};
int main(int c,char**v){
  auto D=load(arg(c,v,"al","_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2"));int N=D.size();
  auto dbl=[&](string k,string d){return stod(arg(c,v,k,d));};
  int H=dbl("H","32"),soft=dbl("soft","1"),S=dbl("S","1000"),bs=dbl("bs","16"),seed=dbl("seed","1"),ens=dbl("ens","1"),frz=dbl("frz","0"),off=dbl("off","0"),opt=dbl("opt","0"),rnn=dbl("rnn","0");
  double lr=dbl("lr",".05"),Ce=dbl("Ce","1"),Cw=dbl("Cw","1"),Cb=dbl("Cb","3"),ie=dbl("ie",".3"),iw=dbl("iw",".1"),drop=dbl("drop","0"),lang=dbl("lang","0");
  string act=arg(c,v,"act","tanh"),in=arg(c,v,"in","1,2,3,L,u"),sk=arg(c,v,"sk","B"),dn=arg(c,v,"o","");
  vector<double>Cs;auto split=[](string s,char d=','){vector<string>r;stringstream ss(s);string t;while(getline(ss,t,d))if(t.size())r.push_back(t);return r;};
  vector<string>I=split(in),K0=split(sk),K;for(auto&s:K0){auto p=s.find(':');K.push_back(s.substr(0,p));Cs.push_back(p==string::npos?Cb:stod(s.substr(p+1)));}
  int nn=0;for(auto&d:D)nn=max(nn,d.node+1);vector<Nd>X(nn);
  vector<map<string,int>>mi(I.size()),mk(K.size());
  auto key=[&](const Dec&d,const string&n){int Q=d.s.size();auto g=[&](int q){return q<=Q?d.s[Q-q]:35;};string k;for(auto&t:split(n,'+')){k+="|";
     if(t=="B");else if(t=="L")k+=to_string(min(Q,11));else if(t=="u")k+=to_string(d.u);else if(t=="f")k+=to_string(Q?d.s[0]:35);
     else if(t[0]=='o'){for(int q=1;q<=min(t[1]-'0',Q);q++)k+=to_string(g(q))+",";}else k+=to_string(g(t[0]-'0'));}return k;};
  vector<int>st(nn,0),tr(N,0);// first letter index of the current event
  for(int i=0;i<N;i++){auto&d=D[i];auto&x=X[d.node];if(x.c.empty()&&x.sk.empty()){x.s=d.s;for(size_t j=0;j<I.size();j++)x.c.push_back(mi[j].emplace(key(d,I[j]),mi[j].size()).first->second);for(size_t j=0;j<K.size();j++)x.sk.push_back(mk[j].emplace(key(d,K[j]),mk[j].size()).first->second);if(x.c.empty())x.c.push_back(0);}
    if(d.K<0)x.e.push_back({A-d.K-1,-1,d.b,i});else if(soft){if(d.b){x.e.push_back({d.K,st[d.node],1,i});st[d.node]=d.K+1;}}else x.e.push_back({d.K,-1,d.b,i});}
  vector<double>co(N,0),cn(N);{ifstream f("../cnt.bin",ios::binary);f.read((char*)cn.data(),8*N);}if(off){ifstream f("../cnt.bin",ios::binary);f.read((char*)co.data(),8*N);}
  int J=I.size(),Q=K.size();vector<int>oi(J+1,0),ok(Q+1,0);for(int j=0;j<J;j++)oi[j+1]=oi[j]+mi[j].size();for(int j=0;j<Q;j++)ok[j+1]=ok[j]+mk[j].size();
  vector<double>avg(N,0);double B=log2(142);auto T0=chrono::steady_clock::now();
  auto rep=[&](vector<double>&lo,int m,const char*nm){double t=0,e=0,mm=0;for(int i=0;i<N;i++){double q=lo[i]/m;double cc=log2(1+exp(D[i].b?-q:q));t+=cc;if(!D[i].K)e+=cc;if(D[i].K<0)mm+=cc;}double bm=1e9,ba=0,bz=0;for(double a=0;a<.75;a+=.05)for(double z=.9;z<1.15;z+=.05){double w=0;for(int i=0;i<N;i++){double q=((1-a)*cn[i]+a*lo[i]/m)*z;w+=log2(1+exp(D[i].b?-q:q));}if(w<bm)bm=w,ba=a,bz=z;}
    printf("%s %.2f mix %.2f (%.2f*%.2f) E=%.1f M=%.1f  %.1fs\n",nm,t/B,bm/B,ba,bz,e/B,mm/B,chrono::duration<double>(chrono::steady_clock::now()-T0).count());fflush(stdout);};
  for(int en=0;en<ens;en++){
    mt19937 r(seed+en);normal_distribution<F>g(0,1);
    int nr=36*H+H*H;double Cr=dbl("Cr",".1"),Cu=dbl("Cu",".3"),iu=dbl("iu",".5");int ne=oi[J]*H+nr,nw=Z*H,ns=ok[Q]*Z,P=ne+nw+ns;vector<F>p(P,0),G(P,0),m1(P,0),m2(P,0);F*E=&p[0],*W=E+ne,*Sk=W+nw,*gE=&G[0],*gW=gE+ne,*gS=gW+nw;
    for(int i=0;i<ne;i++)E[i]=ie*g(r);for(int i=0;i<nw;i++)W[i]=iw*g(r);F*R=E+oi[J]*H,*U=R+36*H,*gR=gE+oi[J]*H,*gU=gR+36*H;for(int i=0;i<H*H;i++)U[i]=iu*(i%(H+1)?g(r)/sqrt(H):0)+(i%(H+1)?0:dbl("id","0"));vector<F>hs(16*H);
    vector<F>Cinv(P);for(int i=0;i<ne;i++)Cinv[i]=1/Ce;for(int i=0;i<nr;i++)Cinv[ne-nr+i]=1/(i<36*H?Cr:Cu);for(int i=0;i<nw;i++)Cinv[ne+i]=1/Cw;for(int j=0;j<Q;j++)for(int i=ok[j]*Z;i<ok[j+1]*Z;i++)Cinv[ne+nw+i]=1/Cs[j];
    vector<F>h(H),dh(H),a(H);F z[Z],dz[Z];vector<double>lo(N,0);
    auto fwd=[&](Nd&x,bool train){int T=x.s.size();for(int d=0;d<H;d++)hs[d]=tanhf(R[35*H+d]);
      for(int t=0;t<T;t++){F*o=&hs[t*H],*n=o+H,*e=R+x.s[t]*H;for(int d=0;d<H;d++)n[d]=e[d];for(int q=0;q<H;q++){F*u=U+q*H,v=o[q];for(int d=0;d<H;d++)n[d]+=u[d]*v;}if(t<T-1)for(int d=0;d<H;d++)n[d]=tanhf(n[d]);}
      if(T)copy(&hs[T*H],&hs[T*H]+H,a.begin());else copy(R+35*H,R+36*H,a.begin());for(int j=0;j<J;j++){F*e=E+(oi[j]+x.c[j])*H;for(int d=0;d<H;d++)a[d]+=e[d];}
      if(act=="tanh")for(int d=0;d<H;d++){h[d]=tanhf(a[d]);dh[d]=1-h[d]*h[d];}else if(act=="relu")for(int d=0;d<H;d++){h[d]=max(a[d],0.f);dh[d]=a[d]>0;}else if(act=="exp")for(int d=0;d<H;d++){h[d]=expf(min(a[d],3.f));dh[d]=h[d];}
      else if(act=="sin")for(int d=0;d<H;d++){h[d]=sinf(a[d]);dh[d]=cosf(a[d]);}else if(act=="sq")for(int d=0;d<H;d++){h[d]=a[d]*a[d];dh[d]=2*a[d];}else for(int d=0;d<H;d++){h[d]=a[d];dh[d]=1;}
      if(drop>0&&train){F q=1/(1-drop);for(int d=0;d<H;d++)if(r()<drop*4294967296.)h[d]=dh[d]=0;else h[d]*=q,dh[d]*=q;}
      for(int k=0;k<Z;k++){F t=0,*w=W+k*H;
        #pragma clang loop vectorize(enable)
        for(int d=0;d<H;d++)t+=w[d]*h[d];z[k]=t;}
      for(int j=0;j<Q;j++){F*s=Sk+(ok[j]+x.sk[j])*Z;for(int k=0;k<Z;k++)z[k]+=s[k];}};
    auto step=[&](Nd&x){fwd(x,true);fill(dz,dz+Z,0);for(int q=0;q<x.n;q++){auto&e=x.e[q];if(e.a<0)dz[e.k]+=e.b-1/(1+expf(-z[e.k]-(F)co[e.i]));else{F s=0,t[A];for(int k=e.a;k<A;k++)s+=t[k]=expf(z[k]);for(int k=e.a;k<A;k++)dz[k]-=t[k]/s;dz[e.k]++;}}
      if(!frz){fill(a.begin(),a.end(),0);for(int k=0;k<Z;k++)if(dz[k]){F*w=W+k*H;for(int d=0;d<H;d++)a[d]+=dz[k]*w[d];}for(int d=0;d<H;d++)a[d]*=dh[d];for(int j=0;j<J;j++){F*e=gE+(oi[j]+x.c[j])*H;for(int d=0;d<H;d++)e[d]+=a[d];}
        int T=x.s.size();for(int t=T;t>=0;t--){F*e=gR+(t?x.s[t-1]:35)*H;for(int d=0;d<H;d++)e[d]+=a[d];if(!t)break;F*o=&hs[(t-1)*H];F b[128];for(int q=0;q<H;q++){F*u=U+q*H,*gu=gU+q*H,v=o[q],y=0;for(int d=0;d<H;d++){y+=u[d]*a[d];gu[d]+=v*a[d];}b[q]=y*(1-v*v);}for(int d=0;d<H;d++)a[d]=b[d];}}
      for(int k=0;k<Z;k++)if(dz[k]){F*w=gW+k*H;for(int d=0;d<H;d++)w[d]+=dz[k]*h[d];}
      for(int j=0;j<Q;j++){F*s=gS+(ok[j]+x.sk[j])*Z;for(int k=0;k<Z;k++)s[k]+=dz[k];}};
    vector<int>seen;int cur=-1;long ts=0;double b1=1,b2=1;
    for(int i=0;i<N;i++){auto&d=D[i];auto&x=X[d.node];
      if(d.K==0){// new node: train
        int M=seen.size();
        if(M)for(int q=0;q<S;q+=bs){for(int w=0;w<bs;w++)step(X[seen[r()%M]]);
          F l2=(F)bs/M;int from=frz?ne:0;ts++;
          if(opt==0){// sgd : grad summed over batch - l2 share
            F*pp=&p[0],*gg=&G[0],*cc=&Cinv[0];F LR=lr/bs*1.;for(int k=from;k<P;k++){pp[k]=(pp[k]+LR*gg[k])/(1+LR*l2*cc[k]);gg[k]=0;}}
          else if(opt==1){b1*=.9;b2*=.999;F s1=1/(1-b1),s2=1/(1-b2);F*pp=&p[0],*gg=&G[0],*cc=&Cinv[0],*u=&m1[0],*w=&m2[0];F LR=lr;for(int k=from;k<P;k++){F y=(gg[k]-l2*cc[k]*pp[k])/bs;u[k]=.9f*u[k]+.1f*y;w[k]=.999f*w[k]+.001f*y*y;pp[k]+=LR*u[k]*s1/(sqrtf(w[k]*s2)+1e-8f);gg[k]=0;}}
          else {F*pp=&p[0],*gg=&G[0],*cc=&Cinv[0],*u=&m1[0];F LR=lr/bs;for(int k=from;k<P;k++){u[k]=.9f*u[k]+.1f*(gg[k]-l2*cc[k]*pp[k]);pp[k]+=LR*u[k];gg[k]=0;}}
          if(lang>0){F s=lang;for(int k=from;k<P;k++)p[k]+=s*g(r);}
        }
        seen.push_back(d.node);x.n=0;cur=-1;}
      if(cur!=d.node||1){ // recompute only if weights or node changed
        static int last=-1;static long lt=-1;if(last!=d.node||lt!=ts||d.K==0){fwd(x,false);last=d.node;lt=ts;}cur=d.node;}
      if(d.K<0)lo[i]=z[A-d.K-1]+co[i];else if(!soft)lo[i]=z[d.K]+co[i];else{double s=1e-9;for(int k=d.K+1;k<A;k++)s+=exp((double)z[k]);lo[i]=z[d.K]-log(s);}
      while(x.n<(int)x.e.size()&&x.e[x.n].i<=i)x.n++;
      if(arg(c,v,"v","0")=="1"&&i%5000==0)fprintf(stderr,"%d\n",i);
    }
    for(int i=0;i<N;i++)avg[i]+=lo[i];if(ens>1)rep(lo,1,"  one");}
  rep(avg,ens,"avg");
  if(dn.size()){for(auto&x:avg)x/=ens;ofstream f(dn,ios::binary);f.write((char*)avg.data(),8*N);}
}
