module.exports = {
  g0: [],
  g1: [[';l.m=new Map', ''], ['dd=l.m.get(c)', 'dd=m.get(c+1)'], ['l.m.set(c,l.m.get(c)|n)', 'm.set(c+1,m.get(c+1)|n)']],
  g2: [['A=(c,h,k=c.length)=>{for(;k--;)h=Math.imul(h^c.charCodeAt(k),16777619);return h}', 'A=(c,h,k=c.length)=>k?A(c,Math.imul(h^c.charCodeAt(--k),16777619),k):h']],
  g4: [[',m=g.charCodeAt(1),v=g.charCodeAt(0))', ',m,v=g.charCodeAt(0))'], ['s=Math.imul(Math.imul(C[u]^m,16777619)^v,16777619)', 's=A(g,C[u])']],
};
