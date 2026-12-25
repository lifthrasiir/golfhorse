#include <bits/stdc++.h>
using namespace std;typedef unsigned long long u64;typedef vector<int> VI;
// decision
struct Dec{int K,l,L,u,b,node;VI s;int prev;int pm=0,ch=0;};static int WM=0; // K>=0: symbol test ; K<0: M decision (~l>>msh)
static vector<string> cps(const string&s){vector<string>r;for(size_t i=0;i<s.size();){int n=(s[i]&0x80)==0?1:(s[i]&0xe0)==0xc0?2:3;r.push_back(s.substr(i,n));i+=n;}return r;}
struct Trie{map<int,Trie*>c;};
static string WF="/home/user/entry2/pokemon/pokemon.txt";static vector<string> AL;static int msh=3;static int nodes=0;
static void walk(Trie*t,VI&s,int L,int u,vector<Dec>&o,int V,int pm=0,int ch=0){size_t o0=0;
  int l=-1;int left=t->c.size();int prev=-1;int nd=nodes++;
  for(;;){l++;bool b=t->c.count(l);o.push_back({l,l,L,u,b,nd,s,prev,pm,ch});if(!b)continue;bool mr=left>1;if(WM)o.push_back({(~l)>>msh,l,L,u,mr,nd,s,prev,pm,ch});int br=mr||prev>=0;
    if(l){s.push_back(l);walk(t->c[l],s,L+1,(3*u%9)^(l<V),o,V,WM?br:prev>=0,(WM?br:prev>=0)?0:ch+1);s.pop_back();}
    left--;prev=l;if(!WM)o.push_back({(~l)>>msh,l,L,u,left>0,nd,s,prev,pm,ch});if(!left)break;}
}
static vector<Dec> load(const string&alpha,int V=7){AL=cps(alpha);map<string,int>id;for(size_t i=0;i<AL.size();i++)id[AL[i]]=i;
  ifstream f(WF);string w;Trie*R=new Trie;
  while(getline(f,w)){if(w.empty())continue;Trie*t=R;for(auto&c:cps(w)){int k=id.at(c);if(!t->c[k])t->c[k]=new Trie;t=t->c[k];}t->c[0]=nullptr;}
  vector<Dec>o;VI s;nodes=0;walk(R,s,0,0,o,V);return o;}
static string arg(int c,char**v,string k,string d){for(int i=1;i<c;i++){string a=v[i];if(a.rfind(k+"=",0)==0)return a.substr(k.size()+1);}return d;}
