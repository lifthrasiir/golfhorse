#include "gm.h"
#define J(e) [](double y,double A,double l,bool b)->double{return e;}
int main(){loadtrie();GM m;m.set("_iyeauokvnblcgdsrwhtfmpzqx.'é -2j♀♂");auto t=clock();double r=m.run();printf("%.3f %.1fms\n",r,(clock()-t)/1e3);
 for(double cu:{1.5,1.6,1.7,1.9,2.,2.2}){m.cu=cu;printf("cu%g %.2f\n",cu,m.run());}m.cu=1.8;for(int ms=2;ms<7;ms++){m.ms=ms;printf("ms%d %.2f\n",ms,m.run());}m.ms=4;
 auto js=m.js;double nd=0;auto n=[](double x){return x!=x?0:x;};
 struct V{const char*s;int len;GM::J f;};
 #define N(x) ((x)!=(x)?0:(x))
 vector<V> v={{"A-l/9",-1,J(A-l/9)},{"A-l*9",-1,J(A-l*9)},{"A-l",-3,J(A-l)},{"~l-A",-2,J(~(int)N(l)-A)},{"A/l",-3,J(A/l)},{"l*A",-3,J(l*A)},{"A/-l",-2,J(A/-l)},{"-A",-4,J(-A)},{"A*~l",-2,J(A*~(int)N(l))},{"A+l/9",-1,J(A+l/9)},{"A/~l",-2,J(A/~(int)N(l))},{"~A*l",-2,J(~(int)N(A)*l)},{"~A/l",-2,J(~(int)N(A)/l)},{"-l-A",-2,J(-l-A)},{"-l/A",-2,J(-l/A)},{"~l/A",-2,J(~(int)N(l)/A)},{"b-A",-3,J(b-A)},{"b-A-9",-1,J(b-A-9)},{"b-A*3",-1,J(b-A*3)},{"b/2-A",-1,J(b/2.-A)},{"~A",-4,J(~(int)N(A))},{"b/2+~A",0,J(b/2.+~(int)N(A))},{"-20-A",-1,J(-20-A)},{"A-20",-2,J(A-20)}};
 for(auto&q:v)for(int ng=0;ng<2;ng++){m.neg=ng;m.js=js;m.js[0]=q.f;m.lim=1e18;double x=m.run()+q.len-ng;if(x<r+14)printf("%-8s neg%d data+code %.2f (ref %.2f)\n",q.s,ng,x,r);}
 m.neg=0;m.js=js;puts("replace y ctx / drop");vector<V> w={{"b-y",1,J(b-y)},{"b/2-y",3,J(b/2.-y)},{"b+~y",2,J(b+~(int)N(y))},{"0",-1,J(0)},{"4",-1,J(4)},{"y",-1,J(y)},{"b",-1,J(b)},{"-b",0,J(-(double)b)},{"~b",0,J(~(int)b)},{"-1",0,J(-1)},{"5",-1,J(5)},{"~l/9",2,J(~(int)N(l)/9.)}};
 for(int k:{1,2,3,4,5})for(auto&q:w)for(int ng=0;ng<2;ng++){m.neg=ng;m.js=js;m.js[k]=q.f;int L=q.len;if(k==2||k==3||k==4)L++;double x=m.run()+L-ng;if(x<r+9)printf("slot%d:=%-6s neg%d %.2f\n",k,q.s,ng,x);}
 puts("add");for(auto&q:w)for(int ng=0;ng<2;ng++){m.neg=ng;m.js=js;m.js.push_back(q.f);double x=m.run()+q.len+3-ng;if(x<r+9)printf("+%s neg%d %.2f\n",q.s,ng,x);}
}
