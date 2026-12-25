import re
s=open('sa.cpp').read()
a=s.index('   for(int j=0;j<J;j++){long c=0;bool rt'); b=s.index('     int s=r.K>>HF')
names=re.findall(r'\{"([^"]+)",\d+\}',s[s.index('CX[]='):s.index('static const int NC')])
def cpp(n): return n.replace('~l','(-L1)').replace('A/9','A/9.').replace('b/2','b/2.')
new='''   double L1=l1>1?l1:1,A=y?r.A:NAN,Y=y?y:NAN;double bb=b==1;
   auto jv=[&](int f)->double{double y=Y,b=bb;switch(f){'''+''.join('case %d:return %s;'%(i,cpp(n).replace('~y','(-(rty+1))')) for i,n in enumerate(names))+'''}return 0;};
   for(int j=0;j<J;j++){int f=S.f[j];double v=jv(f);long c;if(v!=v)c=1;else c=lround(v*90)+20000;
     if(y&&v==v&&v>0){double st=trunc(y-v);if(st<y){int q=st<0?y+(int)st:(int)st;if(q<0)q=0;c+=(1L<<16)*r.o[y-q];}}
     if(S.kt)c+=(long)(j+1)<<48;
'''
new=new.replace('auto jv=','double rty=y;auto jv=')
s=s[:a]+new+s[b:]
s=s.replace('(unsigned long)c*64+(s+8)+1','((unsigned long)c<<6)+(s+8)+1')
s=s.replace('int K,l,L,A,b0,o1,o2,o3,o4,b;','int K,l,L,A,b0,b;int o[6];').replace('LB,o[1],o[2],o[3],o[4],bit});','LB,bit,{0,o[1],o[2],o[3],o[4],o[5]}});')
s=s.replace('int o[5];for(int j=0;j<5;j++){int st=y-j;if(st<0)st=max(0,y+st);','int o[6];for(int j=0;j<6;j++){int st=max(0,y-j);').replace('h%2000003+0','h%2000003+1')
s=s.replace('int uf,V;double','int uf,V,kt=1;double').replace('+UB[S.uf]+','+UB[S.uf]+2*S.kt+').replace('" V=%d uf','" kt=%d V=%d uf').replace('base=%.3g",S.V','base=%.3g",S.kt,S.V')
s=s.replace('S.q0=stod(arg','S.kt=stoi(arg(c,v,"kt","1"));S.q0=stod(arg',1)
s=s.replace('  else if(r<.93){Q.uf=g()%8;}','  else if(r<.925){Q.kt^=1;}\n  else if(r<.93){Q.uf=g()%8;}')
open('sa.cpp','w').write(s)
