#include "sim.h"
// dual L2 logistic: features list with variances
int main(int c,char**v){
  string al=arg(c,v,"al","_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2");
  auto D=load(al);int N=D.size();
  string fs=arg(c,v,"f","B1,0:1,1:1,2:1,3:1,L:1,u:1");int passes=stoi(arg(c,v,"p","1"));double damp=stod(arg(c,v,"d","1"));
  int per=stoi(arg(c,v,"per","1"));// replay per: 1 = per decision,2 = per node
  vector<pair<string,double>>F;{stringstream ss(fs);string t;while(getline(ss,t,',')){auto p=t.find(':');if(p==string::npos)F.push_back({t.substr(0,1),stod(t.substr(1))});else F.push_back({t.substr(0,p),stod(t.substr(p+1))});}}
  int J=F.size();vector<int>id(N*J);unordered_map<string,int>M;
  for(int i=0;i<N;i++)for(int j=0;j<J;j++){auto&d=D[i];string k=to_string(j)+"|"+to_string(d.K)+"|";const string&n=F[j].first;int S=d.s.size();
    auto g=[&](int q){return q<=S?d.s[S-q]:-1;};
    if(isdigit(n[0])){int o=n[0]-'0';for(int q=1;q<=min(o,S);q++)k+=to_string(g(q))+",";if(n.size()>1&&n[1]=='u')k+="u"+to_string(d.u);if(n.size()>1&&n[1]=='$'&&S<o)k+="$";}
    else if(n=="L")k+=to_string(d.L);else if(n=="u")k+=to_string(d.u);else if(n=="M")k+=to_string(min(d.L,1));
    else if(n=="s2")k+=to_string(g(2));else if(n=="s3")k+=to_string(g(3));else if(n=="f")k+=S?to_string(d.s[0]):"";
    else if(n=="p")k+=to_string(d.prev);else if(n=="G")k=to_string(j)+"|"+(d.K<0?"M":"L");else if(n=="H")k=to_string(j)+"|"+(d.K<0?"M":"L")+to_string(d.L);else if(n=="P")k+=d.prev<0?"0":"1";
    else if(n=="Lu")k+=to_string(d.L*4+d.u);
    else if(n=="L1")k+=to_string(d.L*100+g(1));
    else if(n=="v3"||n=="v4"){int o=n[1]-'0';for(int q=1;q<=o;q++)k+=q>S?"$":g(q)<7?"1":"0";}
    else if(n=="1v"){k+=to_string(g(1));for(int q=2;q<=3;q++)k+=q>S?"$":g(q)<7?"1":"0";}
    else if(n=="13"){k+=to_string(g(1))+","+to_string(g(3));}
    else if(n=="B"){}
    else {fprintf(stderr,"bad %s\n",n.c_str());return 1;}
    id[i*J+j]=M.emplace(k,M.size()).first->second;}
  int W=M.size();vector<double>w(W,0),al_(N,0);vector<double>C(J);for(int j=0;j<J;j++)C[j]=F[j].second;
  double q=0;for(double x:C)q+=x;
  double tot=0,ek=0,mk=0;long upd=0;
  auto t0=clock();
  auto tr=[&](int i){int*p=&id[i*J];double t=0;for(int j=0;j<J;j++)t+=w[p[j]];double s=1/(1+exp(-t));double g=(D[i].b-s)-al_[i];g*=damp/(1+q*.25*1);al_[i]+=g;for(int j=0;j<J;j++)w[p[j]]+=C[j]*g;};
  for(int i=0;i<N;i++){int*p=&id[i*J];double t=0;for(int j=0;j<J;j++)t+=w[p[j]];double s=1/(1+exp(-t));double co=-log2(D[i].b?s:1-s);tot+=co;if(D[i].K==0)ek+=co;if(D[i].K<0)mk+=co;
    tr(i);
    if(per==1||(D[i].b&&per==2)||(per==3&&D[i].K==0))for(int z=0;z<passes;z++)for(int k=i;k>=0;k--)tr(k);
  }
  printf("N=%d W=%d bytes=%.2f E=%.1f M=%.1f t=%.1fs\n",N,W,tot/log2(142)*1,ek/log2(142),mk/log2(142),(clock()-t0)/1e6);
}
