#include "../sim.h"
int main(){auto D=load("_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2");ifstream f("../cnt.bin",ios::binary);printf("[");for(size_t i=0;i<D.size();i++){auto&d=D[i];double c;f.read((char*)&c,8);int n=d.s.size();auto g=[&](int q){return q<=n?d.s[n-q]:35;};printf("%s[%d,%d,%d,%d,%d,%d,%d,%.6f]",i?",":"",d.K,g(1),g(2),g(3),n,d.u,(int)d.b,c);}puts("]");}
