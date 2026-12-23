#include "m.h"
// fast evaluator. ctx tokens: $j Aj z(depth) y(depth-1) x(depth+1) -j ($.slice(j))
struct FX{static const int ZS=520000;int nn;vector<string> S;vector<int> dep;vector<vector<int>> cid;vector<int> ncell;vector<string> tok;V wl,wm;string al;double kb=2,pr=3;int vc=5;vector<char> cons;bool usesA=false;int ms=3;int zq=-1,zmod=0;int z0=1;int zm=2;function<int(int)> zf=[](int l){return l>5;};vector<int> zv;vector<int> zid;
 vector<vector<float>> c0,c1;vector<double> zp;
 float LT[4098];FX(){for(int i=0;i<4098;i++)LT[i]=log2(1+i/4096.);}
 inline float flog2(float x){union{float f;uint32_t i;}u={x};float e=(float)((int)(u.i>>23)-127);uint32_t m=u.i&0x7fffff;int k=m>>11;return e+LT[k]+(LT[k+1]-LT[k])*((m&2047)/2048.f);}
 void init(const vector<string>&tk,int v=5){tok=tk;vc=v;nn=T.size();S.assign(nn,"");dep.assign(nn,0);for(int i=0;i<nn;i++)for(int k=0;k<26;k++)if(T[i].ch[k]>=0){S[T[i].ch[k]]=S[i]+char('a'+k);dep[T[i].ch[k]]=dep[i]+1;}
  cid.assign(tok.size(),vector<int>(nn));ncell.assign(tok.size(),0);for(size_t q=0;q<tok.size();q++){unordered_map<string,int> m;if(tok[q][0]=='z'){zq=q;zmod=tok[q].size()>1?atoi(tok[q].c_str()+1):0;c0.push_back(vector<float>(ZS));c1.push_back(vector<float>(ZS));continue;}for(int i=0;i<nn;i++){string k=key(tok[q],i);auto r=m.emplace(k,(int)m.size());cid[q][i]=r.first->second;}ncell[q]=m.size();c0.push_back(vector<float>(m.size()*60));c1.push_back(vector<float>(m.size()*60));}
  zp.resize(20);for(int i=0;i<20;i++)zp[i]=pow(kb,i);}
 string cls(int i){string a=A0;for(char c:S[i])a+=string("aeiou").find(c)==string::npos?'1':'0';return a;}
 string key(const string&t,int i){if(t=="z")return to_string(dep[i]);if(t[0]=='$'){return suf(S[i],atoi(t.c_str()+1));}if(t[0]=='A')return suf(cls(i),atoi(t.c_str()+1));if(t[0]=='-'){int j=atoi(t.c_str()+1);return (int)S[i].size()<=j?"":S[i].substr(j);}if(t[0]=='d')return to_string(dep[i])+suf(S[i],atoi(t.c_str()+1));fprintf(stderr,"bad tok %s\n",t.c_str());exit(1);}
 // collected decisions optional
 vector<float> tw;vector<char> bt;bool keep=false;double first=0;
 double run(const string&a){int n=tok.size();al=a;for(int q=0;q<n;q++)fill(c0[q].begin(),c0[q].end(),0.f);static vector<int> Q;Q.clear();Q.push_back(0);zv.resize(nn);zv[0]=z0;int zc=0;int ord[27];for(int i=0;i<26;i++)ord[i+1]=al[i]-'a';double bits=0;if(keep)tw.clear(),bt.clear();float WL[16],WM[16];for(int q=0;q<n;q++)WL[q]=wl[q],WM[q]=wm[q];const float l2=0.693147f;
  auto dec=[&](int nd,int D,bool b,float z){float t=0;const float*w=D<0?WM:WL;int id[16];for(int q=0;q<n;q++){int h=q==zq?(D<0?400000+((zv[nd]>>zmod)*32-D)%120000:((zv[nd]>>zmod)*(D>9?100:10)+D)%400000):cid[q][nd]*60+D+30;id[q]=h;float&u=c0[q][h],&v=c1[q][h];if(u==0)u=z,v=z/(float)pr;t+=w[q]*flog2(u/v);}t*=l2;float x=b?t:-t;bits+=x>20?x:log1pf(expf(x));if(keep)tw.push_back(t),bt.push_back(b);for(int q=0;q<n;q++)(b?c1:c0)[q][id[q]]+=z;};
  for(size_t qi=0;qi<Q.size();qi++){int nd=Q[qi];float z=zv[nd];int last=0;for(int l=26;l>0;l--)if(T[nd].ch[ord[l]]>=0){last=l;break;}for(int l=0;;l++){if(l==27){dec(nd,27,0,z);break;}bool b=l?T[nd].ch[ord[l]]>=0:T[nd].w;dec(nd,l,b,z);if(!b)continue;if(l){int h=T[nd].ch[ord[l]];Q.push_back(h);zv[h]=zv[nd]*zm+zf(l);}bool m=l<last;dec(nd,~l>>ms,m,z);if(!m)break;}}
  return bits/LB;}
};
