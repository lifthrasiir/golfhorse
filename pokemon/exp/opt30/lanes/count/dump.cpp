#include "../sim.h"
// for each decision: list of (mask,n0,n1) over past decisions with same key; mask = equality bits
int main(int c,char**v){auto D=load(arg(c,v,"al","_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2"));int N=D.size();
 int nv=7;vector<vector<int>>by(100);ofstream f(arg(c,v,"o","d.bin"),ios::binary);int nf=0;
 auto feat=[&](Dec&d){int y=d.s.size();auto at=[&](int j){return j<=y?d.s[y-j]:-1;};auto cl=[&](int x){return x<0?-1:(int)(x<nv);};
  array<int,12>a={at(1),at(2),at(3),y,d.u,-99,cl(at(1)),cl(at(2)),y?d.s[0]:-1,at(4),cl(at(3)),d.L};return a;};
 vector<array<int,12>>Fe;for(auto&d:D)Fe.push_back(feat(d));vector<int>out;
 for(int i=0;i<N;i++){map<int,pair<int,int>>h;for(int j:by[D[i].K+10]){int m=0;for(int q=0;q<11;q++)if(q!=5&&Fe[i][q]==Fe[j][q])m|=1<<q;if(Fe[j][3]==Fe[i][3]+1)m|=32;(D[j].b?h[m].second:h[m].first)++;}
  by[D[i].K+10].push_back(i);for(auto&e:h){int r[4]={i,e.first,e.second.first,e.second.second};out.insert(out.end(),r,r+4);}}
 f.write((char*)out.data(),out.size()*4);ofstream g(arg(c,v,"o","d.bin")+".m",ios::binary);
 for(auto&d:D){int r[6]={d.K,(int)d.s.size(),d.u,(int)d.b,d.prev,d.node};g.write((char*)r,24);}
 printf("%d %zu nodes %d\n",N,out.size()/4,nodes);}
