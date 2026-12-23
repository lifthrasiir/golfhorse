#include <array>
#include "fast.h"
int main(int c,char**v){string form=c>1?v[1]:"pow";static Fast f;vector<string>sy;initf(f,sy);string al="_yoiaeulrngtdsbkhpfmcwzvxqjé- .♀'2♂";setal(f,sy,al);int a0[35];memcpy(a0,f.al,sizeof a0);
 double tl=.35461,th=.3560;
 // ctx orders by cost
 vector<pair<double,vector<int>>>co;vector<int>p={100,-1,1,2,3,101,102};p={1,2,3,100,101,102};auto setw=[&](){f.w.resize(7);for(int k=0;k<7;k++)f.w[k]=form=="pow"?pow(k,.2)-.8:k?k/8.:-.7;};setw();
 do{f.ctx={0};f.ctx.insert(f.ctx.end(),p.begin(),p.end());co.push_back({f.run(),f.ctx});}while(next_permutation(p.begin(),p.end()));sort(co.begin(),co.end());
 for(int i=0;i<5;i++){printf("%.2f",co[i].first);for(int x:co[i].second)printf(" %d",x);puts("");}
 vector<array<int,6>>vp;array<int,6>q;for(int i=0;i<6;i++)q[i]=a0[i+1];sort(q.begin(),q.end());do vp.push_back(q);while(next_permutation(q.begin(),q.end()));
 vector<pair<double,string>>res;int tot=0;
 for(size_t ci=0;ci<co.size()&&co[ci].first<co[0].first+3;ci++){f.ctx=co[ci].second;for(auto&q:vp){memcpy(f.al,a0,sizeof a0);for(int i=0;i<6;i++)f.al[i+1]=q[i];f.lim=70;f.run();if(f.lo<tl||f.lo>th)continue;f.lim=1<<30;double x=f.run();tot++;string s;for(int t:f.ctx)s+=t==100?"u,":t==101?"-,":t==102?"~,":to_string(t)+",";char b[40];snprintf(b,40," v=%.5f ",f.lo);res.push_back({x,s+b+getal(f,sy)});}}
 sort(res.begin(),res.end());printf("tot %d\n",tot);for(size_t i=0;i<res.size()&&i<8;i++)printf("%.3f %s\n",res[i].first,res[i].second.c_str());}
