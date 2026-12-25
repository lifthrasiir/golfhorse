#include "gm.h"
#define N(x) ((x)!=(x)?0:(x))
#define n(x) (~(int)N(x))
#define J(e) [](double y,double A,double l,bool b)->double{return e;}
int main(int c,char**v){loadtrie();GM m;m.set(v[1]);m.c00=2.6;m.ry=1;m.t0=1;m.cu=2;m.ms=4;m.js[0]=J(n(l)/8.-A);printf("%.3f\n",m.run());m.js.push_back(J(4));printf("o4 %.3f\n",m.run());m.c00=2.4;m.ry=0;m.r1=1;m.t0=2;m.cu=1.6;printf("f2 %.3f\n",m.run());}