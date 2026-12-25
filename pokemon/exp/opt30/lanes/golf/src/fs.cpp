// class-rule search: j value of class = A itself (passed negative) vs A-20; and weight formulas of j
#include "m.h"
static int pr(int t){return t;}
int main(int c,char**v){loadtrie();M m;string mode=v[1];vector<pair<double,string>> R;auto add=[&](string s){m.lim=1e18;m.lim=(2271.5+16)*log(142.);m.prep();double x=m.run();if(m.bits>m.lim)return;R.push_back({x,s});};
 if(mode=="A"){ // A' = f(A) op, jv=A ; f: (a*A%n - b)^c , |, etc
  m.jv=[](int A){return A;};
  for(int cut:{6,7,8})for(int a=-9;a<=9;a++)for(int n=2;n<=19;n++)for(int b=0;b<=20;b++)for(int form=0;form<6;form++){
   if(a==0)continue;m.nx=[=](int A,bool u,int l)->int{int c=l<cut;int B=u?0:a*A%n;bool nan=u;switch(form){case 0:return ((nan?0:B-b))^c;case 1:return ((nan?0:B-b))|c;case 2:return ~(nan?0:B+b)^c; case 3:return (nan?0:a*(A%n)-b)^c;case 4:return (nan?0:a*(A%n)-b)|c;case 5:return -b-(B^c);}return 0;};
   // quick reject: values must be mostly < -3
   set<int> vs;for(int s=0;s<64;s++){int A=0;bool u=true;for(int k=0;k<5;k++){A=m.nx(A,u,(s>>k&1)?1:30);u=false;}vs.insert(A);}if(vs.size()<3||vs.size()>12||*vs.rbegin()>-3||*vs.begin()<-400)continue;
   char bf[99];sprintf(bf,"form%d a%d n%d b%d cut%d",form,a,n,b,cut);add(bf);}
 }
 sort(R.begin(),R.end());for(size_t i=0;i<R.size()&&i<60;i++)printf("%.3f %s\n",R[i].first,R[i].second.c_str());}
