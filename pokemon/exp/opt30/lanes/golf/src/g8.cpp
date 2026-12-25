#include "gk.h"
#define N(x) ((x)!=(x)?0:(x))
#define n(x) (~(int)N(x))
#define J(e) [](double y,double A,double l,bool b)->double{return e;}
int main(int c,char**v){loadtrie();GM m;m.set(v[1]);m.c00=2.5;m.ry=1;m.t0=1;m.cu=2;m.ms=4;for(int R:{6,3})for(double d:{6.,4.,5.,7.,8.,9.})for(int gd=1;gd>=0;gd--)for(int o4=0;o4<2;o4++){m.o4=o4;m.gd=gd;m.CDv=d;m.nx=[R](double A,double l){return (double)(((int)(A!=A?0:R*A)%9)^(int)(l<7));};double x=m.run();if(x+338-(gd?0:5)+2*o4<2606)printf("R%d x%g gd%d o4%d %.3f total %.2f\n",R,d,gd,o4,x,x+338-(gd?0:5)+2*o4);}}