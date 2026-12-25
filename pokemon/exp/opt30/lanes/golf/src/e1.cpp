#include "em.h"
int main(){loadtrie();EM m;m.set("_eyaiuonklswdrbchtgfvmpzxjqé .-♀♂2'");auto t=clock();printf("%.3f %.1fms\n",m.run(),(clock()-t)/1e3);for(int neg=0;neg<2;neg++)for(int cm=0;cm<2;cm++)for(double d:{5.,6.,7.,8.,9.,40.,99.}){m.neg=neg;m.cm=cm;m.cdiv=d;printf("neg%d cm%d %g %.2f\n",neg,cm,d,m.run());}}
