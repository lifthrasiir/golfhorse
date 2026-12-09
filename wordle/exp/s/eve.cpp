#include "core.h"
int main(int argc,char**argv){ NTH=8; load_words(); string Y; State st=load_state(argv[1],Y); if(getenv("YOV")) Y=getenv("YOV"); build_decisions(Y);
  double v=eval_state(st); printf("N_DEC %d data %.3f (cnt %.1f let %.1f) obj %.3f\n",N_DEC,v,ESP_CNT,ESP_LET,v+st.tp()); }
