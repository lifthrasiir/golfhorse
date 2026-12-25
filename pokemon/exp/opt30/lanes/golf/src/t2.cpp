#include "m.h"
int main(){loadtrie();M m;for(int ms:{0,1,2,3,4,6}){m.ms=ms;printf("ms %d %.2f\n",ms,m.run());}m.ms=3;
 auto wl=[&](vector<int> c,vector<double> w,const char*n){m.ctx=c;m.w=w;printf("%s %.2f\n",n,m.run());};auto f=[](vector<double> k){for(auto&x:k)x=pow(x,.2)-.8;return k;};
 wl({2,102,100,1,101,3},{.4,.4,.4,.4,.4,.4},"no0 .4");wl({2,102,100,1,101,3},{.3,.3,.3,.3,.3,.3},"no0 .3");
 wl({0,2,102,100,1,101,3},f({0,1,2,3,4,5,6}),"base");
 for(int b=1;b<=12;b++){m.jv=[=](int A){return A-b;};printf("A-%d %.2f\n",b,m.run());}
}
