#include "../opt27/common.h"
#include "fit2.h"
int ORDS[4]={3,1,2,5}; string ORD="oeiauyrlhntspgwcmdkfbvzxqj";
struct C2{double a,b,inc;};
double PA[8],PB[8],INC[8]; // per (order idx*2+stream)
double run(){ unordered_map<string,C2> cnt; map<string,int> wid; DS ds;
  auto decs=gen(ORD,[](int l){return l<7?'1':'0';},"2");
  for(auto&d:decs){string Ds=to_string(d.D);int ty=d.D==0?0:d.D<0?1:2;map<int,double>a;vector<C2*>up;int q=0;
    for(int oi=0;oi<4;oi++)for(int k=0;k<2;k++,q++){int j=ORDS[oi];const string&v=k?d.u:d.s;string ck=Ds+sl(v,j)+to_string(j);
      auto it=cnt.find(ck); if(it==cnt.end()) it=cnt.emplace(ck,C2{PA[q],PB[q],INC[q]}).first; up.push_back(&it->second);
      string wk=to_string(ty)+to_string(j)+(v<d.s?"1":"0")+((int)v.size()<=j?"1":"0"); auto wi=wid.find(wk);int id;if(wi==wid.end()){id=wid.size();wid[wk]=id;}else id=wi->second;
      a[id]+=log(it->second.a/it->second.b);}
    for(auto*c:up)(d.b?c->b:c->a)+=c->inc;
    ds.rows.push_back(vector<pair<int,double>>(a.begin(),a.end()));ds.bits.push_back(d.b);ds.bias.push_back(0);}
  ds.nk=wid.size(); auto w=fit2(ds); return quant(ds,w,lev8());}
int main(){load_words(); for(int q=0;q<8;q++){PA[q]=3;PB[q]=1;INC[q]=6;} double best=run(); printf("base %.2f\n",best);
  // coordinate search on INC per order/stream
  for(int pass=0;pass<2;pass++) for(int q=0;q<8;q++){ for(double f:{.5,.7,1.4,2.}){ double o=INC[q]; INC[q]=o*f; double r=run(); if(r<best-.05){best=r;printf("INC[%d]=%g -> %.2f\n",q,INC[q],r);fflush(stdout);} else INC[q]=o; } }
  for(int q=0;q<8;q++)printf("%g ",INC[q]); printf("\n");
}
