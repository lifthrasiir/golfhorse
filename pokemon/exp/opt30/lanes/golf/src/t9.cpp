#include "m9.h"
int main(){loadtrie();M m;auto t=clock();double x=m.run();printf("%.3f %.1f ms trie %zu\n",x,(clock()-t)/1000.,TR.size());

 vector<int> c={0,2,102,100,1,101,3};vector<int> p={0,1,2,3,4,5,6};double best=1e9;sort(p.begin(),p.end());do{if(p[0]!=0)continue;for(int k=0;k<7;k++)m.ctx[k]=c[p[k]];m.lim=best<1e8?(best+1)*log(142.):1e18;double x=m.run();if(m.bits<m.lim&&x<best+.5){printf("%.2f ",x);for(int q:p)printf("%d ",c[q]);puts("");best=min(best,x);}}while(next_permutation(p.begin(),p.end()));}
