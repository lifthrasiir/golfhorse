#include "m.h"
int main(){loadtrie();M m;auto t=clock();double x=m.run();printf("%.3f %.1f ms trie %zu\n",x,(clock()-t)/1000.,TR.size());
 auto show=[&](const char*n){m.prep();printf("%-20s %.3f\n",n,m.run());};
 m.wf=[](int j,int k,int){return .4-!j;};show(".4-!j");
 for(double a=.3;a<.6;a+=.05)for(double b=.8;b<1.5;b+=.1){m.wf=[=](int j,int k,int){return j?a:a-b;};m.prep();printf("%.2f %.1f %.2f | ",a,b,m.run());}puts("");
}
