#include "m.h"
int main(){setbuf(stdout,0);loadw("_eayiuovnlksbcgdrwhtjfxpéqz' .2-m♂♀");auto init=[](int y,D&a,D&b){a=y?2.7-0:1.7;if(!y)a=1.7;b=2;};
 auto mk=[](int mode){return [mode](int y,D A,bool Au,int l,int i,D&j,int&from)->int{D N=NAN;D Ad=Au?N:A;switch(i){case 0:j=3;break;case 1:j=y?-y:N;break;case 2:switch(mode){case 0:j=(-l-1)/8.-Ad;break;case 1:j=-l-1-Ad;break;case 2:j=(-l-1)*9-Ad;break;case 3:j=(-l-1)*8-Ad;break;case 4:j=(-l-1)*7-Ad;break;case 5:j=(-l-1)/9.-Ad;break;case 6:j=(-l-1)/7.-Ad;break;}break;case 3:j=y?-y-1:-1;break;case 4:j=1;break;case 5:j=2;break;default:return -1;}
   if(y&&j>y)return 0;if(!y)from=0;else if(j>0)from=y-(int)j;else if(mode==0||mode==9)from=y;else{D k=-j;from=k!=k?0:(int)min(k,99.);}if(from>y)from=y;return 1;};};
 auto r0=[](D A,bool u,int l)->D{return (u?0:I32(fmod(3*A,9)))^(l<7);};
 for(int m=0;m<7;m++)printf("mode %d %.2f\n",m,eval(mk(m),r0,init));
 struct Q{D v;int m,x,y,c,th;};vector<Q>r;
 for(int m=1;m<5;m++)for(int x=2;x<(m==1?100:10);x++)for(int y=5;y<100;y+=(m==1&&x>9?3:1)){if(clock()>95e6)continue;if(x>9&&y>9&&m>1)continue;D v=eval(mk(m),[x,y](D A,bool u,int l)->D{return (u?0:I32(fmod(x*A,y)))^(l<7);},init);int c=339-1-(m==1?2:0)+(x>9)+(y>9);r.push_back({v+c,m,x,y,c,7});}
 sort(r.begin(),r.end(),[](const Q&a,const Q&b){return a.v<b.v;});for(int i=0;i<25;i++)printf("%.2f m%d %d*A%%%d code %d\n",r[i].v,r[i].m,r[i].x,r[i].y,r[i].c);}
