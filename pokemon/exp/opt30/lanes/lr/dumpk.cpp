#include "../sim.h"
int main(){auto D=load("_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2");map<int,int>n;for(auto&d:D)n[d.K]++;vector<double>o,q;for(auto&d:D)o.push_back(d.K),q.push_back(n[d.K]);ofstream f("K.bin",ios::binary);f.write((char*)o.data(),8*o.size());ofstream g("nK.bin",ios::binary);g.write((char*)q.data(),8*o.size());}
