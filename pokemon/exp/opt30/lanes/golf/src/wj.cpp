// stdin: len expr w[24] for j list ; prints ideal; total = len+ideal
#include "m.h"
int main(int c,char**v){loadtrie();M m;double cutoff=atof(v[1]);static const int J[24]={0,1,2,3,-1,-2,-3,-4,-5,-6,-7,-8,-9,-10,-11,-12,-13,-14,-15,-16,-17,-18,-19,-20};string ln;vector<tuple<double,double,string>> R;long n=0;double best=1e9;
 while(getline(cin,ln)){stringstream ss(ln);string a,e;getline(ss,a,'\t');getline(ss,e,'\t');double w[24];for(auto&x:w)ss>>x;double tb[201]={};for(int k=0;k<24;k++)tb[J[k]+100]=w[k];m.wf=[&](int j,int,int){return tb[j+100];};m.prep();m.lim=(cutoff-stoi(a))*log(142.);double x=m.run();n++;if(m.bits>m.lim)continue;R.push_back({x+stoi(a),x,e});}
 sort(R.begin(),R.end());fprintf(stderr,"%ld\n",n);for(size_t i=0;i<R.size()&&i<40;i++)printf("%.2f %.2f %s\n",get<0>(R[i]),get<1>(R[i]),get<2>(R[i]).c_str());}
