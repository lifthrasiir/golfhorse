#include <random>
#include <numeric>
#include <set>
#include "core.h"
// zero-side ratio forms: descent over the P bytes only. usage: zf state form a0 mod secs out
static int FO, MO; static double A00;
static inline double num(int z,double n0){int r=z%MO;switch(FO){
 case 0:return n0*pow(2.,1-r)+A00;           // current
 case 1:return n0+pow(2.,r)*A00;             // +2**(q%8)/k
 case 2:return r?n0+r*A00:-1;                // +q%8/k
 case 3:return n0*r+A00;                     // *(q%8)+k
 case 4:return r?n0/r+A00:-1;                // /(q%8)+k
 case 5:return n0/z+A00;                     // /q+k
 case 6:return n0*z+A00;                     // *q+k
 case 7:return n0+A00;                       // +k
 case 8:return n0+z*A00;}                    // +q/k
 return -1;}
int main(int c,char**v){NTH=1;load_words();string Y;State st=load_state(v[1],Y);build_decisions(Y);st.m.K=145;FO=atoi(v[2]);A00=atof(v[3]);MO=atoi(v[4]);double secs=atof(v[5]);
 int n=st.codes.size();vector<shared_ptr<Cnt>>C;for(int x:st.codes)C.push_back(CACHE.get_cnt(x));vector<double>P9(128);for(int z=0;z<128;z++)P9[z]=pow(.9,z)*145;
 auto mk=[&](int j,int z,vector<float>&o){o.resize(N_DEC);if(num(z,0)<=0)return false;vector<double>l0(4096,-1e9),l1(4096,-1e9);for(int i=0;i<N_DEC;i++){unsigned a=C[j]->n0[i],b=C[j]->n1[i];double x=a<4096?(l0[a]==-1e9?l0[a]=log(num(z,a)):l0[a]):log(num(z,a)),y=b<4096?(l1[b]==-1e9?l1[b]=log(b+P9[z]):l1[b]):log(b+P9[z]);o[i]=x-y;}return true;};
 auto t0=chrono::steady_clock::now();auto el=[&]{return chrono::duration<double>(chrono::steady_clock::now()-t0).count();};
 vector<vector<float>>L(n);vector<const float*>p(n);
 // start: nearest I (up to a common scale) / same a1
 auto near=[&](int z0,int r){int b=-1;for(int z=1;z<128;z++)if(z%MO==r&&!bad_char(z)&&num(z,0)>0&&(b<0||abs(z-z0)<abs(b-z0)))b=z;return b;};
 if(FO)for(int j=0;j<n;j++){int z0=st.Z[j];double I=pow(2.,1-z0%8);int br=0;double bd=1e9;if(FO<5&&FO)for(int r=0;r<MO;r++){double e;if(FO==1)e=log(.2/I/(pow(2.,r)*A00));else if(FO==2){if(!r)continue;e=log(.2/I/(r*A00));}else if(FO==3){if(!r)continue;e=log(I/.2/(r/A00));}else{if(!r)continue;e=log(I/.2/(1./r/A00));}if(fabs(e)<bd)bd=fabs(e),br=r;}if(FO<5)st.Z[j]=near(z0,br);}
 for(int j=0;j<n;j++){mk(j,st.Z[j],L[j]);p[j]=L[j].data();}
 double ob=eval_ly(p,st.m);printf("form %d a0 %g mod %d start data %.3f\n",FO,A00,MO,ob);fflush(stdout);mt19937 rng(1);int ev=0;
 for(int ps=0;ps<9&&el()<secs;ps++){double o0=ob;vector<int>O(n);iota(O.begin(),O.end(),0);shuffle(O.begin(),O.end(),rng);
  for(int j:O){if(el()>secs)break;set<int>cs;int z0=st.Z[j],r0=z0%MO;if(FO<5&&FO!=7){for(int d:{-3,-2,-1,1,2,3})cs.insert(near(z0+d*MO,r0));for(int r=0;r<MO;r++)if(ps<1||abs(r-r0)<3)cs.insert(near(z0,r));}else for(int d:{-20,-12,-7,-4,-2,-1,1,2,4,7,12,20})if(z0+d>0&&z0+d<128&&!bad_char(z0+d))cs.insert(z0+d);
   vector<float>best,o;for(int z:cs){if(z<0||z==z0||!mk(j,z,o))continue;p[j]=o.data();double e=eval_ly(p,st.m);ev++;if(e<ob-1e-3){ob=e;st.Z[j]=z;best=o;}}
   if(!best.empty())L[j]=best;p[j]=L[j].data();}
  printf("  pass %d data %.3f %.0fs ev %d\n",ps,ob,el(),ev);fflush(stdout);if(o0-ob<.1)break;}
 printf("FORM %d a0 %g mod %d FINAL data %.3f Z",FO,A00,MO,ob);for(int z:st.Z)printf(" %d",z);puts("");}
