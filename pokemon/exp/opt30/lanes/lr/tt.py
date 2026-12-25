s=open('/home/user/w/lr/sn.cpp').read()
i=s.index('if(TL==0)return 0;')
s=s[:i]+'''{auto a=chrono::steady_clock::now();for(int i=0;i<200;i++)build(S);auto b=chrono::steady_clock::now();for(int i=0;i<200;i++)score(S);auto c2=chrono::steady_clock::now();printf("build %.3fms score %.3fms\\n",chrono::duration<double>(b-a).count()*5,chrono::duration<double>(c2-b).count()*5);return 0;}'''+s[i:]
open('/home/user/w/lr/tt.cpp','w').write(s)
