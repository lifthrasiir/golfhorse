#include "m2.h"
int main(int c,char**v){setbuf(stdout,0);string al=c>4?v[4]:"_eayiuovnlksbcgdrwhtjfxpéqz' .2-m♂♀";int sec=atoi(v[1]);mt19937 R(atoi(v[2]));D T0=atof(v[3]);auto a=u8(al);
 struct P{int m,x,y,th;D i,b;}p={7,3,9,7,2.7,2};
 auto ev=[&](const vector<string>&a,const P&p){string s;for(auto&q:a)s+=q;tr.clear();loadw(s.c_str());
  return eval([&](int y,D A,bool Au,int l,int i,D&j,int&from)->int{D N=NAN,Ad=Au?N:A;switch(i){case 0:j=3;break;case 1:j=y?-y:N;break;case 2:if(p.m<0){j=l?Ad+p.m*l:N;break;}j=p.m?(-l-1)*(D)p.m-Ad:(-l-1)/8.-Ad;break;case 3:j=-y-1;break;case 4:j=1;break;case 5:j=2;break;default:return -1;}
   if(y&&j>y)return 0;if(!y)from=0;else if(j>0)from=y-(int)j;else if(!p.m)from=y;else{D k=-j;from=k!=k?0:(int)min(k,99.);}if(from>y)from=y;return 1;},
   [&](D A,bool u,int l)->D{return (u?0:I32(fmod(p.x*A,p.y)))^(l<p.th);},[&](int y,auto&a,auto&b){a=y?p.i:p.i-1;b=p.b;})+(p.x>9)+(p.y>9)-(p.m<0);};
 if(c>5)p.m=atoi(v[5]);D cur=ev(a,p),best=cur;printf("start %.2f\n",cur);time_t t0=time(0);int n=0;uniform_real_distribution<D>u(0,1);
 while(time(0)-t0<sec){auto b=a;P q=p;int k=R()%20;D T=T0*(1-(time(0)-t0)/(D)sec)+.01;
  if(k<9){int i=1+R()%(NL-1),j=max(1,min(NL-1,i+(int)(R()%9)-4));swap(b[i],b[j]);}else if(k<16){int i=1+R()%(NL-1),j=1+R()%(NL-1);string s=b[i];b.erase(b.begin()+i);b.insert(b.begin()+j,s);}
  else if(k==16)q.i=1.9+.1*(R()%11);else if(k==17)q.m=-5-(int)(R()%5);else if(k==18){q.x=2+R()%8;q.y=5+R()%30;}else q.th=5+R()%6;
  D e=ev(b,q);n++;if(e<cur||u(R)<exp((cur-e)/T)){cur=e;a=b;p=q;}
  if(cur<best-.005){best=cur;string s;for(auto&z:a)s+=z;printf("%.3f \"%s\" m%d %d*A%%%d l<%d init %.1f n%d %lds\n",best,s.c_str(),p.m,p.x,p.y,p.th,p.i,n,time(0)-t0);}}
 printf("evals %d\n",n);}
