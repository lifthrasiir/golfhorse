// capacity (bits per byte) of a char -> number map as a suffix code over bijective base-B digits
// capacity (bits/byte) of char->number map f with bijective base B digits, LSB emitted first, suffix code parse.
const bytes=c=>c<128?1:c<2048?2:3;
const CH=[];for(let c=0;c<55296;c++)CH.push(c);
function cap(f,B){
  // reversed digit string (top digit first) per char
  const root=new Map();
  for(const c of CH){let h=f(c);if(!(h>0))continue;const d=[];for(;h;h=Math.floor(h/B))d.push((h-1)%B),h=h-1-((h-1)%B)+0; // fix below
  }
}
function digits(h,B){const o=[];while(h>0){const d=(h-1)%B;o.push(d);h=(h-1-d)/B;}return o;}
function build(f,B){const root={c:new Map(),leaf:9};for(const c of CH){const h=f(c);if(!(h>0)||h!==Math.floor(h))continue;const d=digits(h,B).reverse();let n=root;for(const x of d){let m=n.c.get(x);if(!m)n.c.set(x,m={c:new Map(),leaf:9});n=m;}n.leaf=Math.min(n.leaf,bytes(c));}return root;}
function S(n,r){let s=0;for(const m of n.c.values())s+=S(m,r);const l=n.leaf<9?r**-n.leaf:0;return Math.max(s,l);}
function rate(f,B){const t=build(f,B);let lo=2,hi=1000;for(let k=0;k<50;k++){const m=(lo+hi)/2;if(S(t,m)>1)lo=m;else hi=m;}return Math.log2(lo);}
module.exports={rate};
if(require.main===module){
  console.log('current', rate(c=>c>>11?c+296e3:c+17,144).toFixed(4), 'fold',rate(c=>c>>11?c%57344+297361:c+17,144).toFixed(4));
  const res=[];
  for(let B=110;B<=200;B++)for(let K=1;K<=B;K+=1){res.push([rate(c=>c+K,B),B,K]);}
  res.sort((a,b)=>b[0]-a[0]);console.log(res.slice(0,10).map(r=>r[0].toFixed(4)+' B'+r[1]+' K'+r[2]).join('\n'));
}
