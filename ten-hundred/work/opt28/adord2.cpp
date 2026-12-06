// adaptive per-node child order
#include "../opt27/common.h"
#include "fit2.h"
int ORDS[4] = {3,1,2,5};
struct C2 { double a=3,b=1; };
string ORD="oeiauyrlhntspgwcmdkfbvzxqj";
unordered_map<string,C2> cnt; map<string,int> wid; DS ds; unordered_map<string,double> T;
int MODE, EFIRST, MGROUP=8; double TP=0;
int wk(const string& k){auto it=wid.find(k); if(it==wid.end()){int id=wid.size(); wid[k]=id; return id;} return it->second;}
void dec(const string& Ds, int ty, const string& s, const string& u, int b){
  map<int,double> a; vector<C2*> up;
  for(int j:ORDS)for(int k=0;k<2;k++){const string&v=k?u:s; string ck=Ds+"|"+sl(v,j)+to_string(j); C2&c=cnt[ck]; up.push_back(&c);
    a[wk(to_string(ty)+","+to_string(j)+(v<s?"1":"0")+((int)v.size()<=j?"1":"0"))]+=log(c.a/c.b);}
  for(auto*c:up)(b?c->b:c->a)+=6;
  ds.rows.push_back(vector<pair<int,double>>(a.begin(),a.end())); ds.bits.push_back(b); ds.bias.push_back(0);
}
string order(const string& s){
  string base = "_"+ORD; string p = s.empty()?"^":s.substr(s.size()-1);
  auto sc=[&](char x)->double{
    if(MODE==0) return 0;
    if(MODE==1){ auto it=T.find(p+x); return it==T.end()?TP:it->second; } // transition counts
    if(MODE==2){ string k=string(1,x)+"|"+sl(s,1)+"1"; auto it=cnt.find(k); if(it==cnt.end()) return log(1/3.); return log(it->second.b/it->second.a);} // order1 cell prob
    if(MODE==3){ string k=string(1,x)+"|"+sl(s,2)+"2"; auto it=cnt.find(k); if(it==cnt.end()) return log(1/3.); return log(it->second.b/it->second.a);}
    return 0; };
  if(MODE>=4){ string o=ORD; int K=MODE-3; string top; for(int t=0;t<K;t++){ double bs=0; char bc=0; for(char x:o){ if(top.find(x)!=string::npos) continue; auto it=T.find(p+x); double v=it==T.end()?0:it->second; if(v>bs){bs=v;bc=x;} } if(bc) top+=bc; }
    string rest; for(char x:o) if(top.find(x)==string::npos) rest+=x; return "_"+top+rest; }
  string o = EFIRST ? ORD : base;
  stable_sort(o.begin(),o.end(),[&](char x,char y){return sc(x)>sc(y);});
  return EFIRST ? "_"+o : o;
}
void dfs(const string& s, const string& u){
  string o=order(s); string p = s.empty()?"^":s.substr(s.size()-1);
  for(int l=0;l<27;l++){ char x=o[l]; int bl = x=='_'?WSET.count(s)>0:PSET.count(s+x)>0;
    dec(string(1,x), x=='_'?0:2, s,u,bl); if(!bl)continue;
    T[p+x]+=1;
    if(x!='_') dfs(s+x, u+(strchr("aeiouy",x)?'1':'0'));
    int hm=0; for(int k=l+1;k<27;k++){char y=o[k]; if(y=='_'?WSET.count(s)>0:PSET.count(s+y)>0){hm=1;break;}}
    dec("M"+to_string(l/MGROUP),1,s,u,hm); if(!hm)break; }
}
int main(int argc,char**argv){ load_words(); 
  for(int m:{0,4,5,6}) for(int ef:{1}) { MODE=m; EFIRST=ef; cnt.clear(); wid.clear(); T.clear(); ds=DS(); dfs("","2"); ds.nk=wid.size();
    auto w=fit2(ds); double q=quant(ds,w,lev8()); printf("mode %d efirst %d decs %zu K=%d cont %.2f q8 %.2f +side %.2f\n",m,ef,ds.bits.size(),ds.nk,loss(ds,w),q,q+side(ds.nk)); fflush(stdout);}
}
