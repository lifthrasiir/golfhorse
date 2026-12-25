#include "lrm.h"
int main(){loadtrie();LM m;m.set("_eaiouynlrhtdgskwfmbpcvxzqj'-.♀2 ♂é");m.ctx={1,2,3,10,12,11,13};m.sh={0,0,0,1,3,5,7};m.cdiv=1/9.;m.up=[](LM::C&c,double g){double b=g<0;c.w*=1+g/(c.q+=b);};printf("%.3f\n",m.run());}
