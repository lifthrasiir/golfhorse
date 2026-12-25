// joint annealing over expression slots (and alphabet) with objective code bytes + ideal. args k=v
#include "m.h"
map<string,string> O;string g(const string&k,const string&d){return O.count(k)?O[k]:d;}
struct St{vector<string> cx;int ti;string i0,i1,W,U,cls,mk,ks;int form;bool neg,guard;vector<int> al;};
// form 0 t*=(r)**W 1 t=(t*r)**W 2 t=t**W*r 3 t*=W 4 t*=p**W/q
static bool simple(const string&s){if(s.empty())return false;if(isdigit(s[0])||s[0]=='.'){for(char c:s)if(!isdigit(c)&&c!='.')return false;return true;}return s.size()==1;}
static string par(const string&s){return simple(s)||s[0]=='('&&s.find(')')==s.size()-1?s:"("+s+")";}
static string sub(const string&s){string r;for(char c:s)r+=c=='p'?"c[0]":c=='q'?"c[1]":c=='r'?"c[0]/c[1]":string(1,c);return r;}
static bool has(const string&s,char c){return s.find(c)!=string::npos;}
static string code(const St&S,const string&al){string L;for(size_t i=0;i<S.cx.size();i++){if(i)L+=",";if((int)i==S.ti)L+="t=";L+=S.cx[i];}
 string W=sub(S.W),w;w=S.form==0?"t*=(c[0]/c[1])**"+par(W):S.form==1?"t=(t*c[0]/c[1])**"+par(W):S.form==2?"t=t**"+par(W)+"*c[0]/c[1]":S.form==3?"t*="+W:"t*=c[0]**"+par(W)+"/c[1]";
 bool ub=false;for(auto&x:S.cx)ub|=has(x,'b');ub|=has(S.ks,'b');bool k1=has(S.ks,'k')||has(S.W,'k')||has(S.i0,'k')||has(S.i1,'k');
 return "F=(H/*DATA*/,y,A,l,D=s=>["+L+"].map("+(k1?"(j,k)":"j")+"=>"+(S.guard?"j>y||(":"(")+"X>3e3?0:X=X*142+(h=-h/142|0||(F+0).charCodeAt(i++)),c=F[c=H.slice(y-j)+"+par(S.ks)+"+j]=F[c]||["+sub(S.i0)+","+sub(S.i1)+"],"+w+",c)).map("+(has(S.U,'k')?"(c,k)":"c")+"=>c[+b]"+(S.neg?"-=":"+=")+sub(S.U)+",b=X%++t<1,X=X*!b-X/t^-b)|b)=>D(l)&&!D("+S.mk+",l?F(H+\""+al+"\"[l],-~y,"+S.cls+"):console.log(H))||F(H,y,A,-~l);F(X=i="+(ub?"b=":"")+"h='')";}
static int len(const string&s){return s.size();}
mt19937 rg;static D U01(){return rg()/4294967296.;}static int ri(int n){return rg()%n;}
static string mut(string s,const char*vars){ // random token edit
 static const vector<string> ops={"+","-","*","/","%","**","|","&","^","<",">",">>","||"};auto atom=[&]()->string{D u=U01();if(u<.45)return string(1,vars[ri(strlen(vars))]);if(u<.7)return to_string(1+ri(9));if(u<.95)return "."+to_string(1+ri(9));return "1."+to_string(1+ri(9));};
 vector<string> t;for(size_t i=0;i<s.size();){size_t j=i;if(isdigit(s[i])||s[i]=='.'){while(j<s.size()&&(isdigit(s[j])||s[j]=='.'))j++;}else if((s[i]=='*'||s[i]=='>'||s[i]=='<'||s[i]=='|')&&s[i+1]==s[i])j+=2;else j++;t.push_back(s.substr(i,j-i));i=j;}
 int n=1+(U01()<.3);while(n--){D u=U01();int i=ri(t.size());if(u<.5){string&x=t[i];if(isdigit(x[0])||x[0]=='.'){D v=stod(x);if(U01()<.8){D st=x[0]=='.'||has(x,'.')?.1:1;if(x.size()>2&&x[0]=='.')st=.05;v+=(U01()<.5?-st:st);if(v<=0)return s;x=jsnum(round(v*100)/100,0,0);if(x.substr(0,2)=="0.")x=x.substr(1);}else x=atom();}else if(isalpha(x[0]))x=atom();else if(x!="("&&x!=")"&&x!="~"&&x!="!"&&x!="?"&&x!=":")x=ops[ri(ops.size())];}
  else if(u<.75){int k=i;while(k<(int)t.size()&&!(isalnum(t[k][0])||t[k][0]=='.'))k++;if(k<(int)t.size()){t.insert(t.begin()+k+1,atom());t.insert(t.begin()+k+1,ops[ri(ops.size())]);}}
  else if(u<.85){static const char*un[]={"~","!","-"};t.insert(t.begin()+i,un[ri(3)]);}
  else if(u<.9)t[i]=atom();
  else if(t.size()>1){t.erase(t.begin()+i);if(i<(int)t.size()&&t.size()>1&&U01()<.8)t.erase(t.begin()+i);}
  if(t.empty())return s;}
 string r;for(auto&x:t)r+=x;return r;}
int main(int c,char**v){for(int i=1;i<c;i++){string s=v[i];auto e=s.find('=');O[s.substr(0,e)]=s.substr(e+1);}rg.seed(stoi(g("seed","1")));Trie T;T.load();
 vector<string> pool;{ifstream f(g("pool","ctxpool.txt"));string l;while(getline(f,l))pool.push_back(l);}
 auto rd=[&](const char*f){vector<string> r;ifstream i(f);string l;while(getline(i,l))r.push_back(l);return r;};auto pI=rd("pi.txt"),pW=rd("pw.txt"),pU=rd("pu.txt"),pK=rd("pk.txt");D pp=stod(g("pp",".5"));auto pk=[&](vector<string>&p){return p[(int)(p.size()*pow(U01(),1.5))];};
 ifstream af("al2");string a0;getline(af,a0);a0=g("al",a0);St S;S.cx=split(g("cx","~l/9-A,~y,3,2,1,-y"),',');S.ti=stoi(g("ti","3"));S.i0=g("i0","2");S.i1=g("i1","2");S.W=g("W","p/q");S.U=g("U","b||1.8/t");S.neg=stoi(g("neg","0"));S.guard=stoi(g("guard","0"));S.cls=g("cls","3*A%9^l<7");S.mk=g("mk","~l>>4");S.ks=g("ks","s");S.form=stoi(g("form","3"));S.al=T.parse(a0);
 struct Rc{Rows R;Ids I;map<string,pair<vector<int>,vector<float>>> cx;string key;vector<int> al;};vector<unique_ptr<Rc>> rc;Eval E;E.mar=stod(g("mar","12"))*log(142.);Ex guard("j>y");int nx=0;
 auto eval=[&](St&S,D lim)->D{int cl=len(code(S,""))-4+35+5;/*DATA removed, alphabet: 35 chars, 5 extra utf8 bytes*/ string rk=S.cls+"|"+S.mk;Rc*r=0;for(auto&x:rc)if(x->key==rk&&x->al==S.al){r=x.get();break;}
  try{if(!r){Ex a(S.cls),b(S.mk);if(rc.size()<4){rc.push_back(make_unique<Rc>());r=rc.back().get();}else{r=rc[nx].get();nx=(nx+1)%4;}r->cx.clear();r->I.clear();r->key=rk;r->al=S.al;r->R.build(T,S.al,a,b);}
  vector<const int*> id;vector<const float*> J;if(r->cx.size()>250||r->I.m>250000){r->cx.clear();r->I.clear();}
  Ex kse(S.ks);int ki=-1;for(auto&x:S.cx){ki++;string kk=x+(S.guard?"g":"n")+S.ks;if(has(S.ks,'k'))kk+="#"+to_string(ki);auto it=r->cx.find(kk);if(it==r->cx.end()){Ex e(x);it=r->cx.emplace(kk,make_pair(vector<int>(),vector<float>())).first;r->I.ctx(r->R,e,S.guard?&guard:0,S.ks=="s"?0:&kse,ki,it->second.first,it->second.second);}id.push_back(it->second.first.data());J.push_back(it->second.second.data());}
  Spec P;P.i0=S.i0;P.i1=S.i1;P.T0=S.cx[S.ti];P.U=S.neg?"-("+S.U+")":S.U;P.W=S.form==0?"^"+S.W:S.form==1?"=(t*r)**"+par(S.W):S.form==2?"=t**"+par(S.W)+"*r":S.form==3?S.W=="p/q"?"^1":"=t*("+S.W+")":"=t*p**"+par(S.W)+"/q";if(S.form==4&&0)return 0;
  D x=E.run(r->R,r->I.m,id,J,P,lim-cl);if(x!=x)return 1e9;return x>=1e8?1e9:x+cl;}catch(...){return 1e9;}};
 auto show=[&](const St&S,D x){string a=T.str(S.al);string k=code(S,a);printf("%.3f\tcode=%zu\t",x,k.size()-4);for(size_t i=0;i<S.cx.size();i++)printf("%s%s%s",i?",":"",(int)i==S.ti?"t=":"",S.cx[i].c_str());printf("\t[%s,%s]\tf%d W=%s\tU%s%s\tcls=%s mk=%s ks=%s g%d\t%s\n",S.i0.c_str(),S.i1.c_str(),S.form,S.W.c_str(),S.neg?"-=":"+=",S.U.c_str(),S.cls.c_str(),S.mk.c_str(),S.ks.c_str(),S.guard,a.c_str());fflush(stdout);};
 D pa=stod(g("pa","0"));bool sl=stoi(g("slots","1"));auto rtr=[&](St&S){E.rec=true;E.bz.clear();D x=eval(S,1e8);E.rec=false;return x;};D cur=rtr(S),best=cur;St bs=S;printf("start ");show(S,cur);if(stoi(g("one","0"))){puts(code(S,T.str(S.al)).c_str());return 0;}
 D secs=stod(g("secs","60")),T0=stod(g("T","1")),T1=stod(g("T1",".1"));auto t0=chrono::steady_clock::now();long n=0,acc=0,ev=0,hit=0;unordered_map<string,D> seen;string cc;D last=0;
 for(;;n++){D el=chrono::duration<double>(chrono::steady_clock::now()-t0).count()/secs;if(el>1)break;D Tm=T0*pow(T1/T0,el);St N=S;
  int reps=1+(U01()<.25)+(U01()<.1);bool isal=false;if(U01()<pa||!sl){isal=true;int a=1+ri(34),b=U01()<.7?a+ri(9)-4:1+ri(34);if(b<1||b>34||a==b)continue;if(U01()<.5)swap(N.al[a],N.al[b]);else{int t=N.al[a];N.al.erase(N.al.begin()+a);N.al.insert(N.al.begin()+b,t);}}
  else while(reps--){D u=U01();int K=N.cx.size();
   if(u<.3){int i=ri(K);if(i==N.ti){if(U01()<.5)N.cx[i]=mut(N.cx[i],"1");else{static const char*tt[]={"1","2","3","4","1.5","2.5","1.2","1.8","2.2","3.5"};N.cx[i]=tt[ri(10)];}if(!simple(N.cx[i])||isalpha(N.cx[i][0]))continue;}else N.cx[i]=U01()<.5?pool[ri(pool.size())]:mut(N.cx[i],"yAlyAb");}
   else if(u<.42){int a=ri(K),b=ri(K);auto x=N.cx[a];bool ist=a==N.ti;N.cx.erase(N.cx.begin()+a);if(!ist&&a<N.ti)N.ti--;N.cx.insert(N.cx.begin()+b,x);if(ist)N.ti=b;else if(b<=N.ti)N.ti++;}
   else if(u<.45&&K<10){int b=ri(K+1);N.cx.insert(N.cx.begin()+b,pool[ri(pool.size())]);if(b<=N.ti)N.ti++;}
   else if(u<.48&&K>4){int b=ri(K);if(b==N.ti)continue;N.cx.erase(N.cx.begin()+b);if(b<N.ti)N.ti--;}
   else if(u<.5){N.ks=U01()<.15?"s":U01()<pp?pk(pK):mut(N.ks,"sskjbyA");if(!has(N.ks,'s'))continue;}else if(u<.6)N.i0=U01()<pp?pk(pI):mut(N.i0,"jjtksy");else if(u<.72)N.i1=U01()<pp?pk(pI):mut(N.i1,"jjtksy");
   else if(u<.86)N.W=N.form<3&&U01()<pp?pk(pW):mut(N.W,N.form==3?"kjtpqr":"kjkjtspqry");else if(u<.95)N.U=U01()<pp?pk(pU):mut(N.U,"btbtskpqyr");
   else if(u<.96)N.neg^=1;else if(u<.965)N.guard^=1;else if(u<.98)N.form=ri(5);else if(u<.99)N.mk=mut(N.mk,"lAy");else N.cls=mut(N.cls,"Aly");}
  D lim=cur+Tm*-log(U01()+1e-300);string ck=code(N,isal||pa>0?T.str(N.al):"");if(ck==cc)continue;auto ci=seen.find(ck);D x;if(ci!=seen.end()){hit++;if(ci->second>=lim)continue;}ev++;x=eval(N,lim);seen[ck]=x>=1e8?1e9:x;if(seen.size()>300000)seen.clear();if(x<lim){cc=ck;S=N;cur=x;acc++;if(x<best-1e-6){best=x;bs=N;}E.bz=E.b2;}
  D now=el*secs;if(now-last>stod(g("log","30"))){last=now;printf("%.0fs n=%ld ev=%ld T=%.2f cur=%.2f best ",now,n,ev,Tm,cur);show(bs,best);printf(" cur ");show(S,cur);}}
 E.bz.clear();printf("END n=%ld ",n);show(bs,best);puts(code(bs,T.str(bs.al)).c_str());}
