// Reference model: trie DFS. decide(kind,key,s) -> bit via oracle; returns cost.
const fs=require('fs');
const W=fs.readFileSync(process.env.LIST||__dirname+'/../ten-hundred.txt','utf8').split('\n').filter(x=>x);
const SET=new Set(W);const PRE=new Set();for(const w of W)for(let i=0;i<=w.length;i++)PRE.add(w.slice(0,i));
function make(opt={}){
  const ORD=opt.ord||'abcdefghijklmnopqrstuvwxyz';
  const lr=opt.lr??0.008,d=opt.d??0.3,w0=opt.w0??0.2,lim=opt.lim??1e9;
  const ctx=opt.ctx||((s,K)=>[K,1+s.slice(-1)+K,2+s.slice(-2)+K,3+s.slice(-3)+K,'d'+Math.min(s.length,3)+K]);
  const mix=opt.mix||(K=>K[0]);
  return function(coder){
    const P={},N={},Wt={};let bits=0;const out=[];
    function B(K,s,q){
      const keys=ctx(s,K);const m=mix(K);
      const w=Wt[m]||(Wt[m]=keys.map(_=>w0));
      let dot=0;const x=keys.map((k,i)=>{const p=P[k]??.5;const v=Math.log(p/(1-p));dot+=w[i]*v;return v});
      let p=1/(1+Math.exp(-dot));
      p=Math.min(Math.max(p,1/4096),1-1/4096);
      const b=+q();
      const cb=-Math.log2(b?p:1-p);bits+=cb;const ck=K[0]+(K[0]=='M'?K[1]:'');(globalThis.ACC=globalThis.ACC||{})[ck]=(ACC[ck]||0)+cb/8;coder&&coder(b,p);
      const e=b-p;keys.forEach((k,i)=>{w[i]+=lr*e*x[i];const n=N[k]=Math.min((N[k]||0)+1,lim);const q=P[k]??.5;P[k]=Math.min(Math.max(q+(b-q)/(n+d),1e-3),1-1e-3)});
      return b;
    }
    function F(s){
      let nc=0,last=-1,e='';
      const has=c=>PRE.has(s+ORD[c]);
      const more=()=>{for(let c=last+1;c<26;c++)if(has(c))return 1;return 0};
      while(B('M'+(opt.mk?opt.mk(nc,e,last):Math.min(nc,3)+e),s,more)){
        if(!nc&&(e=B('E',s,()=>SET.has(s))))out.push(s);
        let c;if(opt.bis){let lo=last+1,hi=25;const tc=(()=>{for(let c=last+1;c<26;c++)if(has(c))return c})();while(lo<hi){const m=opt.bis(lo,hi);if(B('L'+lo+'_'+hi,s,()=>tc<=m))hi=m;else lo=m+1}c=lo}else{c=last+1;for(;c<25&&!B('L'+c+(opt.lk?opt.lk(nc,e,last):''),s,()=>has(c));c++);}
        F(s+ORD[c]);last=c;nc++;
      }
      if(!nc)out.push(s);
    }
    function G(s){
      let nc=0,last=-1;
      const has=c=>PRE.has(s+ORD[c]);
      const more=()=>{for(let c=last+1;c<26;c++)if(has(c))return 1;return 0};
      const e=B('E',s,()=>SET.has(s));if(e)out.push(s);
      for(;(!e&&!nc)||B('M'+(opt.mk?opt.mk(nc,e,last):Math.min(nc,3)+e),s,more);nc++){
        let c=last+1;if(opt.vsplit&&last<opt.vsplit-1&&!B('V',s,()=>{for(let c=last+1;c<opt.vsplit;c++)if(has(c))return 1;return 0}))c=opt.vsplit;for(;c<25&&!B('L'+c,s,()=>has(c));c++);
        G(s+ORD[c]);last=c;
      }
    }
    (opt.efirst?G:F)('');
    return {bits,out};
  };
}
// oracle derived from truth
module.exports={W,SET,PRE,make};

if(require.main===module){
  const r=make()();const ok=r.out.length==W.length&&r.out.every(w=>SET.has(w));
  console.log(ok,(r.bits/8).toFixed(1),'chars7',Math.ceil(r.bits/7));
}
