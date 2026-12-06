#include "ev27.h"
int main(int argc,char**argv){load_words();Evaluator E;E.m.alpha=utf8_chars(argc>1?argv[1]:"_oyiaeulrhntdsbkpfgmcwzxvqjé'.-♂ 2♀");E.m.ctx=parse_ctx("u,2,0,1,~,-,3");E.m.digs="861757989";E.build_trie();
E.stats=true;double r=E.run();printf("ideal %.3f\n",r);const char*nm[3]={"L","M","E"};
for(int k=0;k<3;k++){printf("%s n=%ld bytes=%.1f |",nm[k],E.kindN[k],E.kindBits[k]/log2(142));for(int d=0;d<14;d++)printf(" %.0f",E.depthBits[k][d]/log2(142));printf("\n");}
for(int k=0;k<35;k++)printf("%s:%ld/%.0f ",E.m.alpha[k].c_str(),E.symN[k],E.symBits[k]/log2(142));printf("\n");}
