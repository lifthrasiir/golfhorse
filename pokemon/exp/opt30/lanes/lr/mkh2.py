import re
s=open('sp.cpp').read()
s=s.replace('float','double').replace('1e30f','1e30').replace('.1f','.1')
s=s.replace('static double score(','static int NL=1<<30;static bool TRC=false;static vector<pair<double,int>> TR;static double score(',1)
s=s.replace('double P=1/t;','double P=1/t;if(TRC){TR.push_back({t,r.b});if((int)TR.size()>=NL)return 0;}',1)
hd='''
typedef long long ll;static double TH=4e3;static string HS="(?/*";static string HD;static bool ANY=true;static int HI;
static bool headok(const St&S){TRC=true;NL=90;TR.clear();double z=score(S);TRC=false;NL=1<<30;if(z>1e8)return false;int J=S.f.size();bool ok=false;static const char*hs[]={"(?/*","(?,?/*","(?,?,?/*"};static const double th[]={4e3,3e3,5e3,2e3,6e3,8e3,7e3,9e3,1e4,2e4};for(int hq=0;hq<(ANY?3:1)&&!ok;hq++)for(int tq=0;tq<(ANY?10:1)&&!ok;tq++){if(ANY)HS=hs[hq],TH=th[tq];
 function<void(int,double,int,int,string)> rec=[&](int i,double X,int rr,int k,string got){for(;;){if(ok||i>=(int)TR.size()-1)return;if(rr<J&&X<=TH){if(k==(int)HS.size()){ok=true;HD=got;HI=i;return;}
   if(HS[k]!='?'){X=X*142+(unsigned char)HS[k];got+=HS[k];k++;rr++;continue;}for(char ch:string("$ABCDEGHIJKLMNOPQRSTUVWXYZ_abcdefghijklmnopqrstuvwxyz"))if(got.find(ch)==string::npos)rec(i,X*142+(unsigned char)ch,rr+1,k+1,got+ch);return;}
  if(X>2147483647)return;double t=TR[i].first,q=floor(X/t),e=X-q*t;if((e<1)!=(bool)TR[i].second)return;X=TR[i].second?q-1:X-q-1;if(X<0)return;i++;rr=0;}};rec(0,0,0,0,"");}return ok;}
'''
s=s.replace('static int bytes(',hd+'static int bytes(',1)
# search start then constrain
s=s.replace('St best=S;double bc=cur;long it=0','''TH=stod(arg(c,v,"TH","4e3"));HS=arg(c,v,"hs","(?/*");double slack=stod(arg(c,v,"slack","8"));{St B0=S;double c0=cur;long tr=0;auto rnd=[&](St&Q){int n=Q.p.size();int a=1+g()%(n-1),b=g()%3?a+(int)(g()%9)-4:1+g()%(n-1);if(b<1||b>=n||a==b)return;if(g()&1)swap(Q.p[a],Q.p[b]);else{int x=Q.p[a];Q.p.erase(Q.p.begin()+a);Q.p.insert(Q.p.begin()+b,x);}};for(;;){if(el()>TL*.8){printf("nohead %ld\\n",tr);return 1;}St Q=B0;int k=tr?1+g()%9:0;for(int q=0;q<k;q++)rnd(Q);if(tr&&g()%4==0){static const char*tt[]={"3","2"};Q.ti=1+g()%2;}if(tr&&g()%4==0){int a=g()%Q.f.size(),b=g()%Q.f.size();swap(Q.f[a],Q.f[b]);}tr++;if(!headok(Q))continue;double k2=bytes(Q),y=score(Q)+k2;if(y>c0+slack)continue;S=Q;cur=y;printf("head %s after %ld tries %.1fs: %.2f\\n",HD.c_str(),tr,el(),cur);break;}}
 St best=S;double bc=cur;long it=0''')
s=s.replace('double k=bytes(Q),lim=','if(!headok(Q))continue;double k=bytes(Q),lim=')
s=s.replace('printf("FINAL %.2f','headok(best);printf("HEAD %s TH=%g dec=%d\\n",HD.c_str(),TH,HI);printf("FINAL %.2f')
open('hp.cpp','w').write(s)
