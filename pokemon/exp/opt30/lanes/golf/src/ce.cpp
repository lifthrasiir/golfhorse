#include "em.h"
int main(int c,char**v){loadtrie();EM m;m.set(v[2]);double cut=atof(v[1]);int part=atoi(v[3]);string ln;int no=0;while(getline(cin,ln)){if(no++%2!=part)continue;stringstream ss(ln);int L,n;string e;ss>>L>>e>>n;vector<double> val(n);vector<int>t(34*n);for(int i=1;i<n;i++)ss>>val[i];for(auto&x:t)ss>>x;
  m.nx=[&](int A,bool u,int l){return t[34*(u?0:A)+l-1];};struct Q{int neg,cm;double cd;int sg,len;};static const Q qs[]={{1,1,6,1,-1},{0,0,9,1,0},{1,1,9,-1,-1},{1,1,9,1,-1},{0,0,40,1,1}};
  for(auto&q:qs){m.neg=q.neg;m.cj=[&](int A,int l){return (q.cm?-(l+1.)*q.cd:-(l+1.)/q.cd)-q.sg*val[A];};m.lim=(cut-L-q.len)*log(142.);double x=m.run();if(m.bits>m.lim)continue;printf("%.2f %.2f %s neg%d cm%d cd%g sg%d\n",x+L+q.len,x,e.c_str(),q.neg,q.cm,q.cd,q.sg);fflush(stdout);}}}
