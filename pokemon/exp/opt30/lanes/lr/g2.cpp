#include "gp.h"
// 0 bias,1 scale, 2..5 a_q, 6 class partial, 7 aL, 8 L decay, 9 au, 10 additive suffix2, 11 aPrev , 12 anywhere-letter
vector<string>pn;VD p0={2,.3, 1,1,.5,.3, .1, .5,1, .5, .5,.1,.1};
double kern(const P&a,const P&b,const double*c){double r=c[1];for(int q=0;q<4;q++){bool e=a.s[q]==b.s[q];double m=e?1:(a.s[q]>=0&&b.s[q]>=0&&(a.s[q]<7)==(b.s[q]<7))?c[6]:0;r*=1+c[2+q]*m;}
 r*=1+c[7]*exp(-abs(a.L-b.L)*c[8]);r*=1+c[9]*(a.u==b.u);r*=1+c[11]*((a.prev<0)==(b.prev<0));
 r+=c[0];if(a.s[0]==b.s[0]&&a.s[1]==b.s[1])r+=c[10];
 if(c[12]){double w=0;for(int i=0;i<4;i++)for(int j=0;j<4;j++)w+=a.s[i]>=0&&a.s[i]==b.s[j];r+=c[12]*w;}
 return r;}
