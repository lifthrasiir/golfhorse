// w.cpp: generic walker/kernel/context evaluator with convex weight fit.
// args: order=bfs|dfs kern=2 ctx=s0,s1,s2,s3,L,L1,a2.. key=kind|... ms=3 vT=7 p0 p1 i0 i1
#include "../opt27/ev27.h"
#include <map>
#include <iostream>
#include <deque>
map<string,string> A; string g(const string&k,const string&d){return A.count(k)?A[k]:d;}
struct Cell{double a,b;};
struct Row{int n;int w[14];double x[14];int b;};
vector<string> al; vector<TNode> tr;
vector<string> ctx; bool bfs; double kern,p0,p1,i0,i1; int ms,vT,skip; string wk; int pr;
vector<Row> rows; unordered_map<string,Cell> cells; map<string,int> wid; vector<string> wname;
vector<double> zs;
struct St{int node,L;vector<int> p;string a;};
string suf(const vector<int>&p,int j){string r;int n=p.size();for(int i=max(0,n-j);i<n;i++)r+=char('A'+p[i]);return r;}
int dec(const St&s,int K,int b){
  double z=bfs?pow(kern,s.L):pow(stod(g("dk","1")),s.L)*exp(stod(g("tk","0"))*rows.size()/20000.); double zp=stoi(g("zp","1"))?z:1;
  Row r;r.n=0;r.b=b;Cell*cs[14];int kind=K>0?0:K<0?1:2;
  for(size_t i=0;i<ctx.size();i++){const string&c=ctx[i];string key;int j=c.size()>1?atoi(c.c_str()+1):0;int sh=0;
    if(c[0]=='s'){ if(skip&&j>s.L)continue; sh=j>s.L; key="s"+c.substr(1)+suf(s.p,j);}
    else if(c[0]=='a'){ sh=j>s.L; key="a"+c.substr(1)+(int(s.a.size())>j?s.a.substr(s.a.size()-j):s.a);}
    else if(c[0]=='A'){ key="A"+c.substr(1)+(s.L>=j?s.a.substr(s.a.size()-j):string("-")+s.a);}
    else if(c[0]=='L'){ key="L"+to_string(s.L+j);}
    else if(c[0]=='x'){ key="x"+c.substr(1)+to_string(s.L)+suf(s.p,j);}
    else if(c[0]=='f'){ key="f"+(s.p.empty()?string(""):string(1,'A'+s.p[0]));}
    else if(c[0]=='k'){ key="k"+c.substr(1)+(s.L>=j+1?string(1,'A'+s.p[s.p.size()-1-j]):string("-"));} // skip ctx
    else if(c[0]=='m'){ key="m"+c.substr(1)+suf(s.p,1)+(int(s.a.size())>j?s.a.substr(s.a.size()-j):s.a);}
    key+="|"+to_string(K);
    auto it=cells.find(key); if(it==cells.end()) it=cells.emplace(key,Cell{p0*zp,p1*zp}).first;
    cs[r.n]=&it->second;
    string w; if(wk=="kind")w=to_string(kind); else if(wk=="M")w=to_string(kind==1); else w="";
    if(g("sh","0")=="1")w+=sh?"!":"";
    w+="/"+c; auto wi=wid.find(w); if(wi==wid.end()){wi=wid.emplace(w,wname.size()).first;wname.push_back(w);}
    r.w[r.n]=wi->second; r.x[r.n]=log(it->second.a/it->second.b); r.n++;
  }
  for(int i=0;i<r.n;i++) if(b)cs[i]->b+=i1*z; else cs[i]->a+=i0*z;
  rows.push_back(r); return b;
}
deque<St> Q;
void walk(const St&s){
  for(int l=0;;l++){int b=l?tr[s.node].child[l]>=0:tr[s.node].word;
    if(dec(s,l,b)){ if(l){St n=s;n.node=tr[s.node].child[l];n.L++;n.p.push_back(l);n.a+=l<vT?'1':'0'; if(bfs)Q.push_back(n);else walk(n);}
      int m=0;for(int c=l+1;c<35;c++)if(tr[s.node].child[c]>=0){m=1;break;}
      if(!dec(s,~l>>ms,m))break;}}
}
double fit(vector<double>&w){int K=wname.size(),N=rows.size();double prev=1e18,lam=1e-3;w.assign(K,.2);
  auto cost=[&](const vector<double>&w){double c=0;for(auto&r:rows){double t=0;for(int i=0;i<r.n;i++)t+=w[r.w[i]]*r.x[i];c+=r.b?log1p(exp(t)):log1p(exp(-t));}return c/log(142.);};
  double c=cost(w);
  for(int it=0;it<40;it++){vector<double>G(K),H(K*K);for(auto&r:rows){double t=0;for(int i=0;i<r.n;i++)t+=w[r.w[i]]*r.x[i];double q=1/(1+exp(-t));double d=r.b?q:q-1,v=q*(1-q);
      for(int i=0;i<r.n;i++){G[r.w[i]]+=d*r.x[i];for(int j=0;j<r.n;j++)H[r.w[i]*K+r.w[j]]+=v*r.x[i]*r.x[j];}}
    for(int i=0;i<K;i++)H[i*K+i]+=lam; vector<double>x=G;
    for(int i=0;i<K;i++){double pv=H[i*K+i];for(int j=i+1;j<K;j++){double f=H[j*K+i]/pv;if(f){for(int k=i;k<K;k++)H[j*K+k]-=f*H[i*K+k];x[j]-=f*x[i];}}}
    for(int i=K-1;i>=0;i--){for(int j=i+1;j<K;j++)x[i]-=H[i*K+j]*x[j];x[i]/=H[i*K+i];}
    double st=1;vector<double>n(K);double nc;for(;;){for(int i=0;i<K;i++)n[i]=w[i]-st*x[i];nc=cost(n);if(nc<=c||st<1e-4)break;st/=2;}
    w=n;if(c-nc<1e-5){c=nc;break;}c=nc;}
  return c;}
double go(vector<double>&w){rows.clear();cells.clear();wid.clear();wname.clear();Q.clear();St s{0,0,{},g("a0","1")};if(bfs){Q.push_back(s);while(Q.size()){St t=Q.front();Q.pop_front();walk(t);}}else walk(s);return fit(w);}
int main(int c,char**v){load_words();for(int i=1;i<c;i++){string s=v[i];auto e=s.find('=');A[s.substr(0,e)]=s.substr(e+1);}
  al=utf8_chars(g("alpha","_oyiaeulrhntdsbkpfgmcwzxvqj- .é♂'2♀"));Evaluator E;E.m.alpha=al;E.build_trie();tr=E.trie;
  auto setup=[&](){bfs=g("order","bfs")=="bfs";kern=stod(g("kern","2"));p0=stod(g("p0","2"));p1=stod(g("p1","1"));i0=stod(g("i0","1"));i1=stod(g("i1","2"));ms=stoi(g("ms","3"));vT=stoi(g("vT","7"));skip=stoi(g("skip","0"));wk=g("wk","kind");
    ctx.clear();string s=g("ctx","s0,s1,s2,s3,L0,L1,A2");size_t i=0;while(i<s.size()){size_t e=s.find(',',i);if(e==string::npos)e=s.size();ctx.push_back(s.substr(i,e-i));i=e+1;}};
  // batch: each stdin line = overrides
  string ln;auto base=A;while(getline(cin,ln)){A=base;size_t i=0;while(i<ln.size()){size_t e=ln.find(' ',i);if(e==string::npos)e=ln.size();string t=ln.substr(i,e-i);auto q=t.find('=');if(q!=string::npos)A[t.substr(0,q)]=t.substr(q+1);i=e+1;}
    setup();vector<double>w;double r=go(w);printf("%.2f nk=%zu  %s",r,wname.size(),ln.c_str());if(g("v","0")=="1")for(size_t i=0;i<w.size();i++)printf(" %s:%.2f",wname[i].c_str(),w[i]);puts("");fflush(stdout);}
}
