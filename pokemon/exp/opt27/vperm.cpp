// enumerate permutations of alphabet positions [a,b) and print ideal, lo
#include "ev27.h"
int main(int argc,char**argv){load_words();Evaluator E;E.m.alpha=utf8_chars(argv[1]);E.m.ctx=parse_ctx("u,2,0,1,~,-,3");E.m.digs=argc>4?argv[4]:"861757989";
int a=atoi(argv[2]),b=atoi(argv[3]);vector<int>p;for(int i=a;i<b;i++)p.push_back(i);auto base=E.m.alpha;
do{auto al=base;for(int i=a;i<b;i++)al[i]=base[p[i-a]];E.m.alpha=al;E.build_trie();double r=E.run();string s;for(auto&c:al)s+=c;printf("%.4f %.6f %s\n",r,E.lo,s.c_str());}while(next_permutation(p.begin(),p.end()));}
