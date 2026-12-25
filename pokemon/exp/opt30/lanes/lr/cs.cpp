#include "js.h"
// count cells ([2,1], +1/+2) log ratios for ctx:shift features; dump for in-sample weight fit
int main(int c,char**v){Cfg C;C.al=arg(c,v,"al","_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2");Data D;build(C,D);ctxs(D,true);auto f=pn(arg(c,v,"f",""));ofstream o("cs.bin",ios::binary);vector<vector<double>>Z;for(auto&x:f){vector<int>r;mkf(D,x,r);vector<array<double,2>>w(D.N+1,{2,1});vector<double>z(D.N,0);for(int i=0;i<D.N;i++)if(r[i]>=0){auto&q=w[r[i]];z[i]=log(q[1]/q[0]);q[D.b[i]]+=1+D.b[i];}o.write((char*)z.data(),8*D.N);}
 vector<double>b(D.b.begin(),D.b.end());o.write((char*)b.data(),8*D.N);}
