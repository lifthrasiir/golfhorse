#include "gp.h"
vector<string>pn;VD p0={1,.1,1,1,1,.3,.5};
double kern(const P&a,const P&b,const double*c){double r=c[0]+c[5]*(a.L==b.L)+c[6]*(a.u==b.u);for(int q=0;q<4&&a.s[q]==b.s[q];q++){r+=c[1+q];if(a.s[q]<0)break;}return r;}
