#include "gm.h"
#define J(e) [](double y,double A,double l,bool b)->double{return e;}
int main(int c,char**v){loadtrie();GM m;m.set(v[1]);m.c00=2.6;m.ry=1;m.t0=1;m.cu=2;m.ms=4;printf("%.3f\n",m.run());}