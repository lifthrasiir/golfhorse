// fast/slow count pairs: extra 8 inputs from decayed cells, own weight sets
#include "../opt27/common.h"
#include "fit2.h"
string ORD = "oeiauyrlhntspgwcmdkfbvzxqj"; int ORDS[4] = {3,1,2,5};
struct C2 { double a=3,b=1,fa=3,fb=1; };
int main(int argc,char**argv){ load_words(); double dk=atof(argv[1]), P0=atof(argv[2]), inc=atof(argv[3]); int share=argc>4?atoi(argv[4]):0;
  unordered_map<string,C2> cnt; map<string,int> wid; DS ds;
  auto decs=gen(ORD,[](int l){return l<7?'1':'0';},"2");
  for(auto&d:decs){ string Ds=to_string(d.D); int ty=d.D==0?0:d.D<0?1:2; map<int,double> a; vector<C2*> up;
    for(int j:ORDS)for(int k=0;k<2;k++){const string&v=k?d.u:d.s; string ck=Ds+sl(v,j)+to_string(j); auto it=cnt.find(ck); if(it==cnt.end()){C2 c; c.fa=P0; c.fb=1; it=cnt.emplace(ck,c).first;} C2&c=it->second; up.push_back(&c);
      string wk=to_string(ty)+to_string(j)+(v<d.s?"1":"0")+((int)v.size()<=j?"1":"0");
      for(int f=0;f<2;f++){ string w2=wk+(f?(share?"F":"f"+to_string(ty)):""); if(f&&share==2) w2="F"+to_string(ty)+to_string(j);
        auto wi=wid.find(w2); int id; if(wi==wid.end()){id=wid.size();wid[w2]=id;} else id=wi->second;
        a[id]+= f? log(c.fa/c.fb) : log(c.a/c.b);} }
    for(auto*c:up){(d.b?c->b:c->a)+=6; c->fa*=dk; c->fb*=dk; (d.b?c->fb:c->fa)+=inc;}
    ds.rows.push_back(vector<pair<int,double>>(a.begin(),a.end())); ds.bits.push_back(d.b); ds.bias.push_back(0);}
  ds.nk=wid.size(); auto w=fit2(ds); double q=quant(ds,w,lev8());
  printf("dk %g P0 %g inc %g share %d K=%d cont %.2f q8 %.2f +side %.2f\n",dk,P0,inc,share,ds.nk,loss(ds,w),q,q+side(ds.nk));
}
