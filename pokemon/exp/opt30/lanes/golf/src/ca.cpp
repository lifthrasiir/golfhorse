#include "m.h"
int main(int c,char**v){loadtrie();M m;double cut=atof(v[1]);string ln;double best=1e9;while(getline(cin,ln)){stringstream ss(ln);int L,n;string e;ss>>L>>e>>n;vector<int> val(n),t(2*n);for(int i=1;i<n;i++)ss>>val[i];for(auto&x:t)ss>>x;val[0]=999;
  m.nx=[&](int A,bool u,int l){return t[2*(u?0:A)+(l<7?0:1)];};m.jv=[&](int A){return val[A]<-900?-900:val[A];};m.lim=(cut-L)*log(142.);double x=m.run();if(m.bits>m.lim)continue;printf("%.2f %.2f %s\n",x+L,x,e.c_str());fflush(stdout);}}
